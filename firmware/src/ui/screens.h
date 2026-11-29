// Pantallas del arranque. Cada función compone la pantalla completa
// en el lienzo y la presenta.
#pragma once

namespace screens {
void logo();          // «MP3D» con la fuente VCR
void sinTarjeta();    // aviso: falta la microSD

// Prueba de la fase 3: logo con barra de volumen (se redibuja en cada paso)
void logoConVolumen(int nivel, int maximo, bool pausado);
}
