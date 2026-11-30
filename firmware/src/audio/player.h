// Reproductor: tarea de audio con la prioridad más alta, en el núcleo 0.
// Recibe órdenes por una cola y nunca espera a la pantalla ni a la entrada.
// Solo sabe reproducir «un archivo»: qué canción va después lo decide la cola
// de reproducción (playback/cola), que vive en la interfaz.
#pragma once
#include <stdint.h>

namespace player {

constexpr int VOLUMEN_MAX = 30;

struct Estado {
    bool sonando;           // hay canción cargada (aunque esté en pausa)
    bool pausado;
    int volumen;            // 0..VOLUMEN_MAX
    uint32_t posicionMs;    // por dónde va la canción
    uint32_t duracionMs;    // 0 = desconocida
    uint32_t terminadas;    // canciones que han llegado al final (para pasar a la siguiente)
    uint32_t huecos;        // cortes reales: el DAC se quedó sin datos
    uint32_t esperasSd;     // veces que el búfer de la SD estuvo vacío
    uint32_t nivelMinKB;    // lo más bajo que ha estado el búfer (KB)
};

bool begin();
void reproducir(const char* ruta);   // empieza desde el principio
void alternarPausa();                // con fundido de ~90 ms, sin «clic»
void parar();
void volumen(int nivel);             // se aplica al momento, sin pasar por la cola
Estado estado();

}  // namespace player
