// Duración de un MP3 sin decodificarlo.
// Mira la primera trama de audio:
//   - si trae cabecera Xing/Info o VBRI (MP3 de bitrate variable), usa su
//     número de tramas → duración exacta;
//   - si no (bitrate constante), tamaño del audio / bitrate.
#pragma once
#include <FS.h>
#include <stdint.h>

namespace mp3_info {

// f debe estar colocado al principio del audio (tras la etiqueta ID3).
// Devuelve 0 si no lo reconoce. Deja el archivo donde estaba.
uint32_t duracionMs(fs::File& f);

}  // namespace mp3_info
