// Retroiluminación de la pantalla por PWM (GPIO3).
// Los niveles van de 0.0 a 1.0 en brillo *percibido*: se corrige con gamma
// para que el 50 % parezca la mitad de brillo y los fundidos se vean uniformes.
#pragma once
#include <stdint.h>

namespace backlight {
void begin();                              // PWM en marcha, luz apagada
void set(float nivel);                     // cambio inmediato
void fadeTo(float nivel, uint32_t ms);     // fundido suave (bloquea ms)
float nivel();
}
