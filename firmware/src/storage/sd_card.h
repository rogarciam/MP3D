// Tarjeta microSD en su propio bus SPI (HSPI = SPI3).
// La pantalla va en el otro (FSPI = SPI2): nunca compiten por el bus.
#pragma once
#include <stddef.h>

namespace sd_card {
bool begin();   // monta la tarjeta; se puede llamar otra vez para reintentar

// Busca el primer .mp3 (en /MUSIC y luego en la raíz). Solo para pruebas:
// la biblioteca de verdad llega con los menús.
bool primerMp3(char* ruta, size_t tam);
}
