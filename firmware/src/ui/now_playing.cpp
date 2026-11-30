#include "ui/now_playing.h"
#include <stdio.h>
#include <string.h>
#include "library/library.h"
#include "library/texto.h"
#include "ui/display.h"
#include "ui/fonts/vcr_x1.h"
#include "ui/fonts/vcr_x2.h"
#include "ui/theme.h"

namespace {
constexpr int CENTRO = 160;
constexpr int MARGEN = 12;

// Franjas verticales de la pantalla (absolutas)
constexpr int Y_LINEA = 48;
constexpr int Y_TITULO = 84, ALTO_TITULO = 38;      // franja 65..103
constexpr int Y_ARTISTA = 122;
constexpr int Y_ALBUM = 144;
constexpr int Y_BARRA = 182, ALTO_BARRA = 6;
constexpr int Y_TIEMPOS = 204;
constexpr int Y_FRANJA_PROGRESO = 170, ALTO_FRANJA_PROGRESO = 50;

constexpr int ANCHO_CAR_X2 = 24;                    // VCR x2 es monoespaciada
constexpr int ANCHO_TITULO = 320 - 2 * MARGEN;
constexpr float VELOCIDAD_TITULO = 0.045f;           // px por ms (~45 px/s)
constexpr uint32_t PAUSA_TITULO_MS = 1800;
constexpr uint32_t VOLUMEN_VISIBLE_MS = 1500;

void formatoTiempo(char* buf, size_t tam, uint32_t ms, bool negativo) {
    uint32_t s = ms / 1000;
    snprintf(buf, tam, "%s%lu:%02lu", negativo ? "-" : "", (unsigned long)(s / 60),
             (unsigned long)(s % 60));
}

int caracteres(const char* s) {
    int n = 0;
    for (const char* p = s; *p; texto::siguiente(p)) n++;
    return n;
}
}  // namespace

