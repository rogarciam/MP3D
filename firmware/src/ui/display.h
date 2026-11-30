// Pantalla ST7789 320×240.
// Todo se dibuja primero en un lienzo en PSRAM y luego se envía de una vez:
// así nunca se ve una pantalla a medio dibujar (sin parpadeo).
#pragma once
#include <TFT_eSPI.h>

namespace display {

constexpr int ANCHO = 320;
constexpr int ALTO = 240;

bool begin();                       // inicia la TFT y crea el lienzo
TFT_eSprite& lienzo();              // donde dibujan las pantallas
void fuente(const uint8_t* vlw);    // cambia la fuente del lienzo (si hace falta)
void presentar();                   // envía el lienzo completo a la pantalla
void presentar(int y, int alto);    // envía solo una franja (más rápido)

}  // namespace display
