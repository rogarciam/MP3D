#include "system/log.h"
#include <stdarg.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace {
// Copia del registro del arranque (lo que no quepa se pierde, sin problema)
char registro[2048];
size_t usado = 0;
SemaphoreHandle_t mutex = nullptr;   // varias tareas escriben a la vez
}

namespace logsys {

void begin() {
    // Con USB nativo, si el PC no está escuchando, lo escrito se queda en
    // este búfer en vez de bloquear el arranque
    mutex = xSemaphoreCreateMutex();
    Serial.setTxBufferSize(2048);
    Serial.begin(115200);
}

void printf(const char* fmt, ...) {
    char linea[160];
    int n = snprintf(linea, sizeof(linea), "[%6lu ms] ", (unsigned long)millis());
    va_list args;
    va_start(args, fmt);
    vsnprintf(linea + n, sizeof(linea) - n, fmt, args);
    va_end(args);

    if (mutex) xSemaphoreTake(mutex, portMAX_DELAY);
    Serial.println(linea);

    size_t len = strlen(linea);
    if (usado + len + 2 < sizeof(registro)) {
        memcpy(registro + usado, linea, len);
        usado += len;
        registro[usado++] = '\n';
        registro[usado] = '\0';
    }
    if (mutex) xSemaphoreGive(mutex);
}

void atenderSerie() {
    if (!Serial.available()) return;
    while (Serial.available()) Serial.read();
    Serial.println("----- registro del arranque -----");
    Serial.print(registro);
    Serial.println("---------------------------------");
}

}  // namespace logsys
