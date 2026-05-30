//Mp3States.h
#ifndef MP3_STATES_H
#define MP3_STATES_H
#include <Arduino.h>
#include <FS.h>
#include <SD.h>

enum AudioCommandType {
    CMD_PLAY_FILE,
    CMD_PAUSE,
    CMD_RESUME,
    CMD_STOP,
    CMD_VOLUME
};

struct AudioCommand {
    AudioCommandType type;
    char filepath[194]; 
    uint8_t volume_level;
};

// Exponemos el buzón para que StateHandlers.cpp lo pueda usar
extern QueueHandle_t audioCommandQueue;

// 2. Añadir los Modos de Reproducción (Cimiento para Spotify)
enum PlayMode {
    M_NORMAL,
    M_SHUFFLE,
    M_REPEAT_ONE
};

#pragma pack(push, 1)
struct SongRecord {
    uint16_t album_id;      // Número de la carpeta/álbum
    char title[60];         // Nombre de la canción
    char filepath[194];     // Ruta completa en la SD
};
#pragma pack(pop)

void scanDirectory(File dir, File &dbFile, uint16_t &currentAlbumId);
void scanDirectory(File dir, File &dbFile, uint16_t &currentAlbumId);

// Definimos los estados posibles de la máquina
enum Mp3State {
    MAIN_MENU,
    LIST_ARTISTS,
    LIST_ALBUMS,
    LIST_SONGS,
    PLAYER_SCREEN, // Pantalla de reproducción
    SETTINGS,
    E_BRIGHT,
};

// Definimos las cosas que pueden suceder (Eventos)
enum Mp3Event {
    BTN_NEXT,
    BTN_UP,
    BTN_DW,
    BTN_PREV,
    BTN_ENTER,
    BTN_BACK,
    BTN_SS,
    TRACK_FINISHED,
    AUDIO_TIME_TICK,     // NUEVO: El audio avisa que ha pasado 1 segundo
    AUDIO_META_READY
};

struct Mp3Context {
    bool dark_mode;
    int currentListSize;    //tamaño actual de la lista
    int porcentajeBat;
    int brillo;
    bool stateChange;       //hemos hecho un cambio de estado? verificación para actualizar el header
    Mp3State currentState;    //estado en el que nos encontramos
    Mp3State history[5];    //historial de menus pasados
    int historyIdx[5];    //último punto en el menu en el que estamos en los menus anteriores(seleccion)
    int historyDepth;     //último punto en el que se ha escrito en el historial
    int selectedIndex;    //indice en el que se encuentra de la lista del menu
    char currentFolder[64];   //dirección de la carpeta actual
    int volumen;   //volumen de la música
    int scrollOffset;   //ofset para la pantalla
    uint32_t playingIndex;     // Índice EXACTO en SONGS.DAT de la canción que está sonando
    uint32_t playingListSize;  // Tamaño de la lista que se está reproduciendo
    PlayMode playMode;          // Normal, Aleatorio, Repetir...
    char currentSongName[60];
    char currentArtist[60];
    char currentAlbum[60];
    uint32_t elapsedSecs; // Cuánto lleva reproduciéndose
    uint32_t totalSecs;   // Cuánto tiempo le queda / total
    bool isPlaying;
    uint8_t volume;
    uint32_t totalSongs;
};

//firmas
void handleMainMenu(Mp3Context *ctx, Mp3Event event);
void handleListSongs(Mp3Context *ctx, Mp3Event event);
void handleSettings(Mp3Context *ctx, Mp3Event event);
void handleBrillo(Mp3Context *ctx, Mp3Event event);
void handlePlayer(Mp3Context *ctx, Mp3Event event);
void actualizarPantalla(Mp3Context *ctx);
void dibujarHeader(const char* titulo, const Mp3Context *ctx);
void dibujarBrillo(const Mp3Context *ctx);
void dibujarCanciones(const Mp3Context *ctx);
void drawPlayerScreen(Mp3Context *ctx);
#endif