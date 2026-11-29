// Colores y medidas comunes a todas las pantallas.
#pragma once
#include <stdint.h>

namespace theme {

// RGB de 8 bits por canal → RGB565 (formato de la pantalla)
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

constexpr uint16_t FONDO      = rgb(0, 0, 0);
constexpr uint16_t TEXTO      = rgb(255, 255, 255);
constexpr uint16_t SECUNDARIO = rgb(140, 140, 140);
constexpr uint16_t ACENTO     = rgb(255, 160, 0);   // ámbar, estilo menú de VCR
constexpr uint16_t PISTA      = rgb(45, 45, 45);    // fondo de barras

constexpr float BRILLO_POR_DEFECTO = 0.8f;          // se hará ajustable en la fase 6

}  // namespace theme
