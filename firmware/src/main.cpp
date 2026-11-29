// MP3D — fase 1: arranque.
//
// Orden pensado para no pedir mucha corriente de golpe y para que nunca
// se vea nada feo en pantalla:
//   1. Luz de pantalla apagada (lo primero de todo)
//   2. Pantalla iniciada y logo dibujado a oscuras
//   3. Fundido de la luz: aparece el logo
//   4. Tarjeta SD (si falta: aviso hasta que se meta)
//   5. DAC en silencio
// Entre pasos hay una pausa corta para que la alimentación se asiente.
#include <Arduino.h>
#include "audio/dac.h"
#include "pins.h"
#include "power/reset_info.h"
#include "storage/sd_card.h"
#include "system/log.h"
#include "ui/backlight.h"
#include "ui/display.h"
#include "ui/screens.h"
#include "ui/theme.h"

namespace {
constexpr uint32_t PAUSA_MS = 30;          // entre periféricos
constexpr uint32_t FUNDIDO_LOGO_MS = 450;  // aparición del logo
constexpr uint32_t FUNDIDO_CAMBIO_MS = 200;
constexpr uint32_t REINTENTO_SD_MS = 500;

// Cambia de pantalla apagando y encendiendo la luz (transición suave)
void cambiarPantalla(void (*dibujar)()) {
    backlight::fadeTo(0.0f, FUNDIDO_CAMBIO_MS);
    dibujar();
    backlight::fadeTo(theme::BRILLO_POR_DEFECTO, FUNDIDO_CAMBIO_MS);
}

void esperarTarjeta() {
    LOG("SD: no hay tarjeta (o no se puede leer). Esperando...");
    cambiarPantalla(screens::sinTarjeta);
    while (!sd_card::begin()) {
        logsys::atenderSerie();
        delay(REINTENTO_SD_MS);
    }
    cambiarPantalla(screens::logo);
}
}  // namespace

void setup() {
    // 1. Luz apagada antes que nada
    pinMode(PIN_TFT_BL, OUTPUT);
    digitalWrite(PIN_TFT_BL, LOW);

    logsys::begin();
    LOG("MP3D arrancando");
    reset_info::registrar();
    backlight::begin();

    // 2. Pantalla, a oscuras
    if (!display::begin()) {
        // Sin lienzo no se puede dibujar nada; al menos que se vea encendido
        backlight::set(theme::BRILLO_POR_DEFECTO);
        return;
    }
    screens::logo();
    LOG("Pantalla lista");
    delay(PAUSA_MS);

    // 3. Aparece el logo
    backlight::fadeTo(theme::BRILLO_POR_DEFECTO, FUNDIDO_LOGO_MS);
    LOG("Logo visible");
    delay(PAUSA_MS);

    // 4. Tarjeta SD
    if (!sd_card::begin()) esperarTarjeta();
    delay(PAUSA_MS);

    // 5. DAC
    dac::begin();

    LOG("Arranque completo (PSRAM libre: %u KB)", ESP.getFreePsram() / 1024);
    LOG("Envia cualquier tecla para repetir este registro");
}

void loop() {
    // Fase 1: el aparato se queda en el logo. El menú llega en la fase 4.
    logsys::atenderSerie();
    delay(20);
}
