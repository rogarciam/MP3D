// Lector de la SD para el audio.
// Una tarea propia lee el archivo a bloques y llena un búfer grande en PSRAM.
// El decodificador solo lee de ese búfer: si la SD se queda ocupada un momento,
// la música sigue sonando con lo que ya hay guardado.
#pragma once
#include <AudioFileSource.h>
#include <stddef.h>

namespace lector_sd {

constexpr size_t TAMANO_BUFER = 256 * 1024;   // ~16 s de MP3 a 128 kbps

bool begin();                    // reserva el búfer y crea la tarea
bool abrir(const char* ruta);    // cierra lo anterior, salta la etiqueta ID3 y empieza
void cerrar();
size_t nivel();                  // bytes guardados ahora mismo
bool archivoLeido();             // ya se leyó todo el archivo (queda lo del búfer)
uint32_t esperas();              // veces que el decodificador encontró el búfer vacío
uint32_t duracionMs();           // duración de la canción abierta (0 = desconocida)

AudioFileSource& fuente();       // lo que se le da al decodificador

}  // namespace lector_sd
