// include/Mp3States.h
#ifndef MP3_STATES_H
#define MP3_STATES_H

#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include <TFT_eSPI.h>
#include <SPI.h>

// Definición de Pines de Hardware
#define SD_SCK  18
#define SD_MISO 17
#define SD_MOSI 13
#define SD_CS   5

#define PIN_TFT_BL 3

#define PIN_ENC_A 47
#define PIN_ENC_B 21
#define PIN_BTN_ENTER 1
#define PIN_BTN_BACK 2

// Estructuras y Enumeraciones de Audio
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

// Máquina de Estados del Sistema
enum Mp3State {
    MAIN_MENU,
    LIST_ARTISTS,
    LIST_ALBUMS,
    LIST_SONGS,
    PLAYER_SCREEN, 
    SETTINGS,
    E_BRIGHT,
    SD_MISSING // Estado seguro en caso de fallo de SD
};

enum Mp3Event {
    BTN_NEXT,
    BTN_UP,
    BTN_DW,
    BTN_PREV,
    BTN_ENTER,
    BTN_BACK,
    BTN_SS,
    TRACK_FINISHED,
    AUDIO_TIME_TICK,     
    AUDIO_META_READY
};

struct Mp3Context {
    bool dark_mode;
    int currentListSize;    
    int porcentajeBat;
    int brillo;
    bool stateChange;       
    Mp3State currentState;    
    Mp3State history[5];    
    int historyIdx[5];    
    int historyDepth;     
    int selectedIndex;    
    char currentFolder[64];   
    int volumen;   
    int scrollOffset;   
    uint32_t playingIndex;     
    uint32_t playingListSize;  
    PlayMode playMode;          
    char currentSongName[60];
    char currentArtist[60];
    char currentAlbum[60];
    uint32_t elapsedSecs; 
    uint32_t totalSecs;   
    bool isPlaying;
    uint8_t volume;
    uint32_t totalSongs;
};

// Variables globales compartidas (Declaraciones Externas)
extern QueueHandle_t audioCommandQueue;
extern QueueHandle_t eventQueue;
extern TFT_eSPI tft;
extern bool sdConnected;
extern SPIClass spiSD;

extern uint16_t colorFondo;
extern uint16_t colorTexto;
extern uint16_t colorNoSel;
extern uint16_t colorSel;

// Declaración de Tareas de FreeRTOS
void TaskUI(void * pvParameters);
void TaskInputs(void * pvParameters);
void TaskAudio(void * pvParameters);

// Declaración de Funciones del Gestor de Archivos / Base de Datos
void buildSongsDatabase();
void scanDirectory(File dir, File &dbFile, uint16_t &currentAlbumId);
bool getSongByIndex(uint32_t index, SongRecord &outputSong);

// Declaración de Manejadores de Estado (FSM)
void handleMainMenu(Mp3Context *ctx, Mp3Event event);
void handleListSongs(Mp3Context *ctx, Mp3Event event);
void handleSettings(Mp3Context *ctx, Mp3Event event);
void handleBrillo(Mp3Context *ctx, Mp3Event event);
void handlePlayer(Mp3Context *ctx, Mp3Event event);
void handleSdMissing(Mp3Context *ctx, Mp3Event event);

// Declaración de Funciones Gráficas
void actualizarPantalla(Mp3Context *ctx);
void dibujarHeader(const char* titulo, const Mp3Context *ctx);
void dibujarBrillo(const Mp3Context *ctx);
void dibujarSettings(const Mp3Context *ctx);
void dibujarMenuPrincipal(const Mp3Context *ctx);
void dibujarCanciones(const Mp3Context *ctx);
void drawPlayerScreen(Mp3Context *ctx);
void dibujarSdMissing(const Mp3Context *ctx);

// Función helper para control de brillo por hardware
void setHardwareBrightness(uint8_t percentage);

#endif // MP3_STATES_H