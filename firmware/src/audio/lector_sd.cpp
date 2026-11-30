#include "audio/lector_sd.h"
#include <SD.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/stream_buffer.h>
#include <freertos/task.h>
#include "audio/mp3_info.h"
#include "system/log.h"

namespace {
constexpr size_t BLOQUE = 8 * 1024;          // lectura de la SD de una vez
constexpr int CORE_AUDIO = 0;
constexpr UBaseType_t PRIORIDAD = 5;         // por debajo del decodificador (6)

StreamBufferHandle_t flujo = nullptr;
StaticStreamBuffer_t flujoEstructura;
SemaphoreHandle_t mutex = nullptr;           // protege el archivo entre tareas
TaskHandle_t tarea = nullptr;

File archivo;
volatile bool activo = false;                // hay archivo que leer
volatile bool leido = false;                 // se llegó al final del archivo
volatile uint32_t esperas_ = 0;
uint32_t duracion_ = 0;
uint8_t bloque[BLOQUE];

// Salta la etiqueta ID3v2 del principio (títulos, portada...): no es audio
void saltarId3(File& f) {
    uint8_t cab[10];
    if (f.read(cab, sizeof(cab)) == sizeof(cab) && cab[0] == 'I' && cab[1] == 'D' && cab[2] == '3') {
        uint32_t tam = ((uint32_t)(cab[6] & 0x7F) << 21) | ((uint32_t)(cab[7] & 0x7F) << 14) |
                       ((uint32_t)(cab[8] & 0x7F) << 7) | (cab[9] & 0x7F);
        if (cab[5] & 0x10) tam += 10;   // hay pie de etiqueta
        f.seek(10 + tam);
    } else {
        f.seek(0);
    }
}

void tareaLector(void*) {
    for (;;) {
        xSemaphoreTake(mutex, portMAX_DELAY);
        if (!activo) {
            xSemaphoreGive(mutex);
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // dormir hasta abrir()
            continue;
        }
        if (xStreamBufferSpacesAvailable(flujo) < BLOQUE) {
            xSemaphoreGive(mutex);
            vTaskDelay(pdMS_TO_TICKS(5));               // búfer lleno: descansar
            continue;
        }
        int n = archivo.read(bloque, BLOQUE);
        if (n > 0) {
            xStreamBufferSend(flujo, bloque, n, portMAX_DELAY);   // hay hueco: no espera
        } else {
            leido = true;
            activo = false;
        }
        xSemaphoreGive(mutex);
    }
}

// Lo que ve el decodificador: un «archivo» que en realidad lee del búfer
class FuenteBufer : public AudioFileSource {
public:
    void reiniciar() { pos_ = 0; }

    uint32_t read(void* datos, uint32_t len) override {
        for (;;) {
            size_t n = xStreamBufferReceive(flujo, datos, len, pdMS_TO_TICKS(20));
            if (n > 0) {
                pos_ += n;
                return n;
            }
            if (leido && xStreamBufferIsEmpty(flujo)) return 0;   // fin de la canción
            esperas_++;                                           // la SD no llegó a tiempo
        }
    }
    uint32_t readNonBlock(void* datos, uint32_t len) override { return read(datos, len); }
    bool isOpen() override { return true; }
    bool close() override { return true; }
    uint32_t getPos() override { return pos_; }

private:
    uint32_t pos_ = 0;
};

FuenteBufer fuente_;
}  // namespace

namespace lector_sd {

bool begin() {
    auto* memoria = (uint8_t*)heap_caps_malloc(TAMANO_BUFER + 1, MALLOC_CAP_SPIRAM);
    if (!memoria) {
        LOG("ERROR: sin PSRAM para el bufer de audio");
        return false;
    }
    flujo = xStreamBufferCreateStatic(TAMANO_BUFER, 1, memoria, &flujoEstructura);
    mutex = xSemaphoreCreateMutex();
    xTaskCreatePinnedToCore(tareaLector, "lector_sd", 6144, nullptr, PRIORIDAD, &tarea,
                            CORE_AUDIO);
    return true;
}

void cerrar() {
    xSemaphoreTake(mutex, portMAX_DELAY);
    activo = false;
    if (archivo) archivo.close();
    xStreamBufferReset(flujo);   // nadie está esperando en él ahora
    xSemaphoreGive(mutex);
}

bool abrir(const char* ruta) {
    cerrar();
    xSemaphoreTake(mutex, portMAX_DELAY);
    archivo = SD.open(ruta, FILE_READ);
    bool ok = (bool)archivo;
    if (ok) {
        saltarId3(archivo);
        duracion_ = mp3_info::duracionMs(archivo);
        leido = false;
        esperas_ = 0;
        fuente_.reiniciar();
        activo = true;
    }
    xSemaphoreGive(mutex);
    if (ok) xTaskNotifyGive(tarea);
    else LOG("ERROR: no se puede abrir %s", ruta);
    return ok;
}

size_t nivel() { return xStreamBufferBytesAvailable(flujo); }
bool archivoLeido() { return leido; }
uint32_t esperas() { return esperas_; }
uint32_t duracionMs() { return duracion_; }
AudioFileSource& fuente() { return fuente_; }

}  // namespace lector_sd
