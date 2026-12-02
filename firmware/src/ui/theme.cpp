#include "ui/theme.h"

namespace theme {

// Todos claros: el texto de la fila seleccionada va en negro sobre el acento
const Tema TEMAS[NUM_TEMAS] = {
    {"\xC3\x81mbar", rgb(255, 160, 0)},   // «Ámbar»: el de los menús de VCR
    {"Verde", rgb(60, 220, 90)},
    {"Cian", rgb(40, 200, 255)},
    {"Rosa", rgb(255, 90, 170)},
};

uint16_t ACENTO = TEMAS[0].acento;

void aplicarTema(int indice) {
    if (indice < 0 || indice >= NUM_TEMAS) indice = 0;
    ACENTO = TEMAS[indice].acento;
}

}  // namespace theme
