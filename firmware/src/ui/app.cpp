#include "ui/app.h"
#include <Arduino.h>
#include <string.h>
#include "audio/player.h"
#include "input/input.h"
#include "library/library.h"
#include "playback/cola.h"
#include "power/bateria.h"
#include "system/ajustes.h"
#include "system/log.h"
#include "library/texto.h"
#include "ui/backlight.h"
#include "ui/deslizador.h"
#include "ui/display.h"
#include "ui/fonts/vcr_x1.h"
#include "ui/list_view.h"
#include "ui/now_playing.h"
#include "ui/theme.h"

namespace {

constexpr uint32_t FOTOGRAMA_MS = 16;      // tope de ~60 fps
constexpr uint32_t TRANSICION_MS = 220;    // deslizamiento entre pantallas
constexpr uint32_t ANTERIOR_REINICIA_MS = 3000;   // «anterior» tras 3 s = al principio
constexpr int PROFUNDIDAD_MAX = 6;   // Menú > Artistas > Álbumes > Canciones > Reproduciendo

// --- Pantallas -------------------------------------------------------------------

enum class Pantalla : uint8_t {
    Menu, Artistas, AlbumesArtista, Albumes, Canciones, CancionesGrupo, Reproduciendo, Ajustes, Brillo
};

// Menú principal: solo lo que funciona entero. «Reproduciendo» aparece
// únicamente cuando hay algo en la cola.
enum ItemMenu : uint8_t {
    ITEM_ARTISTAS, ITEM_ALBUMES, ITEM_CANCIONES, ITEM_ALEATORIO, ITEM_REPETIR, ITEM_AJUSTES,
    ITEM_REPRODUCIENDO
};
ItemMenu itemsMenu[7];
int numItems = 0;

// Ajustes (la batería no aparece: falta soldar su divisor de tensión)
enum ItemAjustes : uint8_t { AJ_BRILLO, AJ_TEMA, NUM_AJUSTES };

ui::ListView listaMenu;
ui::ListView listaArtistas;
ui::ListView listaAlbumesArtista;   // álbumes del artista elegido
ui::ListView listaAlbumes;
ui::ListView listaCanciones;        // todas
ui::ListView listaGrupo;            // las de un álbum o un artista
ui::ListView listaAjustes;
ui::NowPlaying reproduciendo;
ui::Deslizador deslizadorBrillo;

const char* textoRepetir() {
    switch (cola::repetir()) {
        case cola::Repetir::Una:   return "Una";
        case cola::Repetir::Todas: return "Todas";
        default:                   return "No";
    }
}

void etiquetaMenu(int i, char* buf, size_t tam, void*) {
    switch (itemsMenu[i]) {
        case ITEM_ARTISTAS:      strlcpy(buf, "Artistas", tam); break;
        case ITEM_ALBUMES:       strlcpy(buf, "\xC3\x81lbumes", tam); break;
        case ITEM_CANCIONES:     strlcpy(buf, "Canciones", tam); break;
        case ITEM_ALEATORIO:     snprintf(buf, tam, "Aleatorio\t%s", cola::aleatorio() ? "S\xC3\xAD" : "No"); break;
        case ITEM_REPETIR:       snprintf(buf, tam, "Repetir\t%s", textoRepetir()); break;
        case ITEM_AJUSTES:       strlcpy(buf, "Ajustes", tam); break;
        case ITEM_REPRODUCIENDO: strlcpy(buf, "Reproduciendo", tam); break;
    }
}

void etiquetaAjuste(int i, char* buf, size_t tam, void*) {
    switch (i) {
        case AJ_BRILLO: snprintf(buf, tam, "Brillo\t%u", ajustes::valores().brillo); break;
        case AJ_TEMA:   snprintf(buf, tam, "Tema\t%s", theme::TEMAS[ajustes::valores().tema].nombre); break;
    }
}

void etiquetaCancion(int i, char* buf, size_t tam, void*) {
    strlcpy(buf, library::cancion(i).titulo, tam);
}

// --- Artistas, álbumes y la lista de canciones de uno de ellos ---

// Canciones que muestra listaGrupo (apunta a las listas de la biblioteca)
const uint16_t* grupo = nullptr;
int numGrupo = 0;
char tituloGrupo[64] = "";      // cabecera: nombre del álbum o del artista

// Álbumes del artista elegido
int artistaVisto = -1;
const library::Grupo* albumesArtista = nullptr;
int numAlbumesArtista = 0;
bool conTodas = false;          // primera fila «Todas»: solo si tiene varios álbumes
char tituloArtista[64] = "";

void etiquetaArtista(int i, char* buf, size_t tam, void*) {
    strlcpy(buf, library::nombreArtista(i), tam);
}

void etiquetaAlbum(int i, char* buf, size_t tam, void*) {
    strlcpy(buf, library::nombreAlbum(i), tam);
}

void etiquetaAlbumArtista(int i, char* buf, size_t tam, void*) {
    if (conTodas) {
        if (i == 0) {
            strlcpy(buf, "Todas las canciones", tam);
            return;
        }
        i--;
    }
    int n;
    const uint16_t* lista = library::cancionesArtista(artistaVisto, n);
    strlcpy(buf, library::nombreAlbumDe(lista[albumesArtista[i].inicio]), tam);
}

void etiquetaGrupo(int i, char* buf, size_t tam, void*) {
    strlcpy(buf, library::cancion(grupo[i]).titulo, tam);
}

// Marca en listaGrupo la canción que suena, si está en ella
void marcarGrupo() {
    const int a = cola::actual();
    int fila = -1;
    for (int i = 0; a >= 0 && i < numGrupo; i++) {
        if (grupo[i] == a) {
            fila = i;
            break;
        }
    }
    listaGrupo.marcar(fila);
}

// Recorta un nombre para que quepa en la cabecera, entre los iconos
void tituloCabecera(const char* nombre, char* destino, size_t tam) {
    texto::recortar(nombre, destino, tam, 18);
}

void reconstruirMenu() {
    numItems = 0;
    itemsMenu[numItems++] = ITEM_ARTISTAS;
    itemsMenu[numItems++] = ITEM_ALBUMES;
    itemsMenu[numItems++] = ITEM_CANCIONES;
    itemsMenu[numItems++] = ITEM_ALEATORIO;
    itemsMenu[numItems++] = ITEM_REPETIR;
    itemsMenu[numItems++] = ITEM_AJUSTES;
    if (cola::actual() >= 0) itemsMenu[numItems++] = ITEM_REPRODUCIENDO;
    listaMenu.configurar(numItems, etiquetaMenu, nullptr, true, "");
}

ui::Vista& vista(Pantalla p) {
    switch (p) {
        case Pantalla::Menu:           return listaMenu;
        case Pantalla::Artistas:       return listaArtistas;
        case Pantalla::AlbumesArtista: return listaAlbumesArtista;
        case Pantalla::Albumes:        return listaAlbumes;
        case Pantalla::Canciones:      return listaCanciones;
        case Pantalla::CancionesGrupo: return listaGrupo;
        case Pantalla::Ajustes:   return listaAjustes;
        case Pantalla::Brillo:    return deslizadorBrillo;
        default:                  return reproduciendo;
    }
}

const char* titulo(Pantalla p) {
    switch (p) {
        case Pantalla::Menu:           return "MP3D";
        case Pantalla::Artistas:       return "Artistas";
        case Pantalla::AlbumesArtista: return tituloArtista;
        case Pantalla::Albumes:        return "\xC3\x81lbumes";
        case Pantalla::Canciones:      return "Canciones";
        case Pantalla::CancionesGrupo: return tituloGrupo;
        case Pantalla::Ajustes:   return "Ajustes";
        case Pantalla::Brillo:    return "Brillo";
        default:                  return "Reproduciendo";
    }
}

bool esLista(Pantalla p) {
    return p != Pantalla::Reproduciendo && p != Pantalla::Brillo;
}

// Guarda el modo de la cola en los ajustes (se recuerda al apagar)
void guardarModo() {
    ajustes::Valores& v = ajustes::valores();
    v.aleatorio = cola::aleatorio() ? 1 : 0;
    v.repetir = (uint8_t)cola::repetir();
    ajustes::guardarLuego();
}

// --- Estado de la navegación -------------------------------------------------------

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
bool contenidoSucio = true;  // hay que redibujar toda la zona de contenido
uint32_t ultimoFotograma = 0;
uint32_t ultimoGiro = 0;

// Lo que suena (para la cabecera)
bool sonando = false, pausado = false;
uint32_t terminadasVistas = 0;

// Estadística de dibujo (solo por serie)
uint32_t fotogramas = 0, tiempoDibujo = 0, ultimoInforme = 0;

void irA(Pantalla p) {
    if (nivel + 1 >= PROFUNDIDAD_MAX || actual() == p) return;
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

// --- Reproducción --------------------------------------------------------------------

const char* textoModo() {
    if (cola::aleatorio()) return "Aleatorio";
    if (cola::repetir() == cola::Repetir::Una) return "Repetir una";
    if (cola::repetir() == cola::Repetir::Todas) return "Repetir todas";
    return "";
}

// Hace sonar lo que diga la cola (o para si se acabó)
void sonarActual() {
    const int i = cola::actual();
    if (i < 0) {
        player::parar();
        listaCanciones.marcar(-1);
        listaGrupo.marcar(-1);
        reconstruirMenu();
        if (actual() == Pantalla::Reproduciendo) volver(false);
        contenidoSucio = true;
        return;
    }
    player::reproducir(library::cancion(i).ruta);
    listaCanciones.marcar(i);
    marcarGrupo();
    reproduciendo.cancion(i, cola::posicion() + 1, cola::total(), textoModo());
    contenidoSucio = true;
}

// Empieza a sonar «lista» (nullptr = toda la biblioteca) desde su elemento «pos»
void empezarEn(const uint16_t* lista, int n, int pos) {
    const bool habiaCola = cola::actual() >= 0;
    cola::empezar(lista, n, pos);
    sonarActual();
    if (!habiaCola) reconstruirMenu();   // aparece «Reproduciendo»
}

// Abre la lista de canciones de un álbum o artista
void abrirGrupo(const uint16_t* lista, int n, const char* nombre) {
    grupo = lista;
    numGrupo = n;
    tituloCabecera(nombre, tituloGrupo, sizeof(tituloGrupo));
    listaGrupo.configurar(n, etiquetaGrupo, nullptr, false, "No hay canciones");
    marcarGrupo();
    irA(Pantalla::CancionesGrupo);
}

// Abre un artista: si solo tiene un álbum, directamente sus canciones
void abrirArtista(int g) {
    artistaVisto = g;
    numAlbumesArtista = library::albumesDeArtista(g, albumesArtista);
    int n;
    const uint16_t* lista = library::cancionesArtista(g, n);
    if (numAlbumesArtista <= 1) {
        abrirGrupo(lista, n, library::nombreArtista(g));
        return;
    }
    conTodas = true;
    tituloCabecera(library::nombreArtista(g), tituloArtista, sizeof(tituloArtista));
    listaAlbumesArtista.configurar(numAlbumesArtista + 1, etiquetaAlbumArtista, nullptr, true, "");
    irA(Pantalla::AlbumesArtista);
}

void anterior() {
    // Como en el iPod: con la canción avanzada, «anterior» vuelve a su principio
    if (player::estado().posicionMs > ANTERIOR_REINICIA_MS) sonarActual();
    else { cola::anterior(); sonarActual(); }
}

// --- Manejadores -----------------------------------------------------------------------

void enter() {
    switch (actual()) {
        case Pantalla::Menu:
            switch (itemsMenu[listaMenu.seleccion()]) {
                case ITEM_ARTISTAS:
                    irA(Pantalla::Artistas);
                    break;
                case ITEM_ALBUMES:
                    irA(Pantalla::Albumes);
                    break;
                case ITEM_CANCIONES:
                    irA(Pantalla::Canciones);
                    break;
                case ITEM_ALEATORIO:
                    cola::aleatorio(!cola::aleatorio());
                    guardarModo();
                    if (cola::actual() >= 0)
                        reproduciendo.cancion(cola::actual(), cola::posicion() + 1, cola::total(), textoModo());
                    contenidoSucio = true;
                    break;
                case ITEM_REPETIR: {
                    cola::Repetir r = cola::repetir();
                    cola::repetir(r == cola::Repetir::No ? cola::Repetir::Una
                                  : r == cola::Repetir::Una ? cola::Repetir::Todas
                                                            : cola::Repetir::No);
                    guardarModo();
                    if (cola::actual() >= 0)
                        reproduciendo.cancion(cola::actual(), cola::posicion() + 1, cola::total(), textoModo());
                    contenidoSucio = true;
                    break;
                }
                case ITEM_AJUSTES:
                    irA(Pantalla::Ajustes);
                    break;
                case ITEM_REPRODUCIENDO:
                    irA(Pantalla::Reproduciendo);
                    break;
            }
            break;
        case Pantalla::Ajustes:
            if (listaAjustes.seleccion() == AJ_BRILLO) {
                deslizadorBrillo.configurar(ajustes::BRILLO_MIN, ajustes::BRILLO_MAX,
                                            ajustes::valores().brillo);
                irA(Pantalla::Brillo);
            } else {   // Tema: pasa al siguiente color y se redibuja todo
                ajustes::Valores& v = ajustes::valores();
                v.tema = (uint8_t)((v.tema + 1) % theme::NUM_TEMAS);
                theme::aplicarTema(v.tema);
                ajustes::guardarLuego();
                cabeceraSucia = true;
                contenidoSucio = true;
            }
            break;
        case Pantalla::Brillo:
            volver(false);   // ENTER también confirma
            break;
        case Pantalla::Artistas:
            if (library::numArtistas() > 0) abrirArtista(listaArtistas.seleccion());
            break;
        case Pantalla::AlbumesArtista: {
            const int fila = listaAlbumesArtista.seleccion();
            int n;
            const uint16_t* lista = library::cancionesArtista(artistaVisto, n);
            if (conTodas && fila == 0) {
                abrirGrupo(lista, n, library::nombreArtista(artistaVisto));
            } else {
                const library::Grupo& a = albumesArtista[fila - (conTodas ? 1 : 0)];
                abrirGrupo(lista + a.inicio, a.numero, library::nombreAlbumDe(lista[a.inicio]));
            }
            break;
        }
        case Pantalla::Albumes:
            if (library::numAlbumes() > 0) {
                const int g = listaAlbumes.seleccion();
                int n;
                const uint16_t* lista = library::cancionesAlbum(g, n);
                abrirGrupo(lista, n, library::nombreAlbum(g));
            }
            break;
        case Pantalla::Canciones: {
            if (library::total() == 0) break;
            const int i = listaCanciones.seleccion();
            if (i != cola::actual()) empezarEn(nullptr, library::total(), i);   // la que ya suena: solo ir a verla
            irA(Pantalla::Reproduciendo);
            break;
        }
        case Pantalla::CancionesGrupo: {
            if (numGrupo == 0) break;
            const int fila = listaGrupo.seleccion();
            // Suena solo este álbum/artista; la que ya suena: solo ir a verla
            if (grupo[fila] != cola::actual()) empezarEn(grupo, numGrupo, fila);
            irA(Pantalla::Reproduciendo);
            break;
        }
        case Pantalla::Reproduciendo:
            player::alternarPausa();
            break;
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
    const bool enReproduccion = actual() == Pantalla::Reproduciendo;
    switch (e.tipo) {
        case input::Tipo::Giro:
            if (enReproduccion) {
                int v = player::estado().volumen + e.pasos;   // volumen: sin aceleración
                player::volumen(v);
                v = player::estado().volumen;
                reproduciendo.volumen(v, player::VOLUMEN_MAX);
                ajustes::valores().volumen = (uint8_t)v;
                ajustes::guardarLuego();
            } else if (actual() == Pantalla::Brillo) {
                if (deslizadorBrillo.mover(e.pasos)) {   // la luz cambia en directo
                    ajustes::valores().brillo = (uint8_t)deslizadorBrillo.valor();
                    backlight::set(ajustes::nivelBrillo());
                    ajustes::guardarLuego();
                }
            } else if (esLista(actual())) {
                static_cast<ui::ListView&>(vista(actual())).mover(acelerar(e.pasos, e.ms));
                contenidoSucio = true;
            }
            break;
        case input::Tipo::Corta:
            if (e.boton == input::Boton::Enter) enter();
            else if (e.boton == input::Boton::Back) volver(false);
            break;
        case input::Tipo::Larga:   // las repeticiones se ignoran: una larga = una acción
            if (enReproduccion) {
                if (e.boton == input::Boton::Enter) { cola::siguiente(); sonarActual(); }
                else anterior();
            } else if (e.boton == input::Boton::Back) {
                volver(true);
            }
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
    if (st.terminadas != terminadasVistas) {   // acabó una canción
        terminadasVistas = st.terminadas;
        cola::alTerminar();
        sonarActual();
    }
    if (actual() == Pantalla::Reproduciendo || (trans.activa && trans.desde == Pantalla::Reproduciendo)) {
        reproduciendo.progreso(st.posicionMs, st.duracionMs);
    }
}

// --- Dibujo ------------------------------------------------------------------------------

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

    // Batería a la derecha (solo si se puede medir: hace falta el divisor)
    if (bateria::disponible()) {
        const int bx = display::ANCHO - 34, ancho = 22, alto = 11;
        const int pct = bateria::porcentaje();
        const uint16_t color = pct <= 15 ? theme::rgb(255, 60, 40) : theme::TEXTO;
        s.drawRect(bx, yc - alto / 2, ancho, alto, color);
        s.fillRect(bx + ancho, yc - 2, 2, 5, color);   // borne
        s.fillRect(bx + 2, yc - alto / 2 + 2, (ancho - 4) * pct / 100, alto - 4, color);
    }
    s.fillRect(0, ui::ALTO_CABECERA, display::ANCHO, ui::Y_LISTA - ui::ALTO_CABECERA, theme::ACENTO);
}

// Fotograma completo: cabecera (si hace falta) + toda la zona de contenido
void dibujarCompleto(uint32_t ahora) {
    TFT_eSprite& s = display::lienzo();
    const bool conCabecera = cabeceraSucia;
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
        vista(trans.desde).dibujar(s, -trans.dir * d);
        vista(actual()).dibujar(s, trans.dir * (display::ANCHO - d));
    } else {
        vista(actual()).dibujar(s, 0);
    }

    if (conCabecera) display::presentar();
    else display::presentar(ui::Y_LISTA, ui::ALTO_LISTA);
}

bool necesitaCompleto() {
    return trans.activa || contenidoSucio || cabeceraSucia || vista(actual()).animando();
}

}  // namespace

namespace app {

void begin() {
    // Lo que se recuerda de la última vez
    const ajustes::Valores& v = ajustes::valores();
    cola::aleatorio(v.aleatorio != 0);
    cola::repetir(v.repetir == 1 ? cola::Repetir::Una
                  : v.repetir == 2 ? cola::Repetir::Todas : cola::Repetir::No);
    player::volumen(v.volumen);
    bateria::begin();

    reconstruirMenu();
    listaArtistas.configurar(library::numArtistas(), etiquetaArtista, nullptr, true,
                             "No hay canciones");
    listaAlbumes.configurar(library::numAlbumes(), etiquetaAlbum, nullptr, true, "No hay canciones");
    listaCanciones.configurar(library::total(), etiquetaCancion, nullptr, false,
                              "No hay canciones");
    listaAjustes.configurar(NUM_AJUSTES, etiquetaAjuste, nullptr, true, "");
    terminadasVistas = player::estado().terminadas;
    dibujarCompleto(millis());
    contenidoSucio = false;
    ultimoFotograma = millis();
}

void loop() {
    // 1. Eventos: con algo moviéndose, esperar solo hasta el próximo fotograma
    uint32_t ahora = millis();
    const bool activo = necesitaCompleto() || actual() == Pantalla::Reproduciendo;
    uint32_t espera = 30;
    if (activo) {
        uint32_t pasado = ahora - ultimoFotograma;
        espera = pasado >= FOTOGRAMA_MS ? 0 : FOTOGRAMA_MS - pasado;
    }
    input::Evento e;
    if (input::leer(e, espera)) {
        do { atender(e); } while (input::leer(e, 0));
    }

    // 2. Reproductor, ajustes pendientes de guardar y batería
    revisarReproductor();
    ajustes::atender();
    static int ultimaBateria = -2;
    bateria::atender();
    if (bateria::porcentaje() != ultimaBateria) {
        ultimaBateria = bateria::porcentaje();
        cabeceraSucia = true;
    }

    // 3. Fotograma
    ahora = millis();
    const uint32_t dt = ahora - ultimoFotograma;
    if (dt < FOTOGRAMA_MS) {
        logsys::atenderSerie();
        return;
    }
    // Tras un rato quieto, la animación empieza desde el principio, sin saltos
    vista(actual()).avanzar(dt > 2 * FOTOGRAMA_MS ? FOTOGRAMA_MS : dt);

    const uint32_t t0 = millis();
    bool dibujado = false;
    if (necesitaCompleto()) {
        contenidoSucio = false;
        dibujarCompleto(ahora);
        dibujado = true;
    } else {
        int y, alto;
        if (vista(actual()).dibujarCambios(display::lienzo(), y, alto)) {
            display::presentar(y, alto);
            dibujado = true;
        }
    }
    if (dibujado) {
        ultimoFotograma = ahora;
        fotogramas++;
        tiempoDibujo += millis() - t0;
    } else if (dt > 2 * FOTOGRAMA_MS) {
        ultimoFotograma = ahora - FOTOGRAMA_MS;   // reloj de animación al día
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
