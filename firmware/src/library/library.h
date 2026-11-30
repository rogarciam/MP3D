// Biblioteca de música.
// Índice en la SD: /SONGS.DAT, con el mismo formato de registro que e-tunes
// (256 bytes por canción). Al arrancar se comprueba con una «firma» (número de
// archivos, tamaños y rutas) si la SD ha cambiado; solo entonces se vuelven a
// leer las etiquetas. Todo el índice se carga en PSRAM: la interfaz nunca
// tiene que tocar la SD para mostrar la lista.
#pragma once
#include <stdint.h>

namespace library {

#pragma pack(push, 1)
struct Cancion {             // registro de SONGS.DAT (compatible con e-tunes)
    uint16_t portada;        // 0xFFFF = sin portada
    char titulo[60];
    char artista[40];
    char album[40];
    char ruta[114];
};
#pragma pack(pop)
static_assert(sizeof(Cancion) == 256, "El registro de SONGS.DAT debe ocupar 256 bytes");

using Progreso = void (*)(int hechas, int total);

// Carga el índice o lo regenera si la SD cambió (avisando del progreso)
bool cargar(Progreso progreso);
int total();
const Cancion& cancion(int i);

}  // namespace library
