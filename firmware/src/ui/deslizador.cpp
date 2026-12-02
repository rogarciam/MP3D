#include "ui/deslizador.h"
#include <stdio.h>
#include "ui/display.h"
#include "ui/fonts/vcr_x1.h"
#include "ui/fonts/vcr_x2.h"
#include "ui/theme.h"

namespace {
constexpr int CENTRO = 160;
constexpr int Y_VALOR = 104;
constexpr int Y_BARRA = 140, ALTO_BARRA = 10, ANCHO_BARRA = 240;
constexpr int Y_AYUDA = 186;
constexpr int Y_FRANJA = 80, ALTO_FRANJA = 80;   // número + barra (lo que cambia)
}  // namespace

namespace ui {

void Deslizador::configurar(int minimo, int maximo, int valor) {
    min_ = minimo;
    max_ = maximo > minimo ? maximo : minimo + 1;
    valor_ = valor < min_ ? min_ : (valor > max_ ? max_ : valor);
    sucio_ = true;
}

bool Deslizador::mover(int pasos) {
    int nuevo = valor_ + pasos;
    if (nuevo < min_) nuevo = min_;
    if (nuevo > max_) nuevo = max_;
    if (nuevo == valor_) return false;
    valor_ = nuevo;
    sucio_ = true;
    return true;
}

void Deslizador::dibujar(TFT_eSprite& s, int x) const {
    s.setViewport(0, Y_LISTA, 320, ALTO_LISTA, false);
    s.fillRect(x, Y_LISTA, 320, ALTO_LISTA, theme::FONDO);
    s.setTextDatum(MC_DATUM);

    display::fuente(vcr_x2);
    s.setTextColor(theme::TEXTO, theme::FONDO);
    char t[8];
    snprintf(t, sizeof(t), "%d", valor_);
    s.drawString(t, x + CENTRO, Y_VALOR);

    const int bx = x + CENTRO - ANCHO_BARRA / 2;
    s.fillRect(bx, Y_BARRA, ANCHO_BARRA, ALTO_BARRA, theme::PISTA);
    s.fillRect(bx, Y_BARRA, ANCHO_BARRA * (valor_ - min_) / (max_ - min_), ALTO_BARRA,
               theme::ACENTO);

    display::fuente(vcr_x1);
    s.setTextColor(theme::SECUNDARIO, theme::FONDO);
    s.drawString("Gira la rueda para ajustar", x + CENTRO, Y_AYUDA);
    s.resetViewport();
}

bool Deslizador::dibujarCambios(TFT_eSprite& s, int& y, int& alto) {
    if (!sucio_) return false;
    sucio_ = false;
    dibujar(s, 0);   // es poca cosa: se recompone entero y se envía solo la franja
    y = Y_FRANJA;
    alto = ALTO_FRANJA;
    return true;
}

}  // namespace ui
