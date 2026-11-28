// MP3D — fase 0: esqueleto vacío.
// No inicializa ningún periférico; solo deja la pantalla apagada
// y dice por serie que está vivo.
#include <Arduino.h>
#include "pins.h"

void setup() {
    // Retroiluminación apagada lo antes posible (arranque sin picos)
    pinMode(PIN_TFT_BL, OUTPUT);
    digitalWrite(PIN_TFT_BL, LOW);

    Serial.begin(115200);
    delay(1500);  // margen para abrir el monitor serie
    Serial.println("MP3D firmware nuevo - fase 0 (esqueleto)");
}

void loop() {
    Serial.println("vivo");
    delay(2000);
}
