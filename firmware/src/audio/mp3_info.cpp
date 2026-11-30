#include "audio/mp3_info.h"
#include <string.h>

namespace {

// kbit/s de Layer III según el índice de la cabecera
const uint16_t BITRATE_MPEG1[16] = {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0};
const uint16_t BITRATE_MPEG2[16] = {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0};
const uint32_t FRECUENCIAS[3][3] = {
    {44100, 48000, 32000},   // MPEG1
    {22050, 24000, 16000},   // MPEG2
    {11025, 12000, 8000},    // MPEG2.5
};

uint32_t be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

}  // namespace

namespace mp3_info {

uint32_t duracionMs(fs::File& f) {
    const uint32_t inicio = f.position();
    const uint32_t tamAudio = f.size() > inicio ? f.size() - inicio : 0;

    uint8_t buf[2048];
    size_t n = f.read(buf, sizeof(buf));
    f.seek(inicio);

    // Primera cabecera de trama válida (sincronismo 0xFFE + Layer III)
    for (size_t i = 0; i + 4 <= n; i++) {
        if (buf[i] != 0xFF || (buf[i + 1] & 0xE0) != 0xE0) continue;
        const uint8_t version = (buf[i + 1] >> 3) & 3;   // 3=MPEG1, 2=MPEG2, 0=MPEG2.5
        const uint8_t capa = (buf[i + 1] >> 1) & 3;      // 1 = Layer III
        const uint8_t idxBitrate = buf[i + 2] >> 4;
        const uint8_t idxFrecuencia = (buf[i + 2] >> 2) & 3;
        if (version == 1 || capa != 1 || idxBitrate == 0 || idxBitrate == 15 || idxFrecuencia == 3) {
            continue;
        }
        const bool mpeg1 = version == 3;
        const bool mono = (buf[i + 3] >> 6) == 3;
        const uint32_t frecuencia = FRECUENCIAS[mpeg1 ? 0 : (version == 2 ? 1 : 2)][idxFrecuencia];
        const uint32_t muestrasPorTrama = mpeg1 ? 1152 : 576;
        const uint32_t kbps = mpeg1 ? BITRATE_MPEG1[idxBitrate] : BITRATE_MPEG2[idxBitrate];

        // Cabecera Xing / Info (tras la información lateral de la trama)
        const size_t lateral = mpeg1 ? (mono ? 17 : 32) : (mono ? 9 : 17);
        const size_t xing = i + 4 + lateral;
        if (xing + 12 <= n && (!memcmp(buf + xing, "Xing", 4) || !memcmp(buf + xing, "Info", 4))) {
            const uint32_t flags = be32(buf + xing + 4);
            if (flags & 1) {
                const uint32_t tramas = be32(buf + xing + 8);
                return (uint32_t)((uint64_t)tramas * muestrasPorTrama * 1000 / frecuencia);
            }
        }
        // Cabecera VBRI (codificador de Fraunhofer), siempre a 32 bytes
        const size_t vbri = i + 4 + 32;
        if (vbri + 18 <= n && !memcmp(buf + vbri, "VBRI", 4)) {
            const uint32_t tramas = be32(buf + vbri + 14);
            return (uint32_t)((uint64_t)tramas * muestrasPorTrama * 1000 / frecuencia);
        }
        // Bitrate constante
        return (uint32_t)((uint64_t)tamAudio * 8 / kbps);
    }
    return 0;
}

}  // namespace mp3_info
