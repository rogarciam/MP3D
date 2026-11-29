// DAC PCM5102A por I2S. Este módulo es el único dueño del periférico I2S.
// Arranca enviando silencio, para que los relojes del DAC estén estables
// antes de que suene nada (evita el «clac»).
#pragma once
#include <stddef.h>
#include <stdint.h>

namespace dac {
bool begin();
void frecuencia(uint32_t hz);                               // 44100, 48000...
size_t escribir(const void* datos, size_t bytes, uint32_t esperaMs);  // bytes aceptados
uint32_t huecos();   // veces que el DAC se quedó sin datos desde la última llamada
}
