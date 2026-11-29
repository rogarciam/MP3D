#include "audio/dac.h"
#include <driver/i2s.h>
#include "pins.h"
#include "system/log.h"

namespace dac {

bool begin() {
    i2s_config_t cfg = {};
    cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
    cfg.sample_rate = 44100;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.dma_buf_count = 8;
    cfg.dma_buf_len = 256;
    cfg.tx_desc_auto_clear = true;   // si no llegan datos, sale silencio

    i2s_pin_config_t pines = {};
    pines.mck_io_num = I2S_PIN_NO_CHANGE;   // sin MCLK: el PCM5102A lo saca de BCK
    pines.bck_io_num = PIN_I2S_BCK;
    pines.ws_io_num = PIN_I2S_LRCK;
    pines.data_out_num = PIN_I2S_DOUT;
    pines.data_in_num = I2S_PIN_NO_CHANGE;

    esp_err_t err = i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr);
    if (err == ESP_OK) err = i2s_set_pin(I2S_NUM_0, &pines);
    if (err == ESP_OK) err = i2s_zero_dma_buffer(I2S_NUM_0);

    if (err != ESP_OK) {
        LOG("ERROR: I2S no arranca (%s)", esp_err_to_name(err));
        return false;
    }
    LOG("DAC listo (I2S 44,1 kHz, silencio)");
    return true;
}

}  // namespace dac
