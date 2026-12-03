#include "playback/cola.h"
#include <esp_random.h>
#include <stdint.h>

namespace {
constexpr int MAX = 4000;          // igual que la biblioteca

uint16_t base[MAX];                // la lista tal cual se eligió (álbum, artista, todas)
uint16_t orden[MAX];               // índices de la biblioteca en orden de reproducción
int numero = 0;
int pos = -1;
bool aleatorio_ = false;
cola::Repetir repetir_ = cola::Repetir::No;

// Baraja orden[desde..numero) (Fisher-Yates)
void barajar(int desde) {
    for (int i = numero - 1; i > desde; i--) {
        int j = desde + (int)(esp_random() % (uint32_t)(i - desde + 1));
        uint16_t t = orden[i];
        orden[i] = orden[j];
        orden[j] = t;
    }
}

// Reconstruye el orden con base[p] como canción actual
void reordenar(int p) {
    for (int i = 0; i < numero; i++) orden[i] = base[i];
    if (aleatorio_) {
        // La canción actual va primero y el resto se baraja detrás
        orden[p] = orden[0];
        orden[0] = base[p];
        barajar(1);
        pos = 0;
    } else {
        pos = p;
    }
}
}  // namespace

namespace cola {

void empezar(const uint16_t* lista, int n, int p) {
    numero = n > MAX ? MAX : n;
    if (numero <= 0 || p < 0 || p >= numero) {
        limpiar();
        return;
    }
    for (int i = 0; i < numero; i++) base[i] = lista ? lista[i] : (uint16_t)i;
    reordenar(p);
}

void limpiar() {
    numero = 0;
    pos = -1;
}

int actual() { return (pos >= 0 && pos < numero) ? orden[pos] : -1; }
int posicion() { return pos; }
int total() { return numero; }

int siguiente() {
    if (pos < 0) return -1;
    if (pos + 1 < numero) {
        pos++;
    } else if (repetir_ == Repetir::Todas) {
        if (aleatorio_) barajar(0);   // otra vuelta, en otro orden
        pos = 0;
    } else {
        limpiar();                    // se acabó la lista
    }
    return actual();
}

int alTerminar() {
    if (repetir_ == Repetir::Una) return actual();
    return siguiente();
}

int anterior() {
    if (pos < 0) return -1;
    if (pos > 0) pos--;
    else if (repetir_ == Repetir::Todas) pos = numero - 1;
    return actual();
}

void aleatorio(bool si) {
    if (si == aleatorio_) return;
    aleatorio_ = si;
    const int a = actual();
    if (a < 0) return;
    for (int i = 0; i < numero; i++) {   // dónde está la actual en la lista original
        if (base[i] == a) {
            reordenar(i);
            return;
        }
    }
}

bool aleatorio() { return aleatorio_; }
void repetir(Repetir r) { repetir_ = r; }
Repetir repetir() { return repetir_; }

}  // namespace cola
