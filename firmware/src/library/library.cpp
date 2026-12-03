#include "library/library.h"
#include <SD.h>
#include <dirent.h>
#include <esp_heap_caps.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "library/id3.h"
#include "library/texto.h"
#include "system/log.h"

namespace {
constexpr int MAX_CANCIONES = 4000;           // 1 MB de PSRAM
constexpr int PROFUNDIDAD = 6;                // carpetas dentro de carpetas
constexpr const char* MONTAJE = "/sd";        // dónde monta SD.begin() la tarjeta
constexpr const char* ARCHIVO_INDICE = "/SONGS.DAT";
constexpr const char* ARCHIVO_FIRMA = "/SONGS.SIG";
constexpr uint32_t MAGIA = 0x4433504D;        // «MP3D»
constexpr uint32_t VERSION = 2;          // 2: artista/álbum desde carpetas

struct Firma {
    uint32_t magia;
    uint32_t version;
    uint32_t canciones;
    uint32_t hash;
};

library::Cancion* canciones = nullptr;   // en PSRAM
int numCanciones = 0;
const library::Cancion vacia = {0xFFFF, "", "", "", ""};

// --- Recorrido de la SD ---

bool esMp3(const char* nombre) {
    size_t n = strlen(nombre);
    return n > 4 && strcasecmp(nombre + n - 4, ".mp3") == 0;
}

uint32_t fnv(uint32_t h, const void* datos, size_t n) {
    const uint8_t* p = (const uint8_t*)datos;
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u;
    return h;
}

int descartadas = 0;   // rutas demasiado largas para el registro

// Apunta las rutas de todos los MP3 y calcula la firma (sin abrir los archivos)
void recorrer(char* ruta, size_t len, int profundidad, uint32_t& hash) {
    char completa[300];
    snprintf(completa, sizeof(completa), "%s%s", MONTAJE, len ? ruta : "/");
    DIR* dir = opendir(completa);
    if (!dir) return;

    struct dirent* ent;
    while ((ent = readdir(dir)) != nullptr && numCanciones < MAX_CANCIONES) {
        const char* nombre = ent->d_name;
        if (nombre[0] == '.' || !strncmp(nombre, "System Volume", 13)) continue;

        size_t n = strlen(nombre);
        if (len + 1 + n + 1 > 256) { descartadas++; continue; }
        ruta[len] = '/';
        memcpy(ruta + len + 1, nombre, n + 1);
        size_t nuevoLen = len + 1 + n;

        if (ent->d_type == DT_DIR) {
            if (profundidad > 0) recorrer(ruta, nuevoLen, profundidad - 1, hash);
        } else if (esMp3(nombre)) {
            struct stat st;
            snprintf(completa, sizeof(completa), "%s%s", MONTAJE, ruta);
            if (stat(completa, &st) != 0 || st.st_size == 0) continue;
            if (nuevoLen >= sizeof(library::Cancion::ruta)) { descartadas++; continue; }

            library::Cancion& c = canciones[numCanciones++];
            memset(&c, 0, sizeof(c));
            c.portada = 0xFFFF;
            memcpy(c.ruta, ruta, nuevoLen + 1);
            uint32_t tam = (uint32_t)st.st_size;
            hash = fnv(hash, ruta, nuevoLen);
            hash = fnv(hash, &tam, sizeof(tam));
        }
        ruta[len] = '\0';
    }
    closedir(dir);
}

// Título a partir del nombre del archivo: «mi_cancion.mp3» → «mi cancion»
void tituloDesdeNombre(const char* ruta, char* destino, size_t tam) {
    const char* nombre = strrchr(ruta, '/');
    nombre = nombre ? nombre + 1 : ruta;
    char tmp[128];
    strlcpy(tmp, nombre, sizeof(tmp));
    char* punto = strrchr(tmp, '.');
    if (punto) *punto = '\0';
    for (char* p = tmp; *p; p++) if (*p == '_') *p = ' ';

    // El descargador que se usó añade « (youtube)» al final: no es parte del título
    const char* SUFIJO = " (youtube)";
    size_t n = strlen(tmp), ns = strlen(SUFIJO);
    if (n > ns && strcasecmp(tmp + n - ns, SUFIJO) == 0) tmp[n - ns] = '\0';
    texto::Destino d(destino, tam);
    texto::desdeUtf8((const uint8_t*)tmp, strlen(tmp), d);
    texto::limpiarEspacios(destino);
}

// Copia un trozo de la ruta (UTF-8) a un campo, adaptado a la fuente
void copiarTrozo(const char* desde, const char* hasta, char* destino, size_t tam) {
    texto::Destino d(destino, tam);
    texto::desdeUtf8((const uint8_t*)desde, (size_t)(hasta - desde), d);
    texto::limpiarEspacios(destino);
}

// Sin etiquetas: /Artista/Álbum/cancion.mp3 → artista y álbum de las carpetas.
// Solo rellena lo que falte; con una sola carpeta no se adivina nada.
void desdeCarpetas(library::Cancion& c) {
    const char* ruta = c.ruta;
    const char* fin = strrchr(ruta, '/');               // antes del nombre
    if (!fin || fin == ruta) return;
    const char* ini = fin - 1;                          // antes de la carpeta del álbum
    while (ini > ruta && *ini != '/') ini--;
    if (ini == ruta) return;
    const char* ini2 = ini - 1;                         // antes de la del artista
    while (ini2 > ruta && *ini2 != '/') ini2--;
    if (!c.album[0]) copiarTrozo(ini + 1, fin, c.album, sizeof(c.album));
    if (!c.artista[0]) copiarTrozo(ini2 + 1, ini, c.artista, sizeof(c.artista));
}

int compararCanciones(const void* a, const void* b) {
    const library::Cancion* x = (const library::Cancion*)a;
    const library::Cancion* y = (const library::Cancion*)b;
    int r = texto::comparar(x->titulo, y->titulo);
    return r ? r : strcmp(x->ruta, y->ruta);
}

bool leerFirma(Firma& f) {
    File a = SD.open(ARCHIVO_FIRMA, FILE_READ);
    bool ok = a && a.read((uint8_t*)&f, sizeof(f)) == sizeof(f);
    if (a) a.close();
    return ok && f.magia == MAGIA && f.version == VERSION;
}

bool cargarIndice(int esperadas) {
    File a = SD.open(ARCHIVO_INDICE, FILE_READ);
    if (!a) return false;
    size_t bytes = (size_t)esperadas * sizeof(library::Cancion);
    bool ok = a.size() == bytes && a.read((uint8_t*)canciones, bytes) == bytes;
    a.close();
    return ok;
}

bool guardar(const Firma& f) {
    File a = SD.open(ARCHIVO_INDICE, FILE_WRITE);
    if (!a) return false;
    size_t bytes = (size_t)numCanciones * sizeof(library::Cancion);
    bool ok = a.write((const uint8_t*)canciones, bytes) == bytes;
    a.close();
    if (!ok) return false;

    File b = SD.open(ARCHIVO_FIRMA, FILE_WRITE);
    ok = b && b.write((const uint8_t*)&f, sizeof(f)) == sizeof(f);
    if (b) b.close();
    return ok;
}

// --- Artistas y álbumes ---

uint16_t* porArtista = nullptr;          // índices de canciones, por artista/álbum/archivo
uint16_t* porAlbum = nullptr;            // índices de canciones, por álbum/archivo
library::Grupo* gruposArtista = nullptr;
library::Grupo* gruposAlbum = nullptr;
library::Grupo* albumesTmp = nullptr;    // álbumes del artista que se está viendo
int numGruposArtista = 0, numGruposAlbum = 0;

const char* campoArtista(const library::Cancion& c) { return c.artista; }
const char* campoAlbum(const library::Cancion& c) { return c.album; }

// Como texto::comparar, pero lo vacío («desconocido») va al final
int compararClave(const char* a, const char* b) {
    if (!*a || !*b) return (*a ? 0 : 1) - (*b ? 0 : 1);
    return texto::comparar(a, b);
}

int compararPorArtista(const void* x, const void* y) {
    const library::Cancion& a = canciones[*(const uint16_t*)x];
    const library::Cancion& b = canciones[*(const uint16_t*)y];
    int r = compararClave(a.artista, b.artista);
    if (!r) r = compararClave(a.album, b.album);
    return r ? r : strcmp(a.ruta, b.ruta);
}

int compararPorAlbum(const void* x, const void* y) {
    const library::Cancion& a = canciones[*(const uint16_t*)x];
    const library::Cancion& b = canciones[*(const uint16_t*)y];
    int r = compararClave(a.album, b.album);
    return r ? r : strcmp(a.ruta, b.ruta);
}

// Parte una lista ya ordenada en tramos con el mismo valor del campo
int partir(const uint16_t* lista, int n, const char* (*campo)(const library::Cancion&),
           library::Grupo* salida) {
    int grupos = 0;
    for (int i = 0; i < n; i++) {
        if (i == 0 || compararClave(campo(canciones[lista[i - 1]]), campo(canciones[lista[i]])) != 0) {
            salida[grupos].inicio = (uint16_t)i;
            salida[grupos].numero = 0;
            grupos++;
        }
        salida[grupos - 1].numero++;
    }
    return grupos;
}

bool agrupar() {
    if (!porArtista) {
        // Todo en un solo bloque de PSRAM (~64 KB con 4000 canciones)
        const size_t listas = MAX_CANCIONES * sizeof(uint16_t);
        const size_t grupos = MAX_CANCIONES * sizeof(library::Grupo);
        uint8_t* p = (uint8_t*)heap_caps_malloc(2 * listas + 3 * grupos, MALLOC_CAP_SPIRAM);
        if (!p) {
            LOG("ERROR: sin PSRAM para artistas y albumes");
            return false;
        }
        porArtista = (uint16_t*)p;
        porAlbum = (uint16_t*)(p + listas);
        gruposArtista = (library::Grupo*)(p + 2 * listas);
        gruposAlbum = gruposArtista + MAX_CANCIONES;
        albumesTmp = gruposAlbum + MAX_CANCIONES;
    }
    for (int i = 0; i < numCanciones; i++) porArtista[i] = porAlbum[i] = (uint16_t)i;
    qsort(porArtista, numCanciones, sizeof(uint16_t), compararPorArtista);
    qsort(porAlbum, numCanciones, sizeof(uint16_t), compararPorAlbum);
    numGruposArtista = partir(porArtista, numCanciones, campoArtista, gruposArtista);
    numGruposAlbum = partir(porAlbum, numCanciones, campoAlbum, gruposAlbum);
    LOG("Biblioteca: %d artistas, %d albumes", numGruposArtista, numGruposAlbum);
    return true;
}

}  // namespace

