// Colores comunes a todas las pantallas.
// El color de acento depende del tema elegido en Ajustes; el resto es fijo.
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
constexpr uint16_t PISTA      = rgb(45, 45, 45);    // fondo de barras

extern uint16_t ACENTO;   // barra de selección, rayas, iconos (según el tema)

struct Tema {
    const char* nombre;
    uint16_t acento;
};
constexpr int NUM_TEMAS = 4;
extern const Tema TEMAS[NUM_TEMAS];

void aplicarTema(int indice);

}  // namespace theme
