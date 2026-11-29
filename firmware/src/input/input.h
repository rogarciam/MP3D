// Entrada del usuario: rueda + botones ENTER y BACK.
// Una tarea propia lo revisa cada 2 ms y deja eventos en una cola.
// Quien quiera los eventos (la UI) los recoge con leer(), a su ritmo.
#pragma once
#include <stdint.h>

namespace input {

enum class Tipo : uint8_t {
    Giro,      // la rueda avanzó «pasos» clics (+ horario, - antihorario)
    Corta,     // pulsación corta (se envía al soltar)
    Larga,     // se mantuvo pulsado el tiempo de pulsación larga
    Repetir,   // sigue pulsado después de la larga (se repite)
};

enum class Boton : uint8_t { Ninguno, Enter, Back };

struct Evento {
    Tipo tipo;
    Boton boton;     // Ninguno en los giros
    int8_t pasos;    // solo en los giros
    uint32_t ms;     // instante del evento (para la aceleración de la rueda)
};

void begin();
bool leer(Evento& e, uint32_t esperaMs);   // false si no llegó nada

// Diagnóstico: cuentas brutas del encoder desde el arranque (para calibrar)
int32_t cuentasBrutas();

const char* nombre(Tipo t);
const char* nombre(Boton b);

}  // namespace input
