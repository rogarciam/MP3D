#include "audio/dac.h"
#include <driver/i2s.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "pins.h"
#include "system/log.h"

namespace {
constexpr i2s_port_t PUERTO = I2S_NUM_0;
uint32_t frecuenciaActual = 44100;
QueueHandle_t eventos = nullptr;   // avisos del driver (p. ej. «me quedé sin datos»)
}  // namespace

namespace dac {

bool begin() {
    i2s_config_t cfg = {};
    cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
    cfg.sample_rate = frecuenciaActual;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    // 8 × 512 muestras = ~93 ms de audio en cola: margen ante cualquier retraso
    cfg.dma_buf_count = 8;
    cfg.dma_buf_len = 512;
    cfg.tx_desc_auto_clear = true;   // si no llegan datos, sale silencio

    i2s_pin_config_t pines = {};
    pines.mck_io_num = I2S_PIN_NO_CHANGE;   // sin MCLK: el PCM5102A lo saca de BCK
    pines.bck_io_num = PIN_I2S_BCK;
    pines.ws_io_num = PIN_I2S_LRCK;
    pines.data_out_num = PIN_I2S_DOUT;
    pines.data_in_num = I2S_PIN_NO_CHANGE;

    esp_err_t err = i2s_driver_install(PUERTO, &cfg, 16, &eventos);
    if (err == ESP_OK) err = i2s_set_pin(PUERTO, &pines);
    if (err == ESP_OK) err = i2s_zero_dma_buffer(PUERTO);

    if (err != ESP_OK) {
        LOG("ERROR: I2S no arranca (%s)", esp_err_to_name(err));
        return false;
    }
    LOG("DAC listo (I2S 44,1 kHz, silencio)");
    return true;
}

void frecuencia(uint32_t hz) {
    if (hz == frecuenciaActual || hz == 0) return;
    frecuenciaActual = hz;
    i2s_set_sample_rates(PUERTO, hz);
}

size_t escribir(const void* datos, size_t bytes, uint32_t esperaMs) {
    size_t escritos = 0;
    i2s_write(PUERTO, datos, bytes, &escritos, pdMS_TO_TICKS(esperaMs));
    return escritos;
}

uint32_t huecos() {
    uint32_t n = 0;
    i2s_event_t ev;
    // El driver avisa con TX_Q_OVF cuando ha enviado todo lo que tenía
    while (eventos && xQueueReceive(eventos, &ev, 0) == pdTRUE) {
        if (ev.type == I2S_EVENT_TX_Q_OVF) n++;
    }
    return n;
}

}  // namespace dac
