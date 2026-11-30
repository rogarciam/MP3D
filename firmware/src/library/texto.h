// Utilidades de texto para la biblioteca y la interfaz.
// Todo el texto va en UTF-8, pero solo con los caracteres que tiene la fuente
// VCR (ASCII + áéíóú ñ ü ¿¡ º ª ·). Lo demás se adapta:
//   - cirílico → alfabeto latino  («Баня» → «Banya»)
//   - otras letras con tilde → letra base («ç» → «c», «à» → «a»)
//   - comillas y guiones tipográficos → sus equivalentes simples
//   - emojis y símbolos desconocidos → se omiten
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace texto {

// Acumula texto en un búfer de tamaño fijo, sin pasarse nunca
struct Destino {
    char* buf;
    size_t tam;
    size_t len;
    Destino(char* b, size_t t) : buf(b), tam(t), len(0) { if (t) b[0] = '\0'; }
    void anadir(uint32_t codigo);   // adapta el carácter a la fuente
};

// Conversores desde lo que aparece en las etiquetas ID3 y los nombres de archivo
void desdeLatin1(const uint8_t* datos, size_t n, Destino& d);
void desdeUtf16(const uint8_t* datos, size_t n, bool bigEndian, Destino& d);
void desdeUtf8(const uint8_t* datos, size_t n, Destino& d);

// Lee el siguiente carácter UTF-8 (tolerante con bytes inválidos)
uint32_t siguiente(const char*& p);

// Copia como mucho maxCaracteres; si no cabe, termina en ".."
void recortar(const char* origen, char* destino, size_t tam, size_t maxCaracteres);

// Orden alfabético sin distinguir mayúsculas ni tildes
int comparar(const char* a, const char* b);

// Quita espacios al principio y al final (en el sitio)
void limpiarEspacios(char* s);

}  // namespace texto
