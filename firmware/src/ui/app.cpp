#include "ui/app.h"
#include <Arduino.h>
#include <string.h>
#include "audio/player.h"
#include "input/input.h"
#include "library/library.h"
#include "system/log.h"
#include "ui/display.h"
#include "ui/fonts/vcr_x1.h"
#include "ui/list_view.h"
#include "ui/theme.h"

namespace {

constexpr uint32_t FOTOGRAMA_MS = 16;      // tope de ~60 fps
constexpr uint32_t TRANSICION_MS = 220;    // deslizamiento entre pantallas
constexpr int PROFUNDIDAD_MAX = 4;

// --- Pantallas ---------------------------------------------------------------

enum class Pantalla : uint8_t { Menu, Canciones };

// Menú principal: solo lo que ya funciona entero
enum ItemMenu { ITEM_CANCIONES, NUM_ITEMS };
const char* const ITEMS[NUM_ITEMS] = {"Canciones"};

ui::ListView listaMenu;
ui::ListView listaCanciones;

void etiquetaMenu(int i, char* buf, size_t tam, void*) { strlcpy(buf, ITEMS[i], tam); }
void etiquetaCancion(int i, char* buf, size_t tam, void*) {
    strlcpy(buf, library::cancion(i).titulo, tam);
}

ui::ListView& lista(Pantalla p) { return p == Pantalla::Menu ? listaMenu : listaCanciones; }
const char* titulo(Pantalla p) { return p == Pantalla::Menu ? "MP3D" : "Canciones"; }

// --- Estado de la navegación -------------------------------------------------

Pantalla pila[PROFUNDIDAD_MAX] = {Pantalla::Menu};
int nivel = 0;
Pantalla actual() { return pila[nivel]; }

struct Transicion {
    bool activa;
    int dir;          // +1 entrar (viene de la derecha), -1 volver
    uint32_t t0;
    Pantalla desde;
};
Transicion trans = {false, 0, 0, Pantalla::Menu};

bool cabeceraSucia = true;   // hay que redibujar la cabecera
bool listaSucia = true;      // hay que redibujar la lista
uint32_t ultimoFotograma = 0;
uint32_t ultimoGiro = 0;

// Lo que suena (para la cabecera y el icono de la lista)
int sonandoIdx = -1;
bool sonando = false, pausado = false;
uint32_t terminadasVistas = 0;

// Estadística de dibujo (solo por serie)
uint32_t fotogramas = 0, tiempoDibujo = 0, ultimoInforme = 0;

void irA(Pantalla p) {
    if (nivel + 1 >= PROFUNDIDAD_MAX) return;
    trans = {true, +1, millis(), actual()};
    pila[++nivel] = p;
    cabeceraSucia = true;
}

void volver(bool alInicio) {
    if (nivel == 0) return;
    trans = {true, -1, millis(), actual()};
    nivel = alInicio ? 0 : nivel - 1;
    cabeceraSucia = true;
}

void reproducir(int i) {
    if (i < 0 || i >= library::total()) return;
    sonandoIdx = i;
    listaCanciones.marcar(i);
    player::reproducir(library::cancion(i).ruta);
    listaSucia = true;
}

// --- Manejadores ---------------------------------------------------------------

void enter() {
    switch (actual()) {
        case Pantalla::Menu:
            if (listaMenu.seleccion() == ITEM_CANCIONES) irA(Pantalla::Canciones);
            break;
        case Pantalla::Canciones: {
            if (library::total() == 0) break;
            int i = listaCanciones.seleccion();
            if (i == sonandoIdx && sonando) player::alternarPausa();   // la misma: pausa
            else reproducir(i);
            break;
        }
    }
}

// Rueda con aceleración: cuanto más rápido llegan los pasos, más avanzan
int acelerar(int pasos, uint32_t ms) {
    uint32_t dt = ms - ultimoGiro;
    ultimoGiro = ms;
    int factor = dt < 25 ? 4 : dt < 60 ? 2 : 1;
    return pasos * factor;
}

void atender(const input::Evento& e) {
    switch (e.tipo) {
        case input::Tipo::Giro:
            lista(actual()).mover(acelerar(e.pasos, e.ms));
            listaSucia = true;
            break;
        case input::Tipo::Corta:
            if (e.boton == input::Boton::Enter) enter();
            else if (e.boton == input::Boton::Back) volver(false);
            break;
        case input::Tipo::Larga:
            if (e.boton == input::Boton::Back) volver(true);
            break;
        default:
            break;
    }
}

// Cambios que vienen del reproductor
void revisarReproductor() {
    player::Estado st = player::estado();
    if (st.sonando != sonando || st.pausado != pausado) {
        sonando = st.sonando;
        pausado = st.pausado;
        cabeceraSucia = true;
    }
    if (st.terminadas != terminadasVistas) {   // acabó una canción: la siguiente
        terminadasVistas = st.terminadas;
        if (sonandoIdx >= 0 && sonandoIdx + 1 < library::total()) {
            reproducir(sonandoIdx + 1);
        } else {
            sonandoIdx = -1;
            listaCanciones.marcar(-1);
            listaSucia = true;
        }
    }
}

// --- Dibujo ---------------------------------------------------------------------

void dibujarCabecera(TFT_eSprite& s) {
    s.fillRect(0, 0, display::ANCHO, ui::ALTO_CABECERA, theme::FONDO);
    display::fuente(vcr_x1);
    s.setTextColor(theme::TEXTO, theme::FONDO);
    s.setTextDatum(MC_DATUM);
    s.drawString(titulo(actual()), display::ANCHO / 2, ui::ALTO_CABECERA / 2 + 1);

    // Estado de la música a la izquierda: ▶ sonando, ❚❚ en pausa
    const int x = 10, yc = ui::ALTO_CABECERA / 2;
    if (sonando && pausado) {
        s.fillRect(x, yc - 6, 4, 12, theme::ACENTO);
        s.fillRect(x + 7, yc - 6, 4, 12, theme::ACENTO);
    } else if (sonando) {
        s.fillTriangle(x, yc - 6, x, yc + 6, x + 10, yc, theme::ACENTO);
    }
    s.fillRect(0, ui::ALTO_CABECERA, display::ANCHO, ui::Y_LISTA - ui::ALTO_CABECERA, theme::ACENTO);
}

void dibujar(uint32_t ahora) {
    const uint32_t t0 = millis();
    TFT_eSprite& s = display::lienzo();
    const bool completo = cabeceraSucia;
    if (cabeceraSucia) {
        dibujarCabecera(s);
        cabeceraSucia = false;
    }

    if (trans.activa) {
        float t = (float)(ahora - trans.t0) / TRANSICION_MS;
        if (t >= 1.0f) {
            t = 1.0f;
            trans.activa = false;
        }
        float suave = 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);   // frena al final
        int d = (int)(suave * display::ANCHO);
        lista(trans.desde).dibujar(s, -trans.dir * d);
        lista(actual()).dibujar(s, trans.dir * (display::ANCHO - d));
    } else {
        lista(actual()).dibujar(s, 0);
    }

