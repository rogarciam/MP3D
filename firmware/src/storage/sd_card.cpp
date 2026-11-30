#include "storage/sd_card.h"
#include <SD.h>
#include <SPI.h>
#include "pins.h"
#include "system/log.h"

namespace {
constexpr uint32_t FRECUENCIA_SD = 20000000;   // 20 MHz, conservador
SPIClass spiSD(HSPI);
bool busIniciado = false;
}  // namespace

namespace sd_card {

bool begin() {
    if (!busIniciado) {
        spiSD.begin(PIN_SD_SCK, PIN_SD_MISO, PIN_SD_MOSI, PIN_SD_CS);
        busIniciado = true;
    }
    SD.end();   // por si un intento anterior quedó a medias

    if (!SD.begin(PIN_SD_CS, spiSD, FRECUENCIA_SD)) return false;

    const char* tipo = "?";
    switch (SD.cardType()) {
        case CARD_MMC:  tipo = "MMC"; break;
        case CARD_SD:   tipo = "SDSC"; break;
        case CARD_SDHC: tipo = "SDHC/SDXC"; break;
        default: break;
    }
    LOG("SD montada: %s, %llu MB", tipo, SD.cardSize() / (1024ULL * 1024ULL));
    return true;
}

}  // namespace sd_card