namespace ui {

void NowPlaying::cancion(int indice, int posicion, int total, const char* modo) {
    const library::Cancion& c = library::cancion(indice);
    snprintf(linea_, sizeof(linea_), modo && modo[0] ? "%d de %d \xC2\xB7 %s" : "%d de %d",
             posicion, total, modo);
    strlcpy(titulo_, c.titulo, sizeof(titulo_));
    texto::recortar(c.artista[0] ? c.artista : "Artista desconocido", artista_, sizeof(artista_), 24);
    texto::recortar(c.album, album_, sizeof(album_), 24);
    anchoTitulo_ = caracteres(titulo_) * ANCHO_CAR_X2;
    despl_ = 0;
    fase_ = 0;
    tiempoFase_ = 0;
    posMs_ = 0;
    segundoMostrado_ = UINT32_MAX;
    infoSucia_ = tituloSucio_ = progresoSucio_ = true;
}

void NowPlaying::progreso(uint32_t posicionMs, uint32_t duracionMs) {
    posMs_ = posicionMs;
    durMs_ = duracionMs;
    if (posicionMs / 1000 != segundoMostrado_) {
        segundoMostrado_ = posicionMs / 1000;
        if (!volumenVisibleMs_) progresoSucio_ = true;
    }
}

void NowPlaying::volumen(int nivel, int maximo) {
    volumen_ = nivel;
    volumenMax_ = maximo > 0 ? maximo : 1;
    volumenVisibleMs_ = VOLUMEN_VISIBLE_MS;
    progresoSucio_ = true;
}

void NowPlaying::avanzar(uint32_t dt) {
    // La barra de volumen desaparece sola
    if (volumenVisibleMs_) {
        volumenVisibleMs_ = dt >= volumenVisibleMs_ ? 0 : volumenVisibleMs_ - dt;
        if (!volumenVisibleMs_) progresoSucio_ = true;
    }

    // Título deslizante: espera, avanza hasta el final, espera, vuelve
    if (anchoTitulo_ <= ANCHO_TITULO) return;
    tiempoFase_ += dt;
    const float recorrido = (float)(anchoTitulo_ - ANCHO_TITULO);
    switch (fase_) {
        case 0:
            if (tiempoFase_ >= PAUSA_TITULO_MS) { fase_ = 1; tiempoFase_ = 0; }
            break;
        case 1: {
            float antes = despl_;
            despl_ += VELOCIDAD_TITULO * dt;
            if (despl_ >= recorrido) { despl_ = recorrido; fase_ = 2; tiempoFase_ = 0; }
            if ((int)despl_ != (int)antes) tituloSucio_ = true;
            break;
        }
        case 2:
            if (tiempoFase_ >= PAUSA_TITULO_MS) {
                fase_ = 0;
                tiempoFase_ = 0;
                despl_ = 0;
                tituloSucio_ = true;
            }
            break;
    }
}

void NowPlaying::dibujarCabeceraInfo(TFT_eSprite& s, int x) const {
    display::fuente(vcr_x1);
    s.setTextDatum(MC_DATUM);
    s.setTextColor(theme::SECUNDARIO, theme::FONDO);
    s.drawString(linea_, x + CENTRO, Y_LINEA);
    s.setTextColor(theme::TEXTO, theme::FONDO);
    s.drawString(artista_, x + CENTRO, Y_ARTISTA);
    s.setTextColor(theme::SECUNDARIO, theme::FONDO);
    s.drawString(album_, x + CENTRO, Y_ALBUM);
}

void NowPlaying::dibujarTitulo(TFT_eSprite& s, int x) const {
    const int y0 = Y_TITULO - ALTO_TITULO / 2;
    s.fillRect(x, y0, 320, ALTO_TITULO, theme::FONDO);
    display::fuente(vcr_x2);
    s.setTextColor(theme::TEXTO, theme::FONDO);
    if (anchoTitulo_ <= ANCHO_TITULO) {
        s.setTextDatum(MC_DATUM);
        s.drawString(titulo_, x + CENTRO, Y_TITULO);
        return;
    }
    // No cabe: se dibuja recortado a los márgenes y desplazado
    int vx = x + MARGEN, vw = ANCHO_TITULO;
    if (vx < 0) { vw += vx; vx = 0; }
    if (vx + vw > 320) vw = 320 - vx;
    if (vw <= 0) return;
    s.setViewport(vx, y0, vw, ALTO_TITULO, false);
    s.setTextDatum(ML_DATUM);
    s.drawString(titulo_, x + MARGEN - (int)despl_, Y_TITULO);
    s.resetViewport();
}

void NowPlaying::dibujarProgreso(TFT_eSprite& s, int x) const {
    s.fillRect(x, Y_FRANJA_PROGRESO, 320, ALTO_FRANJA_PROGRESO, theme::FONDO);
    const int bx = x + 30, ancho = 260;
    display::fuente(vcr_x1);

    if (volumenVisibleMs_) {
        // Barra de volumen con un altavoz a la izquierda
        const int ax = bx - 22, ay = Y_BARRA + ALTO_BARRA / 2;
        s.fillRect(ax, ay - 3, 4, 7, theme::TEXTO);
        s.fillTriangle(ax + 3, ay, ax + 10, ay - 7, ax + 10, ay + 7, theme::TEXTO);
        s.fillRect(bx, Y_BARRA, ancho, ALTO_BARRA, theme::PISTA);
        s.fillRect(bx, Y_BARRA, ancho * volumen_ / volumenMax_, ALTO_BARRA, theme::ACENTO);
        s.setTextDatum(MC_DATUM);
        s.setTextColor(theme::SECUNDARIO, theme::FONDO);
        char t[16];
        snprintf(t, sizeof(t), "Volumen %d", volumen_);
        s.drawString(t, x + CENTRO, Y_TIEMPOS);
        return;
    }

    s.fillRect(bx, Y_BARRA, ancho, ALTO_BARRA, theme::PISTA);
    if (durMs_ > 0) {
        uint32_t p = posMs_ > durMs_ ? durMs_ : posMs_;
        s.fillRect(bx, Y_BARRA, (int)((uint64_t)ancho * p / durMs_), ALTO_BARRA, theme::ACENTO);
    }
    char t[16];
    s.setTextColor(theme::SECUNDARIO, theme::FONDO);
    s.setTextDatum(ML_DATUM);
    formatoTiempo(t, sizeof(t), posMs_, false);
    s.drawString(t, bx, Y_TIEMPOS);
    if (durMs_ > 0) {
        s.setTextDatum(MR_DATUM);
        formatoTiempo(t, sizeof(t), durMs_ > posMs_ ? durMs_ - posMs_ : 0, true);
        s.drawString(t, bx + ancho, Y_TIEMPOS);
    }
}

void NowPlaying::dibujar(TFT_eSprite& s, int x) const {
    s.setViewport(0, Y_LISTA, 320, ALTO_LISTA, false);
    s.fillRect(x, Y_LISTA, 320, ALTO_LISTA, theme::FONDO);
    dibujarCabeceraInfo(s, x);
    s.resetViewport();
    s.setViewport(0, Y_LISTA, 320, ALTO_LISTA, false);
    dibujarTitulo(s, x);
    s.setViewport(0, Y_LISTA, 320, ALTO_LISTA, false);
    dibujarProgreso(s, x);
    s.resetViewport();
}

bool NowPlaying::dibujarCambios(TFT_eSprite& s, int& y, int& alto) {
    int y0 = 240, y1 = 0;
    if (infoSucia_) {
        dibujar(s, 0);
        y0 = Y_LISTA;
        y1 = 240;
    } else {
        if (tituloSucio_) {
            dibujarTitulo(s, 0);
            y0 = Y_TITULO - ALTO_TITULO / 2;
            y1 = y0 + ALTO_TITULO;
        }
        if (progresoSucio_) {
            dibujarProgreso(s, 0);
            if (Y_FRANJA_PROGRESO < y0) y0 = Y_FRANJA_PROGRESO;
            if (Y_FRANJA_PROGRESO + ALTO_FRANJA_PROGRESO > y1) y1 = Y_FRANJA_PROGRESO + ALTO_FRANJA_PROGRESO;
        }
    }
    infoSucia_ = tituloSucio_ = progresoSucio_ = false;
    if (y1 <= y0) return false;
    y = y0;
    alto = y1 - y0;
    return true;
}

}  // namespace ui
