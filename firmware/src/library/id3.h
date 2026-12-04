// Lectura de etiquetas de un MP3: título, artista y álbum.
// Como artista se usa el «artista del álbum» (TPE2) si lo hay, y si no el de
// la canción (TPE1): así las colaboraciones no parten la lista de artistas.
// Soporta ID3v2.2/2.3/2.4 (al principio del archivo) e ID3v1 (al final).
// Salta la portada y los demás bloques sin leerlos.
#pragma once
#include <FS.h>

namespace id3 {

struct Etiquetas {
    char titulo[60];
    char artista[40];
    char album[40];
};

// Rellena lo que encuentre; lo que no, queda como cadena vacía
void leer(fs::File& f, Etiquetas& e);

}  // namespace id3
