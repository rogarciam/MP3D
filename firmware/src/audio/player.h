// Reproductor: tarea de audio con la prioridad más alta, en el núcleo 0.
// Recibe órdenes por una cola y nunca espera a la pantalla ni a la entrada.
#pragma once
#include <stdint.h>

namespace player {

constexpr int VOLUMEN_MAX = 30;

struct Estado {
    bool sonando;           // hay canción cargada (aunque esté en pausa)
    bool pausado;
    int volumen;            // 0..VOLUMEN_MAX
    uint32_t huecos;        // cortes reales: el DAC se quedó sin datos
    uint32_t esperasSd;     // veces que el búfer de la SD estuvo vacío
    uint32_t nivelMinKB;    // lo más bajo que ha estado el búfer (KB)
    uint32_t terminadas;    // canciones que han llegado al final (para pasar a la siguiente)
};

bool begin();
void reproducir(const char* ruta);
void alternarPausa();
void volumen(int nivel);   // se aplica al momento, sin pasar por la cola
void repetir(bool si);     // al acabar, vuelve a empezar la misma canción
Estado estado();

}  // namespace player
