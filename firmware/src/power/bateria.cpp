#include "power/bateria.h"
#include <Arduino.h>
#include "pins.h"
#include "system/log.h"

namespace {
constexpr uint32_t PERIODO_MS = 5000;
constexpr int MUESTRAS = 16;            // media para quitar ruido del ADC

// Curva de descarga típica de una LiPo (mV → %), de más a menos
struct Punto { int mv; int pct; };
const Punto CURVA[] = {
    {4200, 100}, {4100, 90}, {4000, 80}, {3900, 65}, {3800, 50},
    {3700, 30}, {3600, 15}, {3500, 6}, {3400, 2}, {3300, 0},
};

int mv_ = -1;
int pct_ = -1;
uint32_t ultima = 0;

int aPorcentaje(int mv) {
    const int n = sizeof(CURVA) / sizeof(CURVA[0]);
    if (mv >= CURVA[0].mv) return 100;
    for (int i = 1; i < n; i++) {
        if (mv >= CURVA[i].mv) {   // interpolar entre los dos puntos
            const Punto& a = CURVA[i - 1];
            const Punto& b = CURVA[i];
            return b.pct + (mv - b.mv) * (a.pct - b.pct) / (a.mv - b.mv);
        }
    }
    return 0;
}

void medir() {
    uint32_t suma = 0;
    for (int i = 0; i < MUESTRAS; i++) suma += analogReadMilliVolts(PIN_BAT_ADC);
    mv_ = (int)(suma / MUESTRAS * BAT_DIVIDER);
    pct_ = aPorcentaje(mv_);
}
}  // namespace

namespace bateria {

void begin() {
    if (!HAS_BAT_DIVIDER) return;
    analogSetPinAttenuation(PIN_BAT_ADC, ADC_11db);   // hasta ~3,1 V en el pin
    medir();
    ultima = millis();
    LOG("Bateria: %d mV (%d %%)", mv_, pct_);
}

void atender() {
    if (!HAS_BAT_DIVIDER || millis() - ultima < PERIODO_MS) return;
    ultima = millis();
    medir();
}

bool disponible() { return HAS_BAT_DIVIDER && pct_ >= 0; }
int porcentaje() { return pct_; }
int milivoltios() { return mv_; }

}  // namespace bateria
