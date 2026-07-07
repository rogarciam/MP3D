// src/main.cpp
#include <Arduino.h>
#include "Mp3States.h"
#include <TFT_eSPI.h>
#include "AudioFileSourceSD.h"
#include "AudioFileSourceID3.h"
#include "AudioGeneratorMP3.h"
#include "AudioOutputI2S.h"

// Definición e inicialización de variables globales
QueueHandle_t audioCommandQueue = NULL;
QueueHandle_t eventQueue = NULL;
TFT_eSPI tft = TFT_eSPI();
bool sdConnected = false;
SPIClass spiSD(FSPI);

// Variables globales para FSM de Encoder (Cuadratura en ISR)
volatile uint8_t enc_state = 0;
volatile int8_t enc_count = 0;

// Tabla de transición para rebotes (Filtro por Software Ultra-Rápido)
const int8_t enc_table[16] = {
    0,  1, -1,  0,
   -1,  0,  0,  1,
    1,  0,  0, -1,
    0, -1,  1,  0
};

// ISR del Encoder
void IRAM_ATTR encoderISR() {
    uint8_t a = digitalRead(PIN_ENC_A);
    uint8_t b = digitalRead(PIN_ENC_B);
    
    // Calcula estado actual e indexa a la tabla de transición
    uint8_t current = (a << 1) | b;
    uint8_t combined = ((enc_state & 0x03) << 2) | current;
    enc_state = current;
    
    int8_t movement = enc_table[combined & 0x0F];
    
    if (movement != 0) {
        enc_count += movement;
        
        // Un salto completo de encoder mecánico suele requerir 4 transiciones.
        // Esto actúa como un poderoso debouncer integrado.
        if (enc_count >= 4) {
            Mp3Event event = BTN_DW; // Equivalente a EVENT_ENCODER_DOWN en tu FSM actual
            BaseType_t xHigherPriorityTaskWoken = pdFALSE;
            xQueueSendFromISR(eventQueue, &event, &xHigherPriorityTaskWoken);
            enc_count = 0;
            if (xHigherPriorityTaskWoken) portYIELD_FROM_ISR();
        } 
        else if (enc_count <= -4) {
            Mp3Event event = BTN_UP; // Equivalente a EVENT_ENCODER_UP en tu FSM actual
            BaseType_t xHigherPriorityTaskWoken = pdFALSE;
            xQueueSendFromISR(eventQueue, &event, &xHigherPriorityTaskWoken);
            enc_count = 0;
            if (xHigherPriorityTaskWoken) portYIELD_FROM_ISR();
        }
    }
}


int lastEncoderCount = 0;

AudioGeneratorMP3 *mp3 = nullptr;
AudioFileSourceSD *file = nullptr;
AudioOutputI2S *out = nullptr;
AudioFileSourceID3 *id3 = nullptr;

unsigned long lastTick = 0;

void setup() {
  Serial.begin(115200);
  
  uint32_t startTime = millis();
  while (!Serial && millis() < 3000) { ; }

  Serial.println("\n--- Iniciando Hardware ---");

  // --- CONFIGURACIÓN DE PANTALLA Y BACKLIGHT (LEDC) ---
  #if ESP_ARDUINO_VERSION_MAJOR >= 3
      ledcAttach(PIN_TFT_BL, 5000, 8); // Pin, 5KHz, 8 bits
  #else
      ledcSetup(0, 5000, 8); // Canal 0, 5KHz, 8 bits
      ledcAttachPin(PIN_TFT_BL, 0);
  #endif
  setHardwareBrightness(100); // 100% por defecto al encender
  
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  // --- CONFIGURACIÓN DE PINES E INTERRUPCIONES ---
  pinMode(PIN_BTN_ENTER, INPUT_PULLUP);
  pinMode(PIN_BTN_BACK, INPUT_PULLUP);

  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP);
  
  // Attach Interrupts al ESP32
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(PIN_ENC_B), encoderISR, CHANGE);

  xTaskCreatePinnedToCore(TaskInputs, "INPUTS_TASK", 2048, NULL, 1, NULL, 0);
  Serial.println("Sistema iniciado. Escuchando Hardware mediante ISR...");

  audioCommandQueue = xQueueCreate(5, sizeof(AudioCommand));
  eventQueue = xQueueCreate(10, sizeof(Mp3Event));

  // Inicialización de la Tarjeta SD...
  spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS, spiSD)) { 
      Serial.println("Error: Tarjeta SD no encontrada.");
      sdConnected = false;
  } else {
      Serial.println("SD Iniciada con éxito.");
      sdConnected = true;
      buildSongsDatabase();
  }

  out = new AudioOutputI2S();
  out->SetPinout(14, 15, 16); 
  mp3 = new AudioGeneratorMP3();
  
  xTaskCreatePinnedToCore(TaskUI, "UI_TASK", 8192, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(TaskAudio, "AUDIO_TASK", 8192, NULL, 2, NULL, 1);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000)); 
}

