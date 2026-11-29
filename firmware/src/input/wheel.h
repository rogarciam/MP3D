// Rueda (encoder rotatorio) leída por el contador hardware PCNT del ESP32-S3.
// El chip cuenta los flancos de A y B por su cuenta, con filtro anti-rebote:
// no hay interrupciones por cada paso, así que no roba tiempo al audio.
#pragma once
#include <stdint.h>

namespace wheel {
void begin();
int32_t leerCuentas();   // cuentas acumuladas desde la última llamada (+/-)
}
