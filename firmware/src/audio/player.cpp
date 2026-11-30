#include "audio/player.h"
#include <AudioGeneratorMP3.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <math.h>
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

enum class TipoOrden : uint8_t { Reproducir, Pausa };
struct Orden {
    TipoOrden tipo;
    char ruta[192];
};

QueueHandle_t ordenes = nullptr;

// Memoria del decodificador en RAM interna (rápida), reservada una vez
alignas(4) uint8_t memoriaMp3[AudioGeneratorMP3::preAllocSize()];
AudioGeneratorMP3* mp3 = nullptr;
SalidaDac salida;

char rutaActual[192] = "";
volatile bool repetir_ = false;
volatile player::Estado est{false, false, 15, 0, 0, 0, 0};
bool descartarHuecos = false;     // tras empezar/reanudar, el DAC venía vacío a propósito
size_t nivelMin = SIZE_MAX;

float gananciaDe(int nivel) {
    // Curva de volumen: cada paso suena parecido de distinto (≈ escala en dB)
    if (nivel <= 0) return 0.0f;
    float x = (float)nivel / player::VOLUMEN_MAX;
    return x * x;
}

void iniciar(const char* ruta) {
    if (mp3->isRunning()) mp3->stop();
    est.sonando = false;
    if (!lector_sd::abrir(ruta)) return;

    // Espera a tener margen antes de sonar (o a que el archivo sea corto)
    uint32_t t0 = millis();
    while (lector_sd::nivel() < PRELLENADO && !lector_sd::archivoLeido() &&
           millis() - t0 < PRELLENADO_MAX_MS) {
        vTaskDelay(pdMS_TO_TICKS(5));
    }

    if (!mp3->begin(&lector_sd::fuente(), &salida)) {
        LOG("ERROR: el decodificador no acepta %s", ruta);
        lector_sd::cerrar();
        return;
    }
    strlcpy(rutaActual, ruta, sizeof(rutaActual));
    est.sonando = true;
    est.pausado = false;
    descartarHuecos = true;
    nivelMin = SIZE_MAX;
    LOG("Reproduciendo %s (prellenado %u KB en %lu ms)", ruta,
        (unsigned)(lector_sd::nivel() / 1024), (unsigned long)(millis() - t0));
}

void atender(const Orden& o) {
    switch (o.tipo) {
        case TipoOrden::Reproducir:
            iniciar(o.ruta);
            break;
        case TipoOrden::Pausa:
            if (!est.sonando) break;
            est.pausado = !est.pausado;
            if (!est.pausado) descartarHuecos = true;
            break;
    }
}

void tareaAudio(void*) {
    for (;;) {
        // Sin música: dormir hasta que llegue una orden. Con música: solo mirar.
        bool activo = est.sonando && !est.pausado;
        Orden o;
        if (xQueueReceive(ordenes, &o, activo ? 0 : portMAX_DELAY) == pdTRUE) {
            do { atender(o); } while (xQueueReceive(ordenes, &o, 0) == pdTRUE);
            continue;
        }

        if (!mp3->loop()) {
            // Fin de la canción
            mp3->stop();
            lector_sd::cerrar();
            est.sonando = false;
            est.terminadas++;
            if (repetir_) iniciar(rutaActual);
            continue;
        }

        uint32_t h = dac::huecos();
        if (descartarHuecos) descartarHuecos = false;
        else est.huecos += h;

        if (!lector_sd::archivoLeido()) {
            size_t n = lector_sd::nivel();
            if (n < nivelMin) {
                nivelMin = n;
                est.nivelMinKB = n / 1024;
            }
        }
        est.esperasSd = lector_sd::esperas();

        // El DAC está lleno: dormir hasta que haya hueco (~6 ms)
        salida.esperarHueco(20);
    }
}
}  // namespace

namespace player {

bool begin() {
    if (!lector_sd::begin()) return false;
    mp3 = new AudioGeneratorMP3(memoriaMp3, sizeof(memoriaMp3));
    salida.volumen(gananciaDe(est.volumen));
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

void volumen(int nivel) {
    if (nivel < 0) nivel = 0;
    if (nivel > VOLUMEN_MAX) nivel = VOLUMEN_MAX;
    est.volumen = nivel;
    salida.volumen(gananciaDe(nivel));
}

void repetir(bool si) { repetir_ = si; }

Estado estado() {
    return Estado{est.sonando, est.pausado, est.volumen, est.huecos, est.esperasSd,
                  est.nivelMinKB, est.terminadas};
}

}  // namespace player
