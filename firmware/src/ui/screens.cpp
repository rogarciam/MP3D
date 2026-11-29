#include "ui/screens.h"
#include "ui/display.h"
#include "ui/fonts/vcr_x1.h"
#include "ui/fonts/vcr_x2.h"
#include "ui/fonts/vcr_x4.h"
#include "ui/theme.h"

namespace {
constexpr int CENTRO_X = display::ANCHO / 2;

// Icono de microSD en píxeles gordos (como la fuente)
void iconoMicroSD(TFT_eSprite& s, int x, int y, uint16_t color) {
    const int w = 40, h = 52, esquina = 12;
    s.fillRect(x, y, w, h, color);
    s.fillTriangle(x + w - esquina, y, x + w, y, x + w, y + esquina, theme::FONDO);
    for (int i = 0; i < 4; i++) {                       // contactos
        s.fillRect(x + 6 + i * 7, y + 6, 4, 12, theme::FONDO);
    }
}
}  // namespace

namespace screens {

void logo() {
    TFT_eSprite& s = display::lienzo();
    s.fillSprite(theme::FONDO);

    display::fuente(vcr_x4);
    s.setTextColor(theme::TEXTO, theme::FONDO);
    s.setTextDatum(MC_DATUM);
    s.drawString("MP3D", CENTRO_X, 108);

    // Raya de acento bajo el logo (1 píxel de la fuente = 4 px)
    const int ancho = s.textWidth("MP3D");
    s.fillRect(CENTRO_X - ancho / 2, 148, ancho, 4, theme::ACENTO);

    display::presentar();
}

void sinTarjeta() {
    TFT_eSprite& s = display::lienzo();
    s.fillSprite(theme::FONDO);

    iconoMicroSD(s, CENTRO_X - 20, 44, theme::ACENTO);

    s.setTextDatum(MC_DATUM);
    display::fuente(vcr_x2);
    s.setTextColor(theme::TEXTO, theme::FONDO);
    s.drawString("SIN TARJETA", CENTRO_X, 140);

    display::fuente(vcr_x1);
    s.setTextColor(theme::SECUNDARIO, theme::FONDO);
    s.drawString("Inserta una microSD", CENTRO_X, 178);

    display::presentar();
}

}  // namespace screens
