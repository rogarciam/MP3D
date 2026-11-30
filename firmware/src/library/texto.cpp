#include "library/texto.h"
#include <string.h>

namespace {

// Cirílico (ruso y ucraniano básicos), de U+0410 'А' a U+044F 'я'
const char* const CIRILICO[64] = {
    "A", "B", "V", "G", "D", "E", "Zh", "Z", "I", "Y", "K", "L", "M", "N", "O", "P",
    "R", "S", "T", "U", "F", "Kh", "Ts", "Ch", "Sh", "Shch", "", "Y", "", "E", "Yu", "Ya",
    "a", "b", "v", "g", "d", "e", "zh", "z", "i", "y", "k", "l", "m", "n", "o", "p",
    "r", "s", "t", "u", "f", "kh", "ts", "ch", "sh", "shch", "", "y", "", "e", "yu", "ya",
};

// Latin-1 de U+00C0 a U+00FF. nullptr = la fuente lo tiene, se deja tal cual
const char* const LATIN1[64] = {
    "A", nullptr, "A", "A", "A", "A", "AE", "C",       // À Á Â Ã Ä Å Æ Ç
    "E", nullptr, "E", "E", "I", nullptr, "I", "I",    // È É Ê Ë Ì Í Î Ï
    "D", nullptr, "O", nullptr, "O", "O", "O", "x",    // Ð Ñ Ò Ó Ô Õ Ö ×
    "O", "U", nullptr, "U", nullptr, "Y", "Th", "ss",  // Ø Ù Ú Û Ü Ý Þ ß
    "a", nullptr, "a", "a", "a", "a", "ae", "c",       // à á â ã ä å æ ç
    "e", nullptr, "e", "e", "i", nullptr, "i", "i",    // è é ê ë ì í î ï
    "d", nullptr, "o", nullptr, "o", "o", "o", "/",    // ð ñ ò ó ô õ ö ÷
    "o", "u", nullptr, "u", nullptr, "y", "th", "y",   // ø ù ú û ü ý þ ÿ
};

void anadirBytes(texto::Destino& d, const char* s) {
    size_t n = strlen(s);
    if (d.len + n + 1 > d.tam) return;   // no cabe entero: se descarta
    memcpy(d.buf + d.len, s, n);
    d.len += n;
    d.buf[d.len] = '\0';
}

void anadirUtf8(texto::Destino& d, uint32_t c) {
    char b[4];
    if (c < 0x80) {
        b[0] = (char)c; b[1] = 0;
    } else {   // todos los que dejamos pasar caben en 2 bytes
        b[0] = (char)(0xC0 | (c >> 6));
        b[1] = (char)(0x80 | (c & 0x3F));
        b[2] = 0;
    }
    anadirBytes(d, b);
}

// Versión «plegada» de un carácter para ordenar: minúscula y sin tilde
uint32_t plegar(uint32_t c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c >= 0xC0 && c <= 0xFF) {
        const char* base = LATIN1[c - 0xC0];
        if (base) c = (uint8_t)base[0];
        else if (c == 0xD1 || c == 0xF1) return 'n';   // ñ junto a la n
        else {
            switch (c) {   // las que la fuente sí tiene
                case 0xC1: case 0xE1: return 'a';
                case 0xC9: case 0xE9: return 'e';
                case 0xCD: case 0xED: return 'i';
                case 0xD3: case 0xF3: return 'o';
                case 0xDA: case 0xFA: case 0xDC: case 0xFC: return 'u';
            }
        }
        if (c >= 'A' && c <= 'Z') c += 32;
    }
    return c;
}

}  // namespace

