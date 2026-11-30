// Tarjeta microSD en su propio bus SPI (HSPI = SPI3).
// La pantalla va en el otro (FSPI = SPI2): nunca compiten por el bus.
#pragma once

namespace sd_card {
bool begin();   // monta la tarjeta; se puede llamar otra vez para reintentar
}