void TaskUI(void * pvParameters) {
  Mp3Context ctx = {};
  
  ctx.dark_mode = true;
  ctx.currentListSize = 5;
  ctx.selectedIndex = 0;
  ctx.porcentajeBat = 20;
  ctx.stateChange = true;
  ctx.volume = 50;
  ctx.playingIndex = 9999; // Prevenir estado incoherente al arrancar

  // Comportamiento según el estado de la SD
  if (sdConnected) {
      ctx.currentState = MAIN_MENU;
      File f = SD.open("/SONGS.DAT", FILE_READ);
      if (f) {
          ctx.totalSongs = (f.size() / sizeof(SongRecord));
          f.close();
      } else {
          ctx.totalSongs = 0;
      }
  } else {
      ctx.currentState = SD_MISSING;
      ctx.totalSongs = 0;
  }

  Mp3Event incomingEvent;
  actualizarPantalla(&ctx);

  while(1){
    if (xQueueReceive(eventQueue, &incomingEvent, portMAX_DELAY) == pdTRUE){
      
      // Lógica general de eventos del sistema de audio
      if (incomingEvent == AUDIO_TIME_TICK) {
          if (ctx.isPlaying) {
              ctx.elapsedSecs++;
              if (ctx.currentState == PLAYER_SCREEN) ctx.stateChange = true;
          }
      } 
      else if (incomingEvent == TRACK_FINISHED) {
          if (ctx.playMode == M_NORMAL) {
              ctx.playingIndex++;
              if (ctx.playingIndex >= ctx.playingListSize) ctx.playingIndex = 0; 
          } else if (ctx.playMode == M_SHUFFLE) {
              if (ctx.playingListSize > 0) {
                  ctx.playingIndex = random(0, ctx.playingListSize);
              }
          }
          
          SongRecord nextSong;
          if (getSongByIndex(ctx.playingIndex, nextSong)) {
              AudioCommand orden;
              orden.type = CMD_PLAY_FILE;
              strncpy(orden.filepath, nextSong.filepath, sizeof(orden.filepath));
              xQueueSend(audioCommandQueue, &orden, portMAX_DELAY);
              
              strncpy(ctx.currentSongName, nextSong.title, sizeof(ctx.currentSongName));
              ctx.elapsedSecs = 0;
              ctx.isPlaying = true;
              if (ctx.currentState == PLAYER_SCREEN) ctx.stateChange = true;
          }
      }

      // Máquina de Estados
      switch(ctx.currentState){
        case MAIN_MENU:
          handleMainMenu(&ctx, incomingEvent);
          break;
        case LIST_ALBUMS:
          break;
        case LIST_SONGS:
          handleListSongs(&ctx, incomingEvent);
          break;
        case PLAYER_SCREEN:
          handlePlayer(&ctx, incomingEvent);
          break;
        case SETTINGS:
          handleSettings(&ctx, incomingEvent);
          break;
        case E_BRIGHT:
          handleBrillo(&ctx, incomingEvent);
          break;
        case SD_MISSING:
          handleSdMissing(&ctx, incomingEvent);
          break;
        default:
          break;
      }
      actualizarPantalla(&ctx);
      Serial.printf("Evento procesado. Indice: %d\n", ctx.selectedIndex);
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void buildSongsDatabase() {
    Serial.println("Escaneando directorios en busca de MP3...");
    File dbFile = SD.open("/SONGS.DAT", FILE_WRITE);
    if (!dbFile) {
        Serial.println("Error al intentar escribir SONGS.DAT.");
        return;
    }

    File root = SD.open("/");
    if (!root) {
        Serial.println("Error abriendo la raíz del volumen.");
        dbFile.close();
        return;
    }

    uint16_t albumIdCounter = 0; 
    scanDirectory(root, dbFile, albumIdCounter);

    dbFile.close();
    root.close();
    Serial.println("Base de datos generada.");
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
                Serial.print("Indexado: ");
                Serial.println(song.title);
            }
        }
        entry.close(); 
    }
}

