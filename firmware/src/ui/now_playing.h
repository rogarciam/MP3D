// Pantalla «Reproduciendo».
//
//   12 de 190 · Aleatorio           (posición en la cola y modo)
//   TÍTULO GRANDE                   (se desliza si no cabe, como en el iPod)
//   Artista
//   Álbum
//   [██████------]                  (progreso, o volumen al girar la rueda)
//   1:23                    -2:10
//
// Solo redibuja lo que cambia: el título cuando se desliza y la franja del
// progreso una vez por segundo.
#pragma once
#include <stdint.h>
#include "ui/vista.h"

namespace ui {

class NowPlaying : public Vista {
public:
    // Canción nueva (índice de la biblioteca, posición 1..total en la cola)
    void cancion(int indice, int posicion, int total, const char* modo);
    void progreso(uint32_t posicionMs, uint32_t duracionMs);
    void volumen(int nivel, int maximo);   // muestra la barra de volumen un rato

    void dibujar(TFT_eSprite& s, int x) const override;
    bool animando() const override { return false; }
    void avanzar(uint32_t dtMs) override;
    bool dibujarCambios(TFT_eSprite& s, int& y, int& alto) override;

private:
    void dibujarCabeceraInfo(TFT_eSprite& s, int x) const;
    void dibujarTitulo(TFT_eSprite& s, int x) const;
    void dibujarProgreso(TFT_eSprite& s, int x) const;

    char linea_[48] = "";
    char titulo_[64] = "";
    char artista_[48] = "";
    char album_[48] = "";
    int anchoTitulo_ = 0;

    // Deslizamiento del título
    float despl_ = 0;
    uint8_t fase_ = 0;          // 0 espera al inicio, 1 moviéndose, 2 espera al final
    uint32_t tiempoFase_ = 0;

    uint32_t posMs_ = 0, durMs_ = 0;
    uint32_t segundoMostrado_ = UINT32_MAX;
    int volumen_ = 0, volumenMax_ = 1;
    uint32_t volumenVisibleMs_ = 0;   // tiempo que le queda a la barra de volumen

    bool infoSucia_ = true, tituloSucio_ = true, progresoSucio_ = true;
};

}  // namespace ui
