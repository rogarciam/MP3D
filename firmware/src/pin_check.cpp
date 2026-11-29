// Comprobación en compilación: los pines de TFT_eSPI (platformio.ini)
// tienen que ser los mismos que los de pins.h. Si no, no compila.
#include <TFT_eSPI.h>
#include "pins.h"

static_assert(TFT_SCLK == PIN_TFT_SCLK, "TFT_SCLK no coincide con pins.h");
static_assert(TFT_MOSI == PIN_TFT_MOSI, "TFT_MOSI no coincide con pins.h");
static_assert(TFT_CS   == PIN_TFT_CS,   "TFT_CS no coincide con pins.h");
static_assert(TFT_DC   == PIN_TFT_DC,   "TFT_DC no coincide con pins.h");
static_assert(TFT_RST  == PIN_TFT_RST,  "TFT_RST no coincide con pins.h");

// TFT_eSPI escribe directamente en los registros del SPI de la pantalla.
// Si la dirección no es la del periférico SPI2, se cuelga al arrancar
// (StoreProhibited en begin_tft_write). Ver USE_FSPI_PORT en platformio.ini.
static_assert(REG_SPI_BASE(SPI_PORT) == DR_REG_SPI2_BASE,
              "TFT_eSPI apunta a un SPI incorrecto: falta -DUSE_FSPI_PORT");
