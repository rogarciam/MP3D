// Pantalla para ajustar un valor con la rueda (por ahora, el brillo):
// número grande y una barra. El cambio se aplica en directo.
#pragma once
#include "ui/vista.h"

namespace ui {

class Deslizador : public Vista {
public:
    void configurar(int minimo, int maximo, int valor);
    bool mover(int pasos);   // true si el valor cambió
    int valor() const { return valor_; }

    void dibujar(TFT_eSprite& s, int x) const override;
    bool animando() const override { return false; }
    void avanzar(uint32_t) override {}
    bool dibujarCambios(TFT_eSprite& s, int& y, int& alto) override;

private:
    int min_ = 0, max_ = 1, valor_ = 0;
    bool sucio_ = true;
};

}  // namespace ui
