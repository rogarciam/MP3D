// Registro de diagnóstico por el puerto serie (115200).
// No se muestra nunca en pantalla. Cada línea lleva los ms desde el arranque.
// Además se guarda en memoria: si el monitor serie se abrió tarde,
// enviando cualquier tecla se vuelve a imprimir todo el registro.
#pragma once
#include <Arduino.h>

namespace logsys {
void begin();                                   // abre el serie (sin esperar)
void printf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void atenderSerie();                            // llamar en loop()
}

#define LOG(...) logsys::printf(__VA_ARGS__)