    if (completo) display::presentar();
    else display::presentar(ui::Y_LISTA, ui::ALTO_LISTA);

    fotogramas++;
    tiempoDibujo += millis() - t0;
}

bool ocupado() {
    return trans.activa || listaSucia || cabeceraSucia || lista(actual()).animando();
}

}  // namespace

namespace app {

void begin() {
    listaMenu.configurar(NUM_ITEMS, etiquetaMenu, nullptr, true, "");
    listaCanciones.configurar(library::total(), etiquetaCancion, nullptr, false,
                              "No hay canciones");
    terminadasVistas = player::estado().terminadas;
    dibujar(millis());
    ultimoFotograma = millis();
}

void loop() {
    // 1. Eventos: si hay animación en curso, solo hasta el próximo fotograma
    uint32_t ahora = millis();
    uint32_t espera = 30;
    if (ocupado()) {
        uint32_t pasado = ahora - ultimoFotograma;
        espera = pasado >= FOTOGRAMA_MS ? 0 : FOTOGRAMA_MS - pasado;
    }
    input::Evento e;
    if (input::leer(e, espera)) {
        do { atender(e); } while (input::leer(e, 0));
    }

    // 2. Reproductor
    revisarReproductor();

    // 3. Fotograma (solo si algo cambió y ha pasado el tiempo mínimo)
    ahora = millis();
    uint32_t dt = ahora - ultimoFotograma;
    if (ocupado() && dt >= FOTOGRAMA_MS) {
        // Tras un rato quieto, la animación empieza desde el principio, sin saltos
        lista(actual()).avanzar(dt > 2 * FOTOGRAMA_MS ? FOTOGRAMA_MS : dt);
        listaSucia = false;
        dibujar(ahora);
        ultimoFotograma = ahora;
    }

    // 4. Informe por serie cada 10 s: fluidez de la UI y salud del audio
    if (ahora - ultimoInforme >= 10000) {
        ultimoInforme = ahora;
        if (fotogramas) {
            LOG("UI: %lu fotogramas, %lu ms de media por fotograma", (unsigned long)fotogramas,
                (unsigned long)(tiempoDibujo / fotogramas));
            fotogramas = tiempoDibujo = 0;
        }
        player::Estado st = player::estado();
        if (st.sonando) {
            LOG("Audio: cortes=%lu  esperas SD=%lu  bufer minimo=%lu KB",
                (unsigned long)st.huecos, (unsigned long)st.esperasSd,
                (unsigned long)st.nivelMinKB);
        }
    }
    logsys::atenderSerie();
}

}  // namespace app
