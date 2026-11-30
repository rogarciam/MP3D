// Lista con selección animada, al estilo iPod. La usan todas las pantallas
// que son listas (menú principal, canciones, y más adelante álbumes...).
//
// - La barra de selección se desliza entre filas en vez de saltar.
// - La lista se desplaza sola cuando la selección llega al borde.
// - El texto bajo la barra se ve en negativo aunque esté a medio camino.
// - Si la etiqueta lleva un tabulador («Aleatorio\tNo»), lo de después se
//   alinea a la derecha (valores de opciones).
#pragma once
#include <TFT_eSPI.h>
#include <stddef.h>
#include <stdint.h>
#include "ui/vista.h"

namespace ui {

constexpr int ALTO_FILA = 26;
constexpr int FILAS_VISIBLES = 8;

class ListView : public Vista {
public:
    // Texto de la fila i (en UTF-8). ctx es lo que se pase en configurar()
    using Etiqueta = void (*)(int i, char* buf, size_t tam, void* ctx);

    void configurar(int total, Etiqueta etiqueta, void* ctx, bool flechas, const char* textoVacio);
    void mover(int pasos);                  // con tope en los extremos
    void seleccionar(int i);                // sin animación
    int seleccion() const { return sel_; }
    int total() const { return total_; }
    void marcar(int i) { marcada_ = i; }    // fila con el icono de «sonando»

    bool animando() const override;
    void avanzar(uint32_t dtMs) override;   // avanza la animación
    void dibujar(TFT_eSprite& s, int desplazX) const override;

private:
    void dibujarFilas(TFT_eSprite& s, int x, uint16_t texto, uint16_t fondo) const;

    int total_ = 0;
    int sel_ = 0;
    int marcada_ = -1;
    bool flechas_ = false;
    const char* vacio_ = "";
    Etiqueta etiqueta_ = nullptr;
    void* ctx_ = nullptr;

    float yBarra_ = 0;     // posición animada de la barra (px dentro de la lista)
    float scroll_ = 0;     // desplazamiento animado de la lista (px)
    int scrollObjetivo_ = 0;
};

}  // namespace ui
