#include "Globals.h"
#include "AudioFileSourceSD.h"
#include "AudioFileSourceID3.h"
#include "AudioGeneratorMP3.h"
#include "AudioOutputI2S.h"
#include "DisplayManager.h"
#include "audio_system.h"
#include "ui_menu.h"

// Definición de las variables compartidas de Globals.h
QueueHandle_t audioCommandQueue = NULL;
QueueHandle_t eventQueue = NULL;
bool sdDisponible = false;
Mp3Context playerCtx; 
TFT_eSPI tft = TFT_eSPI();
SPIClass spiSD(FSPI);

// Inicialización defensiva de punteros de audio a nullptr
AudioGeneratorMP3 *mp3 = nullptr;
AudioOutputI2S *out = nullptr;
AudioFileSourceSD *file = nullptr;
AudioFileSourceID3 *id3 = nullptr;

DisplayManager display;

void setup() {
    Serial.begin(115200);
    uint32_t startTime = millis();
    while (!Serial && millis() < 2000) { ; }
    Serial.println("\n--- Iniciando Hardware ---");

    // 1. Crear las colas de comunicación primero
    audioCommandQueue = xQueueCreate(5, sizeof(AudioCommand));
    eventQueue = xQueueCreate(10, sizeof(Mp3Event));

    if (audioCommandQueue == NULL || eventQueue == NULL) {
        Serial.println("Error Crítico: No se pudieron crear las colas de FreeRTOS.");
        while (1) { delay(1000); } 
    }

    // 2. Inicializar la pantalla TFT mediante el gestor
    display.begin();
    display.drawHeader("Iniciando Sistema...");

    // 3. Inicializar variables del contexto global
    playerCtx.dark_mode = true;
    playerCtx.selectedIndex = 0;
    playerCtx.porcentajeBat = 100;
    playerCtx.brillo = 80;
    playerCtx.volume = 50;
    playerCtx.isPlaying = false;
    playerCtx.playingIndex = 9999;
    playerCtx.elapsedSecs = 0;
    playerCtx.totalSecs = 0;
    playerCtx.scrollOffset = 0;
    playerCtx.stateChange = true;

    // 4. Configurar botones físicos con Pull-Up
    pinMode(PIN_BTN_ENTER, INPUT_PULLUP);
    pinMode(PIN_BTN_BACK, INPUT_PULLUP);

    // 5. Configurar almacenamiento SD de forma tolerante a fallos
    spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
    if (!SD.begin(SD_CS, spiSD)) { 
        Serial.println("Error: Tarjeta SD no encontrada.");
        sdDisponible = false;
        playerCtx.currentState = SD_MISSING;
        playerCtx.totalSongs = 0;
        playerCtx.currentListSize = 0;
        actualizarPantalla(&playerCtx);
    } else {
        Serial.println("SD Iniciada. Comprobando base de datos...");
        sdDisponible = true;
        playerCtx.currentState = MAIN_MENU;
        playerCtx.currentListSize = 5;
        buildSongsDatabase();
        
        File f = SD.open("/SONGS.DAT", FILE_READ);
        if (f) {
            playerCtx.totalSongs = (f.size() / sizeof(SongRecord));
            f.close();
        } else {
            playerCtx.totalSongs = 0;
        }
    }

    // 6. Inicializar canal físico de audio I2S
    out = new AudioOutputI2S();
    out->SetPinout(14, 15, 16); // BCLK, LRCK, DIN
    mp3 = new AudioGeneratorMP3();

    // 7. Lanzamiento controlado de las Tareas concurrentes
    xTaskCreatePinnedToCore(TaskInputs, "INPUTS_TASK", 2048, NULL, 1, NULL, 0);
    xTaskCreatePinnedToCore(TaskUI,     "UI_TASK",     8192, NULL, 1, NULL, 0);
    xTaskCreatePinnedToCore(TaskAudio,  "AUDIO_TASK",  8192, NULL, 2, NULL, 1);

    Serial.println("Sistema iniciado. Operando sin fallos.");
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000)); 
}