bool getSongByIndex(uint32_t index, SongRecord &outputSong) {
    File file = SD.open("/SONGS.DAT", FILE_READ);
    if (!file) return false;
    uint32_t offset = index * sizeof(SongRecord);
    
    if (offset >= file.size()) {
        file.close();
        return false; 
    }
    file.seek(offset);
    file.read((uint8_t*)&outputSong, sizeof(SongRecord));
    file.close();
    return true;
}

void TaskInputs(void *pvParameters) {
  bool lastStateEnter = HIGH;
  bool lastStateBack = HIGH;

  while(1) {
    // Lectura Enter
    bool stateEnter = digitalRead(PIN_BTN_ENTER);
    if (stateEnter == LOW && lastStateEnter == HIGH) {
      Mp3Event event = BTN_ENTER;
      xQueueSend(eventQueue, &event, portMAX_DELAY);
      vTaskDelay(pdMS_TO_TICKS(50)); // Debounce
    }
    lastStateEnter = stateEnter;

    // Lectura Back
    bool stateBack = digitalRead(PIN_BTN_BACK);
    if (stateBack == LOW && lastStateBack == HIGH) {
      Mp3Event event = BTN_BACK;
      xQueueSend(eventQueue, &event, portMAX_DELAY);
      vTaskDelay(pdMS_TO_TICKS(50)); // Debounce
    }
    lastStateBack = stateBack;

    vTaskDelay(pdMS_TO_TICKS(20)); // Polling holgado, el encoder ya no sufre retrasos
  }
}

void TaskAudio(void * pvParameters) {
    AudioCommand cmd;
    bool isPaused = false;
    unsigned long lastTickTime = 0;

    while(1) {
        if (xQueueReceive(audioCommandQueue, &cmd, 0) == pdTRUE) { 
            switch(cmd.type) {
                case CMD_PLAY_FILE:{
                    if (mp3->isRunning()) mp3->stop();
                    if (file) { file->close(); delete file; }
                    if (id3) { delete id3; }
                    
                    Serial.print("Reproduciendo: ");
                    Serial.println(cmd.filepath);

                    file = new AudioFileSourceSD(cmd.filepath);
                    id3 = new AudioFileSourceID3(file); 
                    mp3->begin(id3, out);

                    if (out != nullptr) out->SetGain(0.8);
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
                    if (out != nullptr) {
                        out->stop(); 
                    }
                    break;

                case CMD_RESUME:
                    if (out != nullptr) {
                        out->begin(); 
                    }
                    isPaused = false;
                    break;

                case CMD_STOP:
                    if (mp3->isRunning()) mp3->stop();
                    isPaused = false;
                    break;
            }
        }

        if (mp3->isRunning() && !isPaused) {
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

// Helper para Brillo Físico mediante PWM (LEDC)
void setHardwareBrightness(uint8_t percentage) {
    if (percentage > 100) percentage = 100;
    
    // Mapeamos 0-100% a 0-255 (resolución de 8-bits)
    uint32_t duty = (percentage * 255) / 100;
    
    // Compatibilidad Dual para versiones de Core Arduino-ESP32
    #if ESP_ARDUINO_VERSION_MAJOR >= 3
        ledcWrite(PIN_TFT_BL, duty); 
    #else
        ledcWrite(0, duty); // Canal 0
    #endif
}