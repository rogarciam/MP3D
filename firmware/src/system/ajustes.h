// Ajustes del usuario que se recuerdan al apagar (memoria flash, NVS).
// Para no desgastar la flash, un cambio no se guarda al momento: se espera
// a que pasen unos segundos sin más cambios (girar la rueda del volumen
// generaría decenas de escrituras seguidas).
#pragma once
#include <stdint.h>

namespace ajustes {

constexpr int BRILLO_MIN = 1;
constexpr int BRILLO_MAX = 10;

struct Valores {
    uint8_t brillo;      // BRILLO_MIN..BRILLO_MAX
    uint8_t volumen;     // 0..player::VOLUMEN_MAX
    uint8_t tema;        // índice en theme::TEMAS
    uint8_t aleatorio;   // 0/1
    uint8_t repetir;     // 0 no, 1 una, 2 todas
};

void cargar();          // al arrancar (si no hay nada guardado, valores por defecto)
Valores& valores();     // para leer y cambiar; tras cambiar, llamar a guardarLuego()
void guardarLuego();
void atender();         // en loop(): guarda cuando toca

float nivelBrillo();    // brillo como nivel de la luz (0.1..1.0)

}  // namespace ajustes
