// Puente entre el decodificador (ESP8266Audio) y nuestro DAC.
// Junta las muestras en bloques, aplica el volumen y nunca se bloquea:
// si el DAC está lleno devuelve false y el decodificador lo reintenta luego.
#pragma once
#include <AudioOutput.h>
#include "audio/dac.h"

class SalidaDac : public AudioOutput {
public:
    bool begin() override {
        n_ = 0;
        enviados_ = 0;
        frames_ = 0;
        return true;
    }

    // Silencio con fundido (para pausar sin «clic»)
    void silenciar(bool si) { silencio_ = si; }
    bool silenciado() const { return silencio_ && ganancia_ == 0; }

    // Muestras entregadas desde begin() → posición en la canción
    uint32_t frames() const { return frames_; }
    uint32_t frecuencia() const { return hertz ? hertz : 44100; }

    bool SetRate(int hz) override {
        hertz = hz;
        dac::frecuencia(hz);
        return true;
    }

    // ganancia 0.0–1.0 (lineal). El cambio se suaviza para que no haga «clic»
    void volumen(float g) {
        if (g < 0.0f) g = 0.0f;
        if (g > 1.0f) g = 1.0f;
        objetivo_ = (int32_t)(g * 32767.0f);
    }

    bool ConsumeSample(int16_t muestra[2]) override {
        if (n_ == FRAMES && !vaciar(0)) return false;

        // Acerca la ganancia al objetivo poco a poco (~90 ms de 0 a máximo)
        const int32_t obj = silencio_ ? 0 : objetivo_;
        if (ganancia_ < obj) ganancia_ = min(ganancia_ + PASO_GANANCIA, obj);
        else if (ganancia_ > obj) ganancia_ = max(ganancia_ - PASO_GANANCIA, obj);

        bloque_[n_ * 2]     = (int16_t)((muestra[0] * ganancia_) >> 15);
        bloque_[n_ * 2 + 1] = (int16_t)((muestra[1] * ganancia_) >> 15);
        n_++;
        frames_++;
        if (n_ == FRAMES) vaciar(0);
        return true;
    }

    // Espera (como mucho esperaMs) a que el DAC admita el bloque pendiente.
    // Mientras espera, la tarea duerme y deja la CPU libre.
    bool esperarHueco(uint32_t esperaMs) {
        return n_ < FRAMES || vaciar(esperaMs);
    }

    bool stop() override {
        n_ = 0;
        enviados_ = 0;
        return true;
    }

private:
    static constexpr int FRAMES = 256;          // ~5,8 ms por bloque a 44,1 kHz
    static constexpr int32_t PASO_GANANCIA = 8;

    bool vaciar(uint32_t esperaMs) {
        const size_t total = n_ * 2 * sizeof(int16_t);
        enviados_ += dac::escribir(reinterpret_cast<uint8_t*>(bloque_) + enviados_,
                                   total - enviados_, esperaMs);
        if (enviados_ < total) return false;
        n_ = 0;
        enviados_ = 0;
        return true;
    }

    int16_t bloque_[FRAMES * 2];
    int n_ = 0;
    size_t enviados_ = 0;
    int32_t ganancia_ = 0;
    volatile int32_t objetivo_ = 0;
    volatile bool silencio_ = false;
    volatile uint32_t frames_ = 0;
};
