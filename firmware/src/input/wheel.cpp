#include "input/wheel.h"
#include <driver/gpio.h>
#include <driver/pcnt.h>
#include <stdlib.h>
#include "pins.h"

namespace {
constexpr pcnt_unit_t UNIDAD = PCNT_UNIT_0;
// Filtro: ignora pulsos más cortos que 1023 ciclos de 80 MHz (~12,8 µs)
constexpr uint16_t FILTRO = 1023;
// El contador es de 16 bits: se pone a 0 antes de acercarse al límite
constexpr int16_t LIMITE = 30000;
constexpr int16_t UMBRAL_LIMPIEZA = 16000;

int16_t anterior = 0;

// Cuadratura completa (x4): cada canal cuenta los dos flancos de una señal
// y usa la otra para saber el sentido. 4 cuentas por ciclo completo de A/B.
void configurarCanal(pcnt_channel_t canal, int pulso, int control,
                     pcnt_count_mode_t subida, pcnt_count_mode_t bajada) {
    pcnt_config_t c = {};
    c.pulse_gpio_num = pulso;
    c.ctrl_gpio_num = control;
    c.lctrl_mode = PCNT_MODE_REVERSE;   // control a 0: invierte el sentido
    c.hctrl_mode = PCNT_MODE_KEEP;
    c.pos_mode = subida;
    c.neg_mode = bajada;
    c.counter_h_lim = LIMITE;
    c.counter_l_lim = -LIMITE;
    c.unit = UNIDAD;
    c.channel = canal;
    pcnt_unit_config(&c);
}
}  // namespace

namespace wheel {

void begin() {
    configurarCanal(PCNT_CHANNEL_0, PIN_ENC_A, PIN_ENC_B, PCNT_COUNT_DEC, PCNT_COUNT_INC);
    configurarCanal(PCNT_CHANNEL_1, PIN_ENC_B, PIN_ENC_A, PCNT_COUNT_INC, PCNT_COUNT_DEC);

    // El encoder conecta a GND: pull-ups internos (la PCB no lleva resistencias)
    gpio_pullup_en((gpio_num_t)PIN_ENC_A);
    gpio_pullup_en((gpio_num_t)PIN_ENC_B);

    pcnt_set_filter_value(UNIDAD, FILTRO);
    pcnt_filter_enable(UNIDAD);
    pcnt_counter_pause(UNIDAD);
    pcnt_counter_clear(UNIDAD);
    pcnt_counter_resume(UNIDAD);
    anterior = 0;
}

int32_t leerCuentas() {
    int16_t ahora = 0;
    pcnt_get_counter_value(UNIDAD, &ahora);
    int32_t delta = (int32_t)ahora - anterior;
    anterior = ahora;
    if (abs(ahora) > UMBRAL_LIMPIEZA) {
        pcnt_counter_clear(UNIDAD);
        anterior = 0;
    }
    return delta;
}

}  // namespace wheel
