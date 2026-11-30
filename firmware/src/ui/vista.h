// Lo que tiene que saber hacer cualquier pantalla para que la app la maneje:
// dibujarse (también desplazada, para los deslizamientos), animarse y,
// si quiere, redibujar solo un trozo.
#pragma once
#include <TFT_eSPI.h>
#include <stdint.h>

namespace ui {

// Geometría común: cabecera arriba y la zona de contenido debajo
constexpr int ALTO_CABECERA = 28;
constexpr int Y_LISTA = 30;          // donde empieza el contenido
constexpr int ALTO_LISTA = 240 - Y_LISTA;

class Vista {
public:
    virtual ~Vista() {}

    // Dibuja toda la zona de contenido, desplazada x píxeles en horizontal
    virtual void dibujar(TFT_eSprite& s, int x) const = 0;

    // true mientras haga falta redibujarla entera en cada fotograma
    virtual bool animando() const = 0;
    virtual void avanzar(uint32_t dtMs) = 0;

    // Redibuja solo lo que ha cambiado. Devuelve la franja a enviar (y, alto)
    virtual bool dibujarCambios(TFT_eSprite& s, int& y, int& alto) {
        (void)s; (void)y; (void)alto;
        return false;
    }
};

}  // namespace ui
