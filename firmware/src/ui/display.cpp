#include "ui/display.h"
#include "system/log.h"
#include "ui/theme.h"

namespace {
// Orientación horizontal. Si la imagen sale al revés, cambiar 1 ↔ 3.
constexpr uint8_t ROTACION = 1;

TFT_eSPI tft;
TFT_eSprite lienzo_(&tft);
const uint8_t* fuenteActual = nullptr;
}  // namespace

namespace display {

bool begin() {
    tft.init();
    tft.setRotation(ROTACION);
    tft.fillScreen(theme::FONDO);   // borra la basura de la RAM de la pantalla

    lienzo_.setColorDepth(16);
    if (lienzo_.createSprite(ANCHO, ALTO) == nullptr) {
        LOG("ERROR: sin memoria para el lienzo (%d x %d)", ANCHO, ALTO);
        return false;
    }
    lienzo_.fillSprite(theme::FONDO);
    return true;
}

TFT_eSprite& lienzo() { return lienzo_; }

void fuente(const uint8_t* vlw) {
    if (vlw == fuenteActual) return;
    if (fuenteActual) lienzo_.unloadFont();
    lienzo_.loadFont(vlw);
    fuenteActual = vlw;
}

void presentar() {
    lienzo_.pushSprite(0, 0);
}

void presentar(int y, int alto) {
    lienzo_.pushSprite(0, y, 0, y, ANCHO, alto);
}

}  // namespace display
