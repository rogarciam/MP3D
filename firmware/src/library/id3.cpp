#include "library/id3.h"
#include <string.h>
#include "library/texto.h"

namespace {

uint32_t syncsafe(const uint8_t* b) {
    return ((uint32_t)(b[0] & 0x7F) << 21) | ((uint32_t)(b[1] & 0x7F) << 14) |
           ((uint32_t)(b[2] & 0x7F) << 7) | (b[3] & 0x7F);
}

uint32_t bigEndian(const uint8_t* b, int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; i++) v = (v << 8) | b[i];
    return v;
}

// Texto de un marco ID3v2: el primer byte dice la codificación
void decodificar(const uint8_t* datos, size_t n, char* destino, size_t tam) {
    texto::Destino d(destino, tam);
    if (n < 2) return;
    const uint8_t* t = datos + 1;
    size_t m = n - 1;
    switch (datos[0]) {
        case 0: texto::desdeLatin1(t, m, d); break;
        case 1: texto::desdeUtf16(t, m, false, d); break;   // con BOM
        case 2: texto::desdeUtf16(t, m, true, d); break;    // UTF-16BE
        case 3: texto::desdeUtf8(t, m, d); break;
        default: break;
    }
    texto::limpiarEspacios(destino);
}

void leerV2(fs::File& f, const uint8_t* cab, id3::Etiquetas& e) {
    const uint8_t version = cab[3];
    const uint32_t fin = 10 + syncsafe(cab + 6);
    uint32_t pos = 10;

    if (cab[5] & 0x40) {   // cabecera extendida
        uint8_t ext[4];
        if (f.read(ext, 4) != 4) return;
        pos += (version == 4) ? syncsafe(ext) : 4 + bigEndian(ext, 4);
    }

    const int tamCab = (version == 2) ? 6 : 10;
    int pendientes = 4;
    char artistaAlbum[sizeof(e.artista)] = "";
    uint8_t marco[10];
    uint8_t datos[256];

    while (pendientes > 0 && pos + tamCab <= fin) {
        if (!f.seek(pos) || f.read(marco, tamCab) != (size_t)tamCab) break;
        if (marco[0] == 0) break;   // relleno: no hay más marcos

        uint32_t tam;
        char id[5] = {0};
        if (version == 2) {
            memcpy(id, marco, 3);
            tam = bigEndian(marco + 3, 3);
        } else {
            memcpy(id, marco, 4);
            tam = (version == 4) ? syncsafe(marco + 4) : bigEndian(marco + 4, 4);
        }
        if (tam == 0 || pos + tamCab + tam > fin) break;

        char* destino = nullptr;
        size_t tamDestino = 0;
        if (!strcmp(id, "TIT2") || !strcmp(id, "TT2")) { destino = e.titulo; tamDestino = sizeof(e.titulo); }
        else if (!strcmp(id, "TPE1") || !strcmp(id, "TP1")) { destino = e.artista; tamDestino = sizeof(e.artista); }
        else if (!strcmp(id, "TALB") || !strcmp(id, "TAL")) { destino = e.album; tamDestino = sizeof(e.album); }
        else if (!strcmp(id, "TPE2") || !strcmp(id, "TP2")) { destino = artistaAlbum; tamDestino = sizeof(artistaAlbum); }

        if (destino && destino[0] == '\0') {
            size_t n = tam < sizeof(datos) ? tam : sizeof(datos);
            if (f.read(datos, n) == n) decodificar(datos, n, destino, tamDestino);
            pendientes--;
        }
        pos += tamCab + tam;   // la portada (APIC) se salta aquí sin leerla
    }

    // El «artista del álbum» manda: así «X feat. Y» no crea un artista aparte
    if (artistaAlbum[0]) strlcpy(e.artista, artistaAlbum, sizeof(e.artista));
}

void leerV1(fs::File& f, id3::Etiquetas& e) {
    if (f.size() < 128 || !f.seek(f.size() - 128)) return;
    uint8_t t[128];
    if (f.read(t, 128) != 128 || memcmp(t, "TAG", 3) != 0) return;

    struct { const uint8_t* origen; char* destino; size_t tam; } campos[] = {
        {t + 3, e.titulo, sizeof(e.titulo)},
        {t + 33, e.artista, sizeof(e.artista)},
        {t + 63, e.album, sizeof(e.album)},
    };
    for (auto& c : campos) {
        if (c.destino[0]) continue;
        texto::Destino d(c.destino, c.tam);
        texto::desdeLatin1(c.origen, 30, d);
        texto::limpiarEspacios(c.destino);
    }
}

}  // namespace

namespace id3 {

void leer(fs::File& f, Etiquetas& e) {
    e.titulo[0] = e.artista[0] = e.album[0] = '\0';
    uint8_t cab[10];
    if (f.seek(0) && f.read(cab, 10) == 10 && !memcmp(cab, "ID3", 3) && cab[3] >= 2 && cab[3] <= 4) {
        leerV2(f, cab, e);
    }
    if (!e.titulo[0] || !e.artista[0]) leerV1(f, e);
}

}  // namespace id3
