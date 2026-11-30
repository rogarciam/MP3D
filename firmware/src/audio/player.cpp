#include "audio/player.h"
#include <AudioGeneratorMP3.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <string.h>
#include "audio/dac.h"
#include "audio/lector_sd.h"
#include "audio/salida_dac.h"
#include "system/log.h"

namespace {
constexpr int CORE_AUDIO = 0;                  // la UI y la entrada van en el 1
constexpr UBaseType_t PRIORIDAD = 6;           // la más alta de la aplicación
constexpr size_t PRELLENADO = 64 * 1024;       // datos antes de empezar a sonar
constexpr uint32_t PRELLENADO_MAX_MS = 2000;

enum class TipoOrden : uint8_t { Reproducir, Pausa, Parar };
struct Orden {
    TipoOrden tipo;
    char ruta[192];
};

QueueHandle_t ordenes = nullptr;

// Memoria del decodificador en RAM interna (rápida), reservada una vez
alignas(4) uint8_t memoriaMp3[AudioGeneratorMP3::preAllocSize()];
AudioGeneratorMP3* mp3 = nullptr;
SalidaDac salida;

// Estado compartido con la UI (lo escribe solo la tarea de audio, salvo volumen)
volatile bool sonando = false;
volatile bool pausado = false;
volatile int volumen_ = 15;
volatile uint32_t posicionMs = 0, duracionMs = 0, terminadas = 0;
volatile uint32_t huecos = 0, esperasSd = 0, nivelMinKB = 0;

bool pausando = false;            // fundido de salida en curso antes de parar
bool descartarHuecos = false;     // tras empezar/reanudar, el DAC venía vacío a propósito
size_t nivelMin = SIZE_MAX;

float gananciaDe(int nivel) {
    // Curva de volumen: cada paso suena parecido de distinto (≈ escala en dB)
    if (nivel <= 0) return 0.0f;
    float x = (float)nivel / player::VOLUMEN_MAX;
    return x * x;
}

void detener() {
    if (mp3->isRunning()) mp3->stop();
    lector_sd::cerrar();
    sonando = false;
    pausado = false;
    pausando = false;
    posicionMs = 0;
}

void iniciar(const char* ruta) {
    detener();
    if (!lector_sd::abrir(ruta)) return;

    // Espera a tener margen antes de sonar (o a que el archivo sea corto)
    uint32_t t0 = millis();
    while (lector_sd::nivel() < PRELLENADO && !lector_sd::archivoLeido() &&
           millis() - t0 < PRELLENADO_MAX_MS) {
        vTaskDelay(pdMS_TO_TICKS(5));
    }

    salida.silenciar(false);
    if (!mp3->begin(&lector_sd::fuente(), &salida)) {
        LOG("ERROR: el decodificador no acepta %s", ruta);
        lector_sd::cerrar();
        return;
    }
    duracionMs = lector_sd::duracionMs();
    sonando = true;
    descartarHuecos = true;
    nivelMin = SIZE_MAX;
    LOG("Reproduciendo %s (%lu s, prellenado %u KB en %lu ms)", ruta,
        (unsigned long)(duracionMs / 1000), (unsigned)(lector_sd::nivel() / 1024),
        (unsigned long)(millis() - t0));
}

void atender(const Orden& o) {
    switch (o.tipo) {
        case TipoOrden::Reproducir:
            iniciar(o.ruta);
            break;
        case TipoOrden::Parar:
            detener();
            break;
        case TipoOrden::Pausa:
            if (!sonando) break;
            if (!pausado) {               // pausar: primero bajar el volumen a 0
                pausado = true;
                pausando = true;
                salida.silenciar(true);
            } else {                      // reanudar: subir el volumen desde 0
                pausado = false;
                pausando = false;
                salida.silenciar(false);
                descartarHuecos = true;
            }
            break;
    }
}

void tareaAudio(void*) {
    for (;;) {
        // Sin música (o ya en pausa): dormir hasta que llegue una orden
        bool activo = sonando && (!pausado || pausando);
        Orden o;
        if (xQueueReceive(ordenes, &o, activo ? 0 : portMAX_DELAY) == pdTRUE) {
            do { atender(o); } while (xQueueReceive(ordenes, &o, 0) == pdTRUE);
            continue;
        }

        if (!mp3->loop()) {   // fin de la canción
            detener();
            terminadas++;
            continue;
        }

        if (pausando && salida.silenciado()) pausando = false;   // fundido acabado: parar

        posicionMs = (uint32_t)((uint64_t)salida.frames() * 1000 / salida.frecuencia());

        uint32_t h = dac::huecos();
        if (descartarHuecos) descartarHuecos = false;
        else huecos += h;

        if (!lector_sd::archivoLeido()) {
            size_t n = lector_sd::nivel();
            if (n < nivelMin) {
                nivelMin = n;
                nivelMinKB = n / 1024;
            }
        }
        esperasSd = lector_sd::esperas();

        // El DAC está lleno: dormir hasta que haya hueco (~6 ms)
        salida.esperarHueco(20);
    }
}
}  // namespace

namespace player {

bool begin() {
    if (!lector_sd::begin()) return false;
    mp3 = new AudioGeneratorMP3(memoriaMp3, sizeof(memoriaMp3));
    salida.volumen(gananciaDe(volumen_));
    ordenes = xQueueCreate(4, sizeof(Orden));
    xTaskCreatePinnedToCore(tareaAudio, "audio", 12288, nullptr, PRIORIDAD, nullptr,
                            CORE_AUDIO);
    return true;
}

void reproducir(const char* ruta) {
    Orden o{TipoOrden::Reproducir, ""};
    strlcpy(o.ruta, ruta, sizeof(o.ruta));
    xQueueSend(ordenes, &o, portMAX_DELAY);
}

void alternarPausa() {
    Orden o{TipoOrden::Pausa, ""};
    xQueueSend(ordenes, &o, portMAX_DELAY);
}

void parar() {
    Orden o{TipoOrden::Parar, ""};
    xQueueSend(ordenes, &o, portMAX_DELAY);
}

void volumen(int nivel) {
    if (nivel < 0) nivel = 0;
    if (nivel > VOLUMEN_MAX) nivel = VOLUMEN_MAX;
    volumen_ = nivel;
    salida.volumen(gananciaDe(nivel));
}

Estado estado() {
    return Estado{sonando, pausado, volumen_, posicionMs, duracionMs, terminadas,
                  huecos, esperasSd, nivelMinKB};
}

}  // namespace player
