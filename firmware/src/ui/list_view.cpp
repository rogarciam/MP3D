#include "ui/list_view.h"
#include <math.h>
#include <string.h>
#include "library/texto.h"
#include "ui/display.h"
#include "ui/fonts/vcr_x1.h"
#include "ui/theme.h"

namespace {
constexpr int MARGEN = 10;
constexpr int ANCHO_BARRA_SCROLL = 3;
constexpr int ANCHO_CARACTER = 12;        // VCR x1 es monoespaciada
constexpr float TAU_MS = 40.0f;           // rapidez de la animación (menor = más rápida)

// Acerca «actual» a «objetivo» de forma exponencial (suave y sin rebotes)
float acercar(float actual, float objetivo, uint32_t dtMs) {
    float k = 1.0f - expf(-(float)dtMs / TAU_MS);
    float v = actual + (objetivo - actual) * k;
    return fabsf(objetivo - v) < 0.5f ? objetivo : v;
}
}  // namespace

namespace ui {

void ListView::configurar(int total, Etiqueta etiqueta, void* ctx, bool flechas,
                          const char* textoVacio) {
    total_ = total;
    etiqueta_ = etiqueta;
    ctx_ = ctx;
    flechas_ = flechas;
    vacio_ = textoVacio;
    if (sel_ >= total_) sel_ = total_ ? total_ - 1 : 0;
    seleccionar(sel_);
}

void ListView::seleccionar(int i) {
    if (total_ == 0) i = 0;
    else if (i < 0) i = 0;
    else if (i >= total_) i = total_ - 1;
    sel_ = i;
    mover(0);
    yBarra_ = sel_ * ALTO_FILA;
    scroll_ = scrollObjetivo_;
}

void ListView::mover(int pasos) {
    if (total_ == 0) return;
    sel_ += pasos;
    if (sel_ < 0) sel_ = 0;
    if (sel_ >= total_) sel_ = total_ - 1;

    // Desplazar la lista lo justo para que la selección se vea entera
    const int ySel = sel_ * ALTO_FILA;
    const int alto = FILAS_VISIBLES * ALTO_FILA;
    if (ySel < scrollObjetivo_) scrollObjetivo_ = ySel;
    if (ySel + ALTO_FILA > scrollObjetivo_ + alto) scrollObjetivo_ = ySel + ALTO_FILA - alto;
}

bool ListView::animando() const {
    return yBarra_ != sel_ * ALTO_FILA || scroll_ != scrollObjetivo_;
}

void ListView::avanzar(uint32_t dtMs) {
    yBarra_ = acercar(yBarra_, (float)(sel_ * ALTO_FILA), dtMs);
    scroll_ = acercar(scroll_, (float)scrollObjetivo_, dtMs);
}

void ListView::dibujarFilas(TFT_eSprite& s, int x, uint16_t colorTexto, uint16_t colorFondo) const {
    const int conBarra = total_ > FILAS_VISIBLES;
    const int anchoTexto = display::ANCHO - 2 * MARGEN - (flechas_ ? 16 : 0) -
                           (conBarra ? ANCHO_BARRA_SCROLL + 4 : 0);
    const int maxCaracteres = anchoTexto / ANCHO_CARACTER;

    s.setTextColor(colorTexto, colorFondo);
    s.setTextDatum(ML_DATUM);

    const int primera = (int)(scroll_ / ALTO_FILA);
    for (int i = primera; i < total_ && i <= primera + FILAS_VISIBLES; i++) {
        const int yCentro = Y_LISTA + (int)lroundf(i * ALTO_FILA - scroll_) + ALTO_FILA / 2;

        char etiqueta[128], visible[128];
        etiqueta_(i, etiqueta, sizeof(etiqueta), ctx_);
        const int xDerecha = x + display::ANCHO - MARGEN - (conBarra ? ANCHO_BARRA_SCROLL + 4 : 0);

        // «Nombre\tValor»: el valor va a la derecha
        char* valor = strchr(etiqueta, '\t');
        if (valor) {
            *valor++ = '\0';
            s.setTextDatum(MR_DATUM);
            s.drawString(valor, xDerecha, yCentro + 1);
            s.setTextDatum(ML_DATUM);
        }
        texto::recortar(etiqueta, visible, sizeof(visible), maxCaracteres);
        s.drawString(visible, x + MARGEN, yCentro + 1);

        if (valor) {
            // ya pintado
        } else if (flechas_) {
            s.drawString(">", xDerecha - ANCHO_CARACTER, yCentro + 1);
        } else if (i == marcada_) {
            // Icono de «sonando»: triángulo de play
            s.fillTriangle(xDerecha - 9, yCentro - 6, xDerecha - 9, yCentro + 6, xDerecha, yCentro,
                           colorTexto);
        }
    }
}

void ListView::dibujar(TFT_eSprite& s, int x) const {
    display::fuente(vcr_x1);

    // Todo lo de la lista queda recortado a su zona de la pantalla
    s.setViewport(0, Y_LISTA, display::ANCHO, ALTO_LISTA, false);
    s.fillRect(x, Y_LISTA, display::ANCHO, ALTO_LISTA, theme::FONDO);

    if (total_ == 0) {
        s.setTextColor(theme::SECUNDARIO, theme::FONDO);
        s.setTextDatum(MC_DATUM);
        s.drawString(vacio_, x + display::ANCHO / 2, Y_LISTA + ALTO_LISTA / 2);
        s.resetViewport();
        return;
    }

    // 1. Filas normales
    dibujarFilas(s, x, theme::TEXTO, theme::FONDO);

    // 2. Barra de selección, y encima las filas otra vez en negativo,
    //    recortadas a la barra (así el texto cambia de color justo en su borde)
    const int conBarra = total_ > FILAS_VISIBLES;
    const int anchoSel = display::ANCHO - (conBarra ? ANCHO_BARRA_SCROLL + 2 : 0);
    const int yBarra = Y_LISTA + (int)lroundf(yBarra_ - scroll_);
    s.fillRect(x, yBarra, anchoSel, ALTO_FILA, theme::ACENTO);

    int vy = yBarra < Y_LISTA ? Y_LISTA : yBarra;
    int vh = yBarra + ALTO_FILA - vy;
    if (vy + vh > 240) vh = 240 - vy;
    // Recorte = barra ∩ pantalla (durante el deslizamiento x puede salirse)
    const int vx = x < 0 ? 0 : x;
    const int vw = (x + anchoSel > display::ANCHO ? display::ANCHO : x + anchoSel) - vx;
    if (vh > 0 && vw > 0) {
        s.setViewport(vx, vy, vw, vh, false);
        dibujarFilas(s, x, theme::FONDO, theme::ACENTO);
    }
    s.setViewport(0, Y_LISTA, display::ANCHO, ALTO_LISTA, false);

    // 3. Barra de desplazamiento
    if (conBarra) {
        const int xb = x + display::ANCHO - ANCHO_BARRA_SCROLL;
        const int altoContenido = total_ * ALTO_FILA;
        const int altoVista = FILAS_VISIBLES * ALTO_FILA;
        int altoPulgar = ALTO_LISTA * altoVista / altoContenido;
        if (altoPulgar < 12) altoPulgar = 12;
        const int recorrido = ALTO_LISTA - altoPulgar;
        const int yPulgar = Y_LISTA + (int)(recorrido * scroll_ / (altoContenido - altoVista));
        s.fillRect(xb, Y_LISTA, ANCHO_BARRA_SCROLL, ALTO_LISTA, theme::PISTA);
        s.fillRect(xb, yPulgar, ANCHO_BARRA_SCROLL, altoPulgar, theme::SECUNDARIO);
    }
    s.resetViewport();
}

}  // namespace ui
