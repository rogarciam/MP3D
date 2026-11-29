#include "ui/backlight.h"
#include <Arduino.h>
#include <math.h>
#include "pins.h"
#include "system/log.h"

namespace {
constexpr uint8_t  CANAL = 0;
// Reloj del PWM: 80 MHz. Frecuencia × 2^BITS no puede pasar de 80 MHz:
// 20 kHz × 2048 = 41 MHz → cabe. (Con 12 bits no cabría.)
constexpr uint32_t FRECUENCIA = 20000;   // 20 kHz: por encima de lo audible
constexpr uint8_t  BITS = 11;            // 0..2047
constexpr uint32_t MAX_DUTY = (1u << BITS) - 1;
constexpr float    GAMMA = 2.2f;

float actual = 0.0f;
bool pwmOk = false;   // si el PWM fallase, la luz funciona al menos encendida/apagada

uint32_t aDuty(float nivel) {
    nivel = constrain(nivel, 0.0f, 1.0f);
    return (uint32_t)lroundf(powf(nivel, GAMMA) * MAX_DUTY);
}
}  // namespace

namespace backlight {

void begin() {
    actual = 0.0f;
    pwmOk = ledcSetup(CANAL, FRECUENCIA, BITS) != 0;
    if (!pwmOk) {
        LOG("ERROR: PWM de la luz no disponible; solo encendido/apagado");
        return;                          // el pin sigue como salida a LOW
    }
    ledcWrite(CANAL, 0);                 // duty 0 antes de conectar el pin
    ledcAttachPin(PIN_TFT_BL, CANAL);
}

void set(float nivel) {
    actual = constrain(nivel, 0.0f, 1.0f);
    if (pwmOk) ledcWrite(CANAL, aDuty(actual));
    else digitalWrite(PIN_TFT_BL, actual > 0.0f ? HIGH : LOW);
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
