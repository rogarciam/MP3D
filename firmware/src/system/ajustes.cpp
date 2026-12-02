#include "system/ajustes.h"
#include <Arduino.h>
#include <Preferences.h>
#include "system/log.h"

namespace {
constexpr uint32_t ESPERA_GUARDADO_MS = 3000;
constexpr uint8_t VERSION = 1;   // subirla si cambia la estructura Valores

ajustes::Valores v = {8, 15, 0, 0, 0};   // por defecto
bool pendiente = false;
uint32_t ultimoCambio = 0;
}  // namespace

namespace ajustes {

void cargar() {
    Preferences p;
    p.begin("ajustes", true);
    if (p.getUChar("version", 0) == VERSION &&
        p.getBytesLength("valores") == sizeof(Valores)) {
        p.getBytes("valores", &v, sizeof(v));
    }
    p.end();
    if (v.brillo < BRILLO_MIN || v.brillo > BRILLO_MAX) v.brillo = 8;
    LOG("Ajustes: brillo %u, volumen %u, tema %u, aleatorio %u, repetir %u", v.brillo,
        v.volumen, v.tema, v.aleatorio, v.repetir);
}

Valores& valores() { return v; }

void guardarLuego() {
    pendiente = true;
    ultimoCambio = millis();
}

void atender() {
    if (!pendiente || millis() - ultimoCambio < ESPERA_GUARDADO_MS) return;
    pendiente = false;
    Preferences p;
    p.begin("ajustes", false);
    p.putUChar("version", VERSION);
    p.putBytes("valores", &v, sizeof(v));
    p.end();
    LOG("Ajustes guardados");
}

float nivelBrillo() {
    // 1..10 → 0.1..1.0 en brillo percibido (la luz ya corrige la gamma)
    return (float)v.brillo / BRILLO_MAX;
}

}  // namespace ajustes