namespace texto {

void Destino::anadir(uint32_t c) {
    if (c == 0) return;
    if (c == '\t' || c == '\n' || c == '\r' || c == 0xA0) c = ' ';
    if (c < 0x20 || c == 0x7F) return;

    if (c < 0x80) {
        anadirUtf8(*this, c);
    } else if (c >= 0xC0 && c <= 0xFF) {
        const char* sustituto = LATIN1[c - 0xC0];
        if (sustituto) anadirBytes(*this, sustituto);
        else anadirUtf8(*this, c);
    } else if (c >= 0x410 && c <= 0x44F) {
        anadirBytes(*this, CIRILICO[c - 0x410]);
    } else {
        switch (c) {
            case 0xA1: case 0xBF: case 0xBA: case 0xAA: case 0xB7:   // ¡ ¿ º ª ·
                anadirUtf8(*this, c); break;
            case 0xB4: case 0x2018: case 0x2019: case 0x201B: anadirBytes(*this, "'"); break;
            case 0xAB: case 0xBB: case 0x201C: case 0x201D: anadirBytes(*this, "\""); break;
            case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014: case 0x2212:
                anadirBytes(*this, "-"); break;
            case 0x2026: anadirBytes(*this, "..."); break;
            case 0x401: anadirBytes(*this, "Yo"); break;   // Ё
            case 0x451: anadirBytes(*this, "yo"); break;   // ё
            case 0x404: anadirBytes(*this, "Ye"); break;   // Є
            case 0x454: anadirBytes(*this, "ye"); break;
            case 0x406: anadirBytes(*this, "I"); break;    // І
            case 0x456: anadirBytes(*this, "i"); break;
            case 0x407: anadirBytes(*this, "Yi"); break;   // Ї
            case 0x457: anadirBytes(*this, "yi"); break;
            case 0x490: anadirBytes(*this, "G"); break;    // Ґ
            case 0x491: anadirBytes(*this, "g"); break;
            default: break;   // emojis y demás: fuera
        }
    }
}

void desdeLatin1(const uint8_t* datos, size_t n, Destino& d) {
    for (size_t i = 0; i < n && datos[i]; i++) d.anadir(datos[i]);
}

void desdeUtf16(const uint8_t* datos, size_t n, bool bigEndian, Destino& d) {
    size_t i = 0;
    // Marca de orden de bytes (BOM)
    if (n >= 2 && datos[0] == 0xFF && datos[1] == 0xFE) { bigEndian = false; i = 2; }
    else if (n >= 2 && datos[0] == 0xFE && datos[1] == 0xFF) { bigEndian = true; i = 2; }

    for (; i + 1 < n; i += 2) {
        uint32_t u = bigEndian ? (datos[i] << 8) | datos[i + 1] : (datos[i + 1] << 8) | datos[i];
        if (u == 0) break;
        if (u >= 0xD800 && u <= 0xDBFF && i + 3 < n) {   // par sustituto (emojis)
            i += 2;
            continue;
        }
        d.anadir(u);
    }
}

void desdeUtf8(const uint8_t* datos, size_t n, Destino& d) {
    // Copia a un búfer con terminador para usar siguiente()
    char tmp[256];
    if (n >= sizeof(tmp)) n = sizeof(tmp) - 1;
    memcpy(tmp, datos, n);
    tmp[n] = '\0';
    const char* p = tmp;
    while (*p) d.anadir(siguiente(p));
}

uint32_t siguiente(const char*& p) {
    const uint8_t* s = (const uint8_t*)p;
    uint32_t c = s[0];
    int extra = 0;
    if (c < 0x80) extra = 0;
    else if ((c & 0xE0) == 0xC0) { c &= 0x1F; extra = 1; }
    else if ((c & 0xF0) == 0xE0) { c &= 0x0F; extra = 2; }
    else if ((c & 0xF8) == 0xF0) { c &= 0x07; extra = 3; }
    else { p++; return '?'; }   // byte suelto inválido

    for (int i = 1; i <= extra; i++) {
        if ((s[i] & 0xC0) != 0x80) { p += i; return '?'; }
        c = (c << 6) | (s[i] & 0x3F);
    }
    p += 1 + extra;
    return c;
}

void recortar(const char* origen, char* destino, size_t tam, size_t maxCaracteres) {
    // ¿Cabe entero?
    size_t total = 0;
    for (const char* p = origen; *p; siguiente(p)) total++;
    const bool cabe = total <= maxCaracteres;
    const size_t usar = cabe ? total : (maxCaracteres >= 2 ? maxCaracteres - 2 : 0);

    const char* p = origen;
    for (size_t i = 0; i < usar && *p; i++) siguiente(p);
    size_t bytes = (size_t)(p - origen);
    if (bytes + 3 > tam) bytes = tam > 3 ? tam - 3 : 0;
    memcpy(destino, origen, bytes);
    destino[bytes] = '\0';
    if (!cabe && bytes + 3 <= tam) strcat(destino, "..");
}

int comparar(const char* a, const char* b) {
    for (;;) {
        // ¿ y ¡ no cuentan para ordenar
        while (*a && ((uint8_t)a[0] == 0xC2 && ((uint8_t)a[1] == 0xBF || (uint8_t)a[1] == 0xA1))) a += 2;
        while (*b && ((uint8_t)b[0] == 0xC2 && ((uint8_t)b[1] == 0xBF || (uint8_t)b[1] == 0xA1))) b += 2;
        if (!*a || !*b) return (*a ? 1 : 0) - (*b ? 1 : 0);
        uint32_t ca = plegar(siguiente(a));
        uint32_t cb = plegar(siguiente(b));
        if (ca != cb) return ca < cb ? -1 : 1;
    }
}

void limpiarEspacios(char* s) {
    size_t n = strlen(s);
    while (n && s[n - 1] == ' ') s[--n] = '\0';
    size_t i = 0;
    while (s[i] == ' ') i++;
    if (i) memmove(s, s + i, n - i + 1);
}

}  // namespace texto