// --- TAREA GRÁFICA / MAQUINA DE ESTADOS (Core 0) ---
void TaskUI(void * pvParameters) {
    Mp3Event incomingEvent;
    actualizarPantalla(&playerCtx);
    
    while(1) {
        if (eventQueue != NULL && xQueueReceive(eventQueue, &incomingEvent, portMAX_DELAY) == pdTRUE) {
            
            // Lógica de eventos de sistema generales
            if (incomingEvent == AUDIO_TIME_TICK && sdDisponible) {
                if (playerCtx.isPlaying) {
                    playerCtx.elapsedSecs++;
                    if (playerCtx.currentState == PLAYER_SCREEN) playerCtx.stateChange = true;
                }
            } 
            else if (incomingEvent == TRACK_FINISHED && sdDisponible) {
                if (playerCtx.playMode == M_NORMAL) {
                    playerCtx.playingIndex++;
                    if (playerCtx.playingIndex >= playerCtx.playingListSize) playerCtx.playingIndex = 0;
                } else if (playerCtx.playMode == M_SHUFFLE) {
                    playerCtx.playingIndex = random(0, playerCtx.playingListSize);
                }
                
                SongRecord nextSong;
                if (getSongByIndex(playerCtx.playingIndex, nextSong)) {
                    AudioCommand orden;
                    orden.type = CMD_PLAY_FILE;
                    strncpy(orden.filepath, nextSong.filepath, sizeof(orden.filepath));
                    xQueueSend(audioCommandQueue, &orden, portMAX_DELAY);
                    
                    strncpy(playerCtx.currentSongName, nextSong.title, sizeof(playerCtx.currentSongName));
                    playerCtx.elapsedSecs = 0;
                    playerCtx.isPlaying = true;
                    if (playerCtx.currentState == PLAYER_SCREEN) playerCtx.stateChange = true;
                }
            }

            // Máquina de estados
            switch(playerCtx.currentState) {
                case SD_MISSING:
                    handleSDMissing(&playerCtx, incomingEvent);
                    break;
                case MAIN_MENU:
                    handleMainMenu(&playerCtx, incomingEvent);
                    break;
                case LIST_SONGS:
                    handleListSongs(&playerCtx, incomingEvent);
                    break;
                case PLAYER_SCREEN:
                    handlePlayer(&playerCtx, incomingEvent);
                    break;
                case SETTINGS:
                    handleSettings(&playerCtx, incomingEvent);
                    break;
                case E_BRIGHT:
                    handleBrillo(&playerCtx, incomingEvent);
                    break;
                default:
                    break;
            }
            actualizarPantalla(&playerCtx);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

// --- TAREA DE LECTURA DE INTERRUPTORES Y ENCODER DE ALTA ESTABILIDAD (Core 0) ---
void TaskInputs(void *pvParameters) {
    bool lastStateEnter = HIGH;
    bool lastStateBack = HIGH;
    unsigned long lastButtonTime = 0;
    
    // Configuración local del encoder por software
    pinMode(PIN_ENC_A, INPUT_PULLUP);
    pinMode(PIN_ENC_B, INPUT_PULLUP);
    
    int lastA = digitalRead(PIN_ENC_A);

    while(1) {
        // 1. Decodificador de Encoder por software sin librerías externas (Ultra-estable)
        int currentA = digitalRead(PIN_ENC_A);
        if (currentA != lastA) {
            int currentB = digitalRead(PIN_ENC_B);
            if (currentA == LOW) { // Flanco de bajada para evitar conteo doble
                if (currentB == HIGH) {
                    Mp3Event event = BTN_DW;
                    xQueueSend(eventQueue, &event, 0);
                } else {
                    Mp3Event event = BTN_UP;
                    xQueueSend(eventQueue, &event, 0);
                }
            }
            lastA = currentA;
        }

        // 2. Lectura anti-rebote de botones físicos
        if (millis() - lastButtonTime > 50) {
            bool stateEnter = digitalRead(PIN_BTN_ENTER);
            if (stateEnter == LOW && lastStateEnter == HIGH) {
                Mp3Event event = BTN_ENTER;
                xQueueSend(eventQueue, &event, 0);
                lastButtonTime = millis();
            }
            lastStateEnter = stateEnter;

            bool stateBack = digitalRead(PIN_BTN_BACK);
            if (stateBack == LOW && lastStateBack == HIGH) {
                Mp3Event event = BTN_BACK;
                xQueueSend(eventQueue, &event, 0);
                lastButtonTime = millis();
            }
            lastStateBack = stateBack;
        }

        // Muestreo rápido de 2 ms para capturar giros rápidos sin pérdida de pasos
        vTaskDelay(pdMS_TO_TICKS(2)); 
    }
}

// --- TAREA DE AUDIO Y HARDWARE I2S (Core 1) ---
void TaskAudio(void * pvParameters) {
    AudioCommand cmd;
    bool isPaused = false;
    unsigned long lastTickTime = 0;

    while(1) {
        // Guarda de seguridad si la SD no está disponible
        if (!sdDisponible) {
            if (audioCommandQueue != NULL && xQueueReceive(audioCommandQueue, &cmd, 0) == pdTRUE) {
                if (cmd.type == CMD_VOLUME && out != nullptr) {
                    out->SetGain((float)cmd.volume_level / 100.0);
                }
            }
            vTaskDelay(pdMS_TO_TICKS(100));
            continue; 
        }

        // Flujo de comandos normal
        if (audioCommandQueue != NULL && xQueueReceive(audioCommandQueue, &cmd, 0) == pdTRUE) { 
            switch(cmd.type) {
                case CMD_PLAY_FILE: {
                    if (mp3 != nullptr && mp3->isRunning()) mp3->stop();
                    if (file != nullptr) { file->close(); delete file; file = nullptr; }
                    if (id3 != nullptr) { delete id3; id3 = nullptr; }
                    
                    Serial.print("Intentando reproducir: ");
                    Serial.println(cmd.filepath);

                    file = new AudioFileSourceSD(cmd.filepath);
                    id3 = new AudioFileSourceID3(file); 
                    
                    if (mp3 != nullptr) {
                        mp3->begin(id3, out);
                    }

                    if (out != nullptr) {
                        out->SetGain((float)playerCtx.volume / 100.0);
                    }
                    isPaused = false;
                    
                    Mp3Event metaEvent = AUDIO_META_READY;
                    xQueueSend(eventQueue, &metaEvent, 0);
                    break;
                }
                case CMD_VOLUME:
                    if (out != nullptr) {
                        out->SetGain((float)cmd.volume_level / 100.0);
                    }
                    break;

                case CMD_PAUSE:
                    isPaused = true;
                    if (out != nullptr) out->stop();
                    break;

                case CMD_RESUME:
                    if (out != nullptr) out->begin();
                    isPaused = false;
                    break;

                case CMD_STOP:
                    if (mp3 != nullptr && mp3->isRunning()) mp3->stop();
                    isPaused = false;
                    break;
            }
        }

        // Procesamiento del decodificador de audio
        if (mp3 != nullptr && mp3->isRunning() && !isPaused) {
            if (!mp3->loop()) {
                mp3->stop();
                Mp3Event event = TRACK_FINISHED; 
                xQueueSend(eventQueue, &event, portMAX_DELAY);
            } else {
                if (millis() - lastTickTime >= 1000) {
                     lastTickTime = millis();
                     Mp3Event tickEvent = AUDIO_TIME_TICK;
                     xQueueSend(eventQueue, &tickEvent, 0);
                }
            }
        } else {
            vTaskDelay(pdMS_TO_TICKS(10)); 
        }
    }
}

// --- UTILIDADES DEL SISTEMA DE ARCHIVOS ---
void buildSongsDatabase() {
    if (!sdDisponible) return;
    Serial.println("Escaneando SD y generando SONGS.DAT...");

    File dbFile = SD.open("/SONGS.DAT", FILE_WRITE);
    if (!dbFile) {
        Serial.println("Error: No se pudo crear la base de datos.");
        return;
    }

    File root = SD.open("/");
    if (!root) {
        Serial.println("Error: No se pudo abrir el directorio raíz.");
        dbFile.close();
        return;
    }

    uint16_t albumIdCounter = 0; 
    scanDirectory(root, dbFile, albumIdCounter);

    dbFile.close();
    root.close();
    Serial.println("Escaneo finalizado.");
}

void scanDirectory(File dir, File &dbFile, uint16_t &currentAlbumId) {
    while (true) {
        File entry = dir.openNextFile();
        if (!entry) {
            break;
        }

        if (entry.isDirectory()) {
            currentAlbumId++;
            scanDirectory(entry, dbFile, currentAlbumId);
        } else {
            String fileName = entry.name();
            fileName.toLowerCase();

            if (fileName.endsWith(".mp3")) {
                SongRecord song;
                memset(&song, 0, sizeof(SongRecord));

                song.album_id = currentAlbumId;
                strncpy(song.title, entry.name(), sizeof(song.title) - 1);
                strncpy(song.filepath, entry.path(), sizeof(song.filepath) - 1);

                dbFile.write((uint8_t*)&song, sizeof(SongRecord));
                Serial.print("Base de Datos -> Agregado: ");
                Serial.println(song.title);
            }
        }
        entry.close(); 
    }
}

bool getSongByIndex(uint32_t index, SongRecord &outputSong) {
    if (!sdDisponible) return false;
    File fileObj = SD.open("/SONGS.DAT", FILE_READ);
    if (!fileObj) return false;
    
    uint32_t offset = index * sizeof(SongRecord);
    if (offset >= fileObj.size()) {
        fileObj.close();
        return false; 
    }
    
    fileObj.seek(offset);
    fileObj.read((uint8_t*)&outputSong, sizeof(SongRecord));
    fileObj.close();
    return true;
}