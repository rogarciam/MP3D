// Biblioteca de música.
// Índice en la SD: /SONGS.DAT, con el mismo formato de registro que e-tunes
// (256 bytes por canción). Al arrancar se comprueba con una «firma» (número de
// archivos, tamaños y rutas) si la SD ha cambiado; solo entonces se vuelven a
// leer las etiquetas. Todo el índice se carga en PSRAM: la interfaz nunca
// tiene que tocar la SD para mostrar la lista.
//
// Artista y álbum salen de las etiquetas ID3. Si faltan, de las carpetas:
// /Artista/Álbum/cancion.mp3 (las dos carpetas que contienen el archivo).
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
const Cancion& cancion(int i);   // ordenadas por título

// --- Artistas y álbumes -----------------------------------------------------------
// Se calculan en memoria al cargar. Un «grupo» es un tramo de canciones seguidas
// de una lista ordenada que comparten artista (o álbum). Las canciones sin
// etiqueta forman un grupo «desconocido», que va al final.
struct Grupo {
    uint16_t inicio;   // posición del primer elemento en la lista
    uint16_t numero;   // cuántas canciones tiene
};

int numArtistas();
const char* nombreArtista(int g);   // «Artista desconocido» si no tiene
// Canciones del artista: por álbum y dentro de cada álbum por nombre de archivo
const uint16_t* cancionesArtista(int g, int& n);
// Álbumes de ese artista (tramos dentro de cancionesArtista). Devuelve cuántos
int albumesDeArtista(int g, const Grupo*& albumes);

int numAlbumes();
const char* nombreAlbum(int g);     // «Álbum desconocido» si no tiene
// Canciones del álbum, por nombre de archivo (suele llevar el número de pista)
const uint16_t* cancionesAlbum(int g, int& n);

// Nombre de un álbum a partir de una de sus canciones (índice de biblioteca)
const char* nombreAlbumDe(int cancion);

}  // namespace library