namespace library {

bool cargar(Progreso progreso) {
    const uint32_t t0 = millis();
    if (!canciones) {
        canciones = (Cancion*)heap_caps_malloc(MAX_CANCIONES * sizeof(Cancion), MALLOC_CAP_SPIRAM);
        if (!canciones) {
            LOG("ERROR: sin PSRAM para la biblioteca");
            return false;
        }
    }

    // 1. Recorrer la SD (rápido: solo nombres y tamaños)
    numCanciones = 0;
    descartadas = 0;
    char ruta[256] = "";
    uint32_t hash = 2166136261u;
    recorrer(ruta, 0, PROFUNDIDAD, hash);
    const Firma firma{MAGIA, VERSION, (uint32_t)numCanciones, hash};
    LOG("Biblioteca: %d MP3 encontrados en %lu ms%s", numCanciones,
        (unsigned long)(millis() - t0), descartadas ? " (algunos con ruta demasiado larga)" : "");

    // 2. Si la SD no ha cambiado, el índice guardado vale
    Firma guardada;
    if (leerFirma(guardada) && guardada.canciones == firma.canciones && guardada.hash == firma.hash &&
        cargarIndice(numCanciones)) {
        LOG("Biblioteca: indice cargado (%lu ms)", (unsigned long)(millis() - t0));
        return agrupar();
    }

    // 3. Ha cambiado: leer las etiquetas de cada canción
    LOG("Biblioteca: la SD ha cambiado, leyendo etiquetas...");
    for (int i = 0; i < numCanciones; i++) {
        Cancion& c = canciones[i];
        File f = SD.open(c.ruta, FILE_READ);
        if (f) {
            id3::Etiquetas e;
            id3::leer(f, e);
            f.close();
            memcpy(c.titulo, e.titulo, sizeof(c.titulo));
            memcpy(c.artista, e.artista, sizeof(c.artista));
            memcpy(c.album, e.album, sizeof(c.album));
        }
        if (!c.titulo[0]) tituloDesdeNombre(c.ruta, c.titulo, sizeof(c.titulo));
        if (!c.artista[0] || !c.album[0]) desdeCarpetas(c);
        if (progreso) progreso(i + 1, numCanciones);
    }

    qsort(canciones, numCanciones, sizeof(Cancion), compararCanciones);
    if (!guardar(firma)) LOG("AVISO: no se pudo guardar SONGS.DAT (se regenerara)");
    LOG("Biblioteca: %d canciones indexadas en %lu ms", numCanciones,
        (unsigned long)(millis() - t0));
    return agrupar();
}

int total() { return numCanciones; }

const Cancion& cancion(int i) {
    return (i >= 0 && i < numCanciones) ? canciones[i] : vacia;
}

// --- Artistas y álbumes ---

int numArtistas() { return numGruposArtista; }

const char* nombreArtista(int g) {
    if (g < 0 || g >= numGruposArtista) return "";
    const char* n = canciones[porArtista[gruposArtista[g].inicio]].artista;
    return n[0] ? n : "Artista desconocido";
}

const uint16_t* cancionesArtista(int g, int& n) {
    if (g < 0 || g >= numGruposArtista) { n = 0; return porArtista; }
    n = gruposArtista[g].numero;
    return porArtista + gruposArtista[g].inicio;
}

int albumesDeArtista(int g, const Grupo*& albumes) {
    int n;
    const uint16_t* lista = cancionesArtista(g, n);
    albumes = albumesTmp;
    return partir(lista, n, campoAlbum, albumesTmp);
}

int numAlbumes() { return numGruposAlbum; }

const char* nombreAlbum(int g) {
    if (g < 0 || g >= numGruposAlbum) return "";
    return nombreAlbumDe(porAlbum[gruposAlbum[g].inicio]);
}

const uint16_t* cancionesAlbum(int g, int& n) {
    if (g < 0 || g >= numGruposAlbum) { n = 0; return porAlbum; }
    n = gruposAlbum[g].numero;
    return porAlbum + gruposAlbum[g].inicio;
}

const char* nombreAlbumDe(int i) {
    const char* n = cancion(i).album;
    return n[0] ? n : "Álbum desconocido";
}

}  // namespace library
