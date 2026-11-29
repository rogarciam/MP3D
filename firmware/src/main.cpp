// MP3D — arranque (fase 1), entrada (fase 2) y prueba de audio (fase 3).
//
// Orden pensado para no pedir mucha corriente de golpe y para que nunca
// se vea nada feo en pantalla:
//   1. Luz de pantalla apagada (lo primero de todo)
//   2. Pantalla iniciada y logo dibujado a oscuras
//   3. Fundido de la luz: aparece el logo
//   4. Tarjeta SD (si falta: aviso hasta que se meta)
//   5. DAC en silencio
//   6. Rueda y botones
//   7. Audio
// Entre pasos hay una pausa corta para que la alimentación se asiente.
#include <Arduino.h>
#include "audio/dac.h"
#include "audio/player.h"
#include "input/input.h"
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

    // 6. Rueda y botones (al final: nadie los usa durante el arranque)
    input::begin();

    // 7. Audio
    player::begin();

    LOG("Arranque completo (PSRAM libre: %u KB)", ESP.getFreePsram() / 1024);
    LOG("Envia cualquier tecla para repetir este registro");

    // Prueba de la fase 3: el primer MP3 de la SD, en bucle
    char ruta[192];
    if (sd_card::primerMp3(ruta, sizeof(ruta))) {
        player::repetir(true);
        player::reproducir(ruta);
        screens::logoConVolumen(player::estado().volumen, player::VOLUMEN_MAX, false);
    } else {
        LOG("No hay ningun .mp3 en la SD");
    }
}

// Prueba de la fase 3 (provisional, hasta que haya menús):
//   rueda = volumen (redibuja la pantalla en cada paso: prueba de estrés)
//   ENTER = pausa / reanudar
void loop() {
    input::Evento e;
    if (input::leer(e, 20)) {
        player::Estado st = player::estado();
        if (e.tipo == input::Tipo::Giro) {
            player::volumen(st.volumen + e.pasos);
        } else if (e.tipo == input::Tipo::Corta && e.boton == input::Boton::Enter) {
            player::alternarPausa();
            delay(5);   // deja que la tarea de audio cambie el estado antes de dibujar
        }
        st = player::estado();
        if (st.sonando) screens::logoConVolumen(st.volumen, player::VOLUMEN_MAX, st.pausado);
    }

    // Cada 5 s, cómo va el audio (solo por serie)
    static uint32_t ultimoInforme = 0;
    if (millis() - ultimoInforme >= 5000) {
        ultimoInforme = millis();
        player::Estado st = player::estado();
        if (st.sonando) {
            LOG("Audio: cortes=%lu  esperas SD=%lu  bufer minimo=%lu KB",
                (unsigned long)st.huecos, (unsigned long)st.esperasSd,
                (unsigned long)st.nivelMinKB);
        }
    }

    logsys::atenderSerie();
}
