// Cola de reproducción: qué canción suena y cuál va después.
// Guarda el «orden» de la lista (normal o barajado) y la posición en él.
// No toca el audio: devuelve índices de la biblioteca y la UI llama al player.
#pragma once

namespace cola {

enum class Repetir { No, Una, Todas };

// Empieza a partir de la canción «indice» de una lista de «total» canciones
void empezar(int indice, int total);
void limpiar();

int actual();       // índice en la biblioteca (-1 si no hay nada)
int posicion();     // 0, 1, 2... dentro del orden de reproducción
int total();

// Cambian de canción. Devuelven el nuevo índice o -1 si se acabó la lista
int siguiente();           // pulsación del usuario: ignora «repetir una»
int alTerminar();          // la canción llegó al final: respeta «repetir una»
int anterior();

void aleatorio(bool si);   // rebaraja lo que queda sin cortar la canción actual
bool aleatorio();
void repetir(Repetir r);
Repetir repetir();

}  // namespace cola
