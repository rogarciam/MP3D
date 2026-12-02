// Nivel de la batería (LiPo de una celda) leído por el ADC del GPIO7.
//
// Necesita el divisor de tensión R1/R2 (100k/100k) de la PCB, que AÚN NO
// ESTÁ SOLDADO. Mientras HAS_BAT_DIVIDER valga 0 (pins.h), disponible()
// devuelve false y la interfaz no muestra nada de la batería.
// Al soldarlo: poner HAS_BAT_DIVIDER a 1 y comprobar con un multímetro que
// la tensión que da el registro coincide con la de la batería.
#pragma once

namespace bateria {
void begin();
void atender();          // en loop(): mide cada pocos segundos
bool disponible();
int porcentaje();        // 0..100 (-1 si no hay lectura)
int milivoltios();       // tensión de la batería (para comprobarla)
}
