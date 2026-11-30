// Pantallas del arranque. Cada función compone la pantalla completa
// en el lienzo y la presenta.
#pragma once

namespace screens {
void logo();          // «MP3D» con la fuente VCR
void sinTarjeta();    // aviso: falta la microSD

// Progreso mientras se leen las etiquetas de la SD
void biblioteca(int hechas, int total);
}
