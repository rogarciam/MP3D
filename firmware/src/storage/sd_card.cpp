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

namespace {
bool esMp3(const char* nombre) {
    size_t n = strlen(nombre);
    return n > 4 && strcasecmp(nombre + n - 4, ".mp3") == 0;
}

bool buscar(File dir, char* ruta, size_t tam, int profundidad) {
    for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
        const char* nombre = f.name();
        bool oculto = nombre[0] == '.';   // p. ej. ._cancion.mp3 de macOS
        if (!oculto && !f.isDirectory() && esMp3(nombre) && f.size() > 0) {
            strlcpy(ruta, f.path(), tam);
            return true;
        }
        if (!oculto && f.isDirectory() && profundidad > 0 && buscar(f, ruta, tam, profundidad - 1)) {
            return true;
        }
    }
    return false;
}
}  // namespace

bool primerMp3(char* ruta, size_t tam) {
    for (const char* inicio : {"/MUSIC", "/"}) {
        File dir = SD.open(inicio);
        if (dir && dir.isDirectory() && buscar(dir, ruta, tam, 3)) return true;
    }
    return false;
}

}  // namespace sd_card
