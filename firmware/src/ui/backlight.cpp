#include "ui/backlight.h"
#include <Arduino.h>
#include <math.h>
#include "pins.h"

namespace {
constexpr uint8_t  CANAL = 0;
constexpr uint32_t FRECUENCIA = 20000;   // 20 kHz: por encima de lo audible
constexpr uint8_t  BITS = 12;            // 0..4095
constexpr uint32_t MAX_DUTY = (1u << BITS) - 1;
constexpr float    GAMMA = 2.2f;

float actual = 0.0f;

uint32_t aDuty(float nivel) {
    nivel = constrain(nivel, 0.0f, 1.0f);
    return (uint32_t)lroundf(powf(nivel, GAMMA) * MAX_DUTY);
}
}  // namespace

namespace backlight {

void begin() {
    ledcSetup(CANAL, FRECUENCIA, BITS);
    ledcWrite(CANAL, 0);                 // duty 0 antes de conectar el pin
    ledcAttachPin(PIN_TFT_BL, CANAL);
    actual = 0.0f;
}

void set(float nivel) {
    actual = constrain(nivel, 0.0f, 1.0f);
    ledcWrite(CANAL, aDuty(actual));
}

void fadeTo(float destino, uint32_t ms) {
    const float origen = actual;
    const uint32_t t0 = millis();
    for (;;) {
        uint32_t t = millis() - t0;
        if (t >= ms) break;
        float x = (float)t / ms;
        x = x * x * (3.0f - 2.0f * x);   // suavizado: arranca y frena despacio
        set(origen + (destino - origen) * x);
        delay(4);
    }
    set(destino);
}

float nivel() { return actual; }

}  // namespace backlight
