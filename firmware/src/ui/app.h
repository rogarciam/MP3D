// La interfaz: máquina de estados de pantallas + bucle de dibujo.
// Corre en loop() (núcleo 1). Lee eventos de input, da órdenes al player
// y redibuja solo cuando algo cambia, como mucho a ~60 fotogramas por segundo.
//
// Pantallas (cada una con su manejador y su dibujo):
//   Menú principal → Canciones
// BACK siempre vuelve atrás; BACK mantenido vuelve al menú principal.
#pragma once

namespace app {
void begin();   // prepara las pantallas y dibuja el menú principal
void loop();
}
