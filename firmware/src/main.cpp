// MP3D — punto de entrada.
//
// Arranque en orden, pensado para no pedir mucha corriente de golpe y para
// que nunca se vea nada feo en pantalla:
//   1. Luz de pantalla apagada (lo primero de todo)
//   2. Pantalla iniciada y logo dibujado a oscuras
//   3. Fundido de la luz: aparece el logo
//   4. Tarjeta SD (si falta: aviso hasta que se meta)
//   5. Biblioteca (si la SD cambió: barra de progreso)
//   6. DAC en silencio, rueda y botones, audio
//   7. Fundido al menú principal
// Entre pasos hay una pausa corta para que la alimentación se asiente.
// Después, loop() es la interfaz (ui/app).
#include <Arduino.h>
#include "audio/dac.h"
#include "audio/player.h"
#include "input/input.h"
#include "library/library.h"
#include "pins.h"
#include "power/reset_info.h"
#include "storage/sd_card.h"
#include "system/ajustes.h"
#include "system/log.h"
#include "ui/app.h"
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
    backlight::fadeTo(ajustes::nivelBrillo(), FUNDIDO_CAMBIO_MS);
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

// Barra de progreso mientras se leen las etiquetas (solo si la SD cambió)
void progresoBiblioteca(int hechas, int total) {
    static bool visible = false;
    static uint32_t ultimo = 0;
    if (!visible) {
        visible = true;
        backlight::fadeTo(0.0f, FUNDIDO_CAMBIO_MS);
        screens::biblioteca(hechas, total);
        backlight::fadeTo(ajustes::nivelBrillo(), FUNDIDO_CAMBIO_MS);
        ultimo = millis();
    } else if (hechas == total || millis() - ultimo >= 120) {
        screens::biblioteca(hechas, total);
        ultimo = millis();
    }
}
}  // namespace

void setup() {
    // 1. Luz apagada antes que nada
    pinMode(PIN_TFT_BL, OUTPUT);
    digitalWrite(PIN_TFT_BL, LOW);

    logsys::begin();
    LOG("MP3D arrancando");
    reset_info::registrar();
    ajustes::cargar();
    theme::aplicarTema(ajustes::valores().tema);
    backlight::begin();

    // 2. Pantalla, a oscuras
    if (!display::begin()) {
        // Sin lienzo no se puede dibujar nada; al menos que se vea encendido
        backlight::set(ajustes::nivelBrillo());
        return;
    }
    screens::logo();
    LOG("Pantalla lista");
    delay(PAUSA_MS);

    // 3. Aparece el logo
    backlight::fadeTo(ajustes::nivelBrillo(), FUNDIDO_LOGO_MS);
    LOG("Logo visible");
    delay(PAUSA_MS);

    // 4. Tarjeta SD
    if (!sd_card::begin()) esperarTarjeta();
    delay(PAUSA_MS);

    // 5. Biblioteca
    library::cargar(progresoBiblioteca);
    delay(PAUSA_MS);

    // 6. DAC, rueda y botones, audio
    dac::begin();
    input::begin();
    player::begin();

    LOG("Arranque completo (PSRAM libre: %u KB)", ESP.getFreePsram() / 1024);
    LOG("Envia cualquier tecla para repetir este registro");

    // 7. Al menú principal
    backlight::fadeTo(0.0f, FUNDIDO_CAMBIO_MS);
    app::begin();
    backlight::fadeTo(ajustes::nivelBrillo(), FUNDIDO_CAMBIO_MS);
}

void loop() {
    app::loop();
}
