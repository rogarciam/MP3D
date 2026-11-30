#include "input/input.h"
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include "input/wheel.h"
#include "pins.h"

namespace {
// --- Ajustes ---
constexpr uint32_t PERIODO_MS = 2;          // cada cuánto se revisa todo
// Rueda de ratón: reposa tanto en A=B=0 como en A=B=1, es decir, cada
// posición de reposo está a 2 cuentas de la siguiente (medido en el MP3D)
constexpr int32_t  CUENTAS_POR_CLIC = 2;
constexpr bool     INVERTIR_GIRO = false;   // si horario sale negativo → true
constexpr uint32_t ANTIRREBOTE_MS = 20;     // un botón tiene que estar estable esto
constexpr uint32_t LARGA_MS = 600;          // a partir de aquí es pulsación larga
constexpr uint32_t REPETIR_INICIAL_MS = 500; // margen tras la larga antes de repetir
constexpr uint32_t REPETIR_MS = 150;        // ritmo de repetición después
constexpr int      CORE_ENTRADA = 1;        // el audio irá en el otro núcleo
constexpr UBaseType_t PRIORIDAD = 3;        // por encima de loop() (1)

QueueHandle_t cola = nullptr;
volatile int32_t brutas = 0;

struct EstadoBoton {
    input::Boton id;
    uint8_t pin;
    bool pulsado = false;        // estado ya filtrado
    bool lectura = false;        // última lectura cruda
    uint32_t desdeLectura = 0;   // cuándo cambió la lectura cruda
    uint32_t desdePulsado = 0;   // cuándo empezó la pulsación
    bool largaEnviada = false;
    uint32_t proximaRepeticion = 0;

    EstadoBoton(input::Boton id_, uint8_t pin_) : id(id_), pin(pin_) {}
};

EstadoBoton botones[] = {
    {input::Boton::Enter, PIN_BTN_ENTER},
    {input::Boton::Back, PIN_BTN_BACK},
};

void enviar(input::Tipo t, input::Boton b, int8_t pasos, uint32_t ms) {
    input::Evento e{t, b, pasos, ms};
    xQueueSend(cola, &e, 0);   // si la cola está llena se descarta (no bloquea)
}

void revisarRueda(uint32_t ahora) {
    static int32_t resto = 0;   // cuentas que aún no llegan a un clic entero
    int32_t delta = wheel::leerCuentas();
    if (delta == 0) return;
    if (INVERTIR_GIRO) delta = -delta;
    brutas += delta;
    resto += delta;
    int32_t clics = resto / CUENTAS_POR_CLIC;   // trunca hacia 0: sirve en ambos sentidos
    if (clics == 0) return;
    resto -= clics * CUENTAS_POR_CLIC;
    enviar(input::Tipo::Giro, input::Boton::Ninguno, (int8_t)constrain(clics, -127, 127), ahora);
}

void revisarBoton(EstadoBoton& b, uint32_t ahora) {
    bool lectura = digitalRead(b.pin) == LOW;   // activos a nivel bajo
    if (lectura != b.lectura) {
        b.lectura = lectura;
        b.desdeLectura = ahora;
    }

    // Cambio de estado solo si la lectura lleva estable el tiempo de antirrebote
    if (b.lectura != b.pulsado && ahora - b.desdeLectura >= ANTIRREBOTE_MS) {
        b.pulsado = b.lectura;
        if (b.pulsado) {
            b.desdePulsado = ahora;
            b.largaEnviada = false;
        } else if (!b.largaEnviada) {
            enviar(input::Tipo::Corta, b.id, 0, ahora);
        }
    }

    if (!b.pulsado) return;
    if (!b.largaEnviada && ahora - b.desdePulsado >= LARGA_MS) {
        b.largaEnviada = true;
        b.proximaRepeticion = ahora + REPETIR_INICIAL_MS;
        enviar(input::Tipo::Larga, b.id, 0, ahora);
    } else if (b.largaEnviada && (int32_t)(ahora - b.proximaRepeticion) >= 0) {
        b.proximaRepeticion += REPETIR_MS;
        enviar(input::Tipo::Repetir, b.id, 0, ahora);
    }
}

void tareaEntrada(void*) {
    TickType_t ultimo = xTaskGetTickCount();
    for (;;) {
        uint32_t ahora = millis();
        revisarRueda(ahora);
        for (auto& b : botones) revisarBoton(b, ahora);
        vTaskDelayUntil(&ultimo, pdMS_TO_TICKS(PERIODO_MS));
    }
}
}  // namespace

namespace input {

void begin() {
    for (auto& b : botones) pinMode(b.pin, INPUT_PULLUP);
    wheel::begin();
    cola = xQueueCreate(32, sizeof(Evento));
    xTaskCreatePinnedToCore(tareaEntrada, "entrada", 3072, nullptr, PRIORIDAD,
                            nullptr, CORE_ENTRADA);
}

bool leer(Evento& e, uint32_t esperaMs) {
    return cola && xQueueReceive(cola, &e, pdMS_TO_TICKS(esperaMs)) == pdTRUE;
}

int32_t cuentasBrutas() { return brutas; }

const char* nombre(Tipo t) {
    switch (t) {
        case Tipo::Giro:    return "giro";
        case Tipo::Corta:   return "corta";
        case Tipo::Larga:   return "larga";
        case Tipo::Repetir: return "repetir";
    }
    return "?";
}

const char* nombre(Boton b) {
    switch (b) {
        case Boton::Enter: return "ENTER";
        case Boton::Back:  return "BACK";
        default:           return "-";
    }
}

}  // namespace input
