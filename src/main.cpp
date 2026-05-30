#include <Arduino.h>
//Mp3_principal.ino
#include "Mp3States.h"
#include <ESP32Encoder.h>
#include <TFT_eSPI.h>
#include "AudioFileSourceSD.h"//ia
#include "AudioFileSourceID3.h"
#include "AudioGeneratorMP3.h"
#include "AudioOutputI2S.h"//ia

#define SD_SCK  18
#define SD_MISO 17
#define SD_MOSI 13
#define SD_CS   5

#define PIN_ENC_A 47
#define PIN_ENC_B 21
#define PIN_BTN_ENTER 1
#define PIN_BTN_BACK 2

QueueHandle_t audioCommandQueue;

ESP32Encoder encoder;
int lastEncoderCount = 0;

SPIClass spiSD(FSPI);

AudioGeneratorMP3 *mp3;//ia
AudioFileSourceSD *file;
AudioOutputI2S *out;
AudioFileSourceID3 *id3;//ia

QueueHandle_t eventQueue;
TFT_eSPI tft = TFT_eSPI();

void TaskUI(void * pvParameters);

unsigned long lastTick = 0;

void setup() {
  // 1. Iniciar Serial INMEDIATAMENTE
  Serial.begin(115200);
  
  // 2. Esperar a que el puerto esté listo (Crucial para USB nativo)
  // Esto da tiempo al PC para reconocer el dispositivo
  uint32_t startTime = millis();
  while (!Serial && millis() < 3000) {
    ; // Espera máximo 3 segundos
  }

  Serial.println("\n--- Iniciando Hardware ---");

  // 3. Luego la pantalla
  tft.init();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);
  // 1. Configurar botones físicos con Pull-Up interno
  pinMode(PIN_BTN_ENTER, INPUT_PULLUP);
  pinMode(PIN_BTN_BACK, INPUT_PULLUP);

  // 2. Configurar el Encoder usando el hardware ultra-eficiente (PCNT)
  pinMode(PIN_ENC_A, INPUT_PULLUP);
  pinMode(PIN_ENC_B, INPUT_PULLUP); // Activa pull-ups internos
  encoder.setFilter(1023);
  encoder.attachSingleEdge(PIN_ENC_A, PIN_ENC_B);   // Conecta pines
  encoder.setCount(0);                             // Inicializa a 0

  // 3. Crear la tarea de lectura (Core 0 o 1, al ser tan ligera da igual)
  xTaskCreatePinnedToCore(TaskInputs, "INPUTS_TASK", 2048, NULL, 1, NULL, 0);
  Serial.println("Sistema iniciado. Escuchando Encoder y Botones físicos...");
  audioCommandQueue = xQueueCreate(5, sizeof(AudioCommand));

  spiSD.begin(SD_SCK, SD_MISO, SD_MOSI, SD_CS);
  if (!SD.begin(SD_CS, spiSD)) { 
      Serial.println("Error: Tarjeta SD no encontrada.");
      tft.drawString("Error SD", 10, 10, 2);
  } else {
      Serial.println("SD Iniciada. Comprobando base de datos...");
      // Llamamos a la función que crea el SONGS.DAT
      buildSongsDatabase();
  }
  out = new AudioOutputI2S();
  out->SetPinout(14, 15, 16); // BCLK, LRCK, DIN (ajusta pines a tu esquema real)
  mp3 = new AudioGeneratorMP3();
  eventQueue = xQueueCreate(10, sizeof(Mp3Event));
  
  // Aumentamos un poco el stack por si acaso la estructura 'ctx' es pesada
  xTaskCreatePinnedToCore(TaskUI, "UI_TASK", 8192, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(TaskAudio, "AUDIO_TASK", 8192, NULL, 2, NULL, 1);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000)); 
}

void TaskUI(void * pvParameters) {
  Mp3Context ctx = {};
  
  ctx.currentState  = MAIN_MENU;
  ctx.dark_mode=true;
  ctx.currentListSize= 5;
  ctx.selectedIndex = 0;
  ctx.porcentajeBat=20;
  ctx.stateChange=true;
  ctx.volume = 50;
  File f = SD.open("/SONGS.DAT", FILE_READ);
  if (f) {
      ctx.totalSongs = (f.size() / sizeof(SongRecord));
      f.close();
  } else {
      ctx.totalSongs = 0;
  }
  Mp3Event incomingEvent;
  actualizarPantalla(&ctx);
  while(1){
    if (xQueueReceive(eventQueue, &incomingEvent, portMAX_DELAY) == pdTRUE){
      // --- LÓGICA DE EVENTOS DE SISTEMA (INDEPENDIENTE DEL MENÚ) ---
    if (incomingEvent == AUDIO_TIME_TICK) {
        if (ctx.isPlaying) {
            ctx.elapsedSecs++;
            // Solo redibujamos la pantalla si estamos mirando el reproductor
            if (ctx.currentState == PLAYER_SCREEN) ctx.stateChange = true;
        }
    } 
    else if (incomingEvent == TRACK_FINISHED) {
        // MAGIA TIPO SPOTIFY: Decidir la siguiente canción
        if (ctx.playMode == M_NORMAL) {
            ctx.playingIndex++;
            if (ctx.playingIndex >= ctx.playingListSize) ctx.playingIndex = 0; // Volver al inicio
        } else if (ctx.playMode == M_SHUFFLE) {
            ctx.playingIndex = random(0, ctx.playingListSize); // Aleatorio básico por ahora
        }
        
        // Vamos a SONGS.DAT a por la nueva canción
        SongRecord nextSong;
        if (getSongByIndex(ctx.playingIndex, nextSong)) {
            // Damos la orden de reproducir al núcleo de Audio
            AudioCommand orden;
            orden.type = CMD_PLAY_FILE;
            strncpy(orden.filepath, nextSong.filepath, sizeof(orden.filepath));
            xQueueSend(audioCommandQueue, &orden, portMAX_DELAY);
            
            // Actualizamos los datos para que cuando entres al reproductor se vean bien
            strncpy(ctx.currentSongName, nextSong.title, sizeof(ctx.currentSongName));
            ctx.elapsedSecs = 0;
            ctx.isPlaying = true;
            if (ctx.currentState == PLAYER_SCREEN) ctx.stateChange = true;
        }
    }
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

      }
      actualizarPantalla(&ctx);
      Serial.printf("Evento recibido. Indice actual: %d\n", ctx.selectedIndex);
    }
    // 2. Aquí va tu Máquina de Estados (el switch/case)
    // 3. Esperar eventos y actuar
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void buildSongsDatabase() {
    Serial.println("Iniciando el escaneo de la tarjeta SD...");

    // Paso 1: Abrimos (o creamos) el archivo SONGS.DAT
    // FILE_WRITE hace que si el archivo ya existe, lo borre y empiece de cero.
    File dbFile = SD.open("/SONGS.DAT", FILE_WRITE);
    if (!dbFile) {
        Serial.println("Error: No se pudo crear SONGS.DAT. Revisa la SD.");
        return;
    }

    // Paso 2: Abrimos la "puerta principal" de la SD (la raíz)
    File root = SD.open("/");
    if (!root) {
        Serial.println("Error: No se pudo abrir la raíz de la SD.");
        dbFile.close();
        return;
    }

    // Empezamos con el álbum 0 (canciones sueltas en la raíz)
    uint16_t albumIdCounter = 0; 

    // Paso 3: Mandamos a nuestro ayudante a escanear
    scanDirectory(root, dbFile, albumIdCounter);

    // Paso 4: ¡Terminamos! Cerramos los archivos para guardar los cambios.
    dbFile.close();
    root.close();
    Serial.println("¡Escaneo terminado! SONGS.DAT creado con éxito.");
}

void scanDirectory(File dir, File &dbFile, uint16_t &currentAlbumId) {
    while (true) {
        // Pedimos el siguiente elemento en la carpeta actual
        File entry = dir.openNextFile();
        
        // Si 'entry' está vacío, significa que ya no hay más archivos aquí. Rompemos el bucle.
        if (!entry) {
            break;
        }

        // Preguntamos: ¿Esto que tengo en la mano es una carpeta?
        if (entry.isDirectory()) {
            // Es una carpeta (un nuevo álbum). Aumentamos el número de álbum.
            currentAlbumId++;
            
            // MAGIA: La función se llama a sí misma para entrar en esa nueva carpeta
            scanDirectory(entry, dbFile, currentAlbumId);
            
        } else {
            // No es carpeta, es un archivo. Veamos si es un MP3.
            String fileName = entry.name();
            fileName.toLowerCase(); // Lo pasamos a minúsculas para comparar fácil

            if (fileName.endsWith(".mp3")) {
                // ¡Es una canción! Preparamos una página en blanco de nuestro struct
                SongRecord song;
                memset(&song, 0, sizeof(SongRecord)); // Llenamos de ceros para limpiar basura de la RAM

                // Rellenamos los datos
                song.album_id = currentAlbumId;
                
                // Por ahora, usamos el nombre del archivo como título.
                // strncpy copia el texto y se asegura de no pasarse de los 60 caracteres.
                strncpy(song.title, entry.name(), sizeof(song.title) - 1);
                
                // Guardamos la ruta (ej: "/Rock/cancion.mp3") para poder reproducirla luego
                strncpy(song.filepath, entry.path(), sizeof(song.filepath) - 1);

                // Escribimos este bloque de 256 bytes directamente en nuestro archivo SONGS.DAT
                dbFile.write((uint8_t*)&song, sizeof(SongRecord));
                
                // Imprimimos en el monitor serie para ver qué está haciendo
                Serial.print("Añadida al índice: ");
                Serial.println(song.title);
            }
        }
        
        // MUY IMPORTANTE: Cerramos el archivo que acabamos de mirar para liberar RAM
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
    // Saltamos instantáneamente a esa posición y leemos los 256 bytes
    file.seek(offset);
    file.read((uint8_t*)&outputSong, sizeof(SongRecord));
    
    file.close();
    return true;
}

void TaskInputs(void *pvParameters) {
  // Variables para controlar los rebotes de los botones físicos
  bool lastStateEnter = HIGH;
  bool lastStateBack = HIGH;

  while(1) {
    // ---------------------------------------------------------
    // 1. LEER ENCODER (Coste de CPU casi nulo gracias al PCNT)
    // ---------------------------------------------------------
    int currentCount = encoder.getCount();
    
    // Si ha girado hacia un lado (ej: Derecha / Abajo)
    if (currentCount > lastEncoderCount) {
      Mp3Event event = BTN_DW; 
      xQueueSend(eventQueue, &event, portMAX_DELAY); // Enviamos evento a la interfaz
      lastEncoderCount = currentCount;
    } 
    // Si ha girado hacia el otro (ej: Izquierda / Arriba)
    else if (currentCount < lastEncoderCount) {
      Mp3Event event = BTN_UP;
      xQueueSend(eventQueue, &event, portMAX_DELAY);
      lastEncoderCount = currentCount;
    }

    // ---------------------------------------------------------
    // 2. LEER BOTONES FÍSICOS (Con anti-rebote súper básico)
    // ---------------------------------------------------------
    bool stateEnter = digitalRead(PIN_BTN_ENTER);
    // Si detectamos que ha pasado de HIGH (sin pulsar) a LOW (pulsado)
    if (stateEnter == LOW && lastStateEnter == HIGH) {
      Mp3Event event = BTN_ENTER;
      xQueueSend(eventQueue, &event, portMAX_DELAY);
      vTaskDelay(pdMS_TO_TICKS(50)); // Pausa de 50ms para evitar falsos dobles clicks
    }
    lastStateEnter = stateEnter;

    bool stateBack = digitalRead(PIN_BTN_BACK);
    if (stateBack == LOW && lastStateBack == HIGH) {
      Mp3Event event = BTN_BACK;
      xQueueSend(eventQueue, &event, portMAX_DELAY);
      vTaskDelay(pdMS_TO_TICKS(50)); 
    }
    lastStateBack = stateBack;

    // ---------------------------------------------------------
    // EL TRUCO DE LA EFICIENCIA: Dormir la tarea
    // ---------------------------------------------------------
    // En lugar de estar preguntando millones de veces por segundo, 
    // dormimos esta tarea 10 milisegundos. Para un humano es instantáneo,
    // pero para el ESP32 supone estar "descansando" el 99% del tiempo.
    vTaskDelay(pdMS_TO_TICKS(10)); 
  }
}

void TaskAudio(void * pvParameters) {
    AudioCommand cmd;
    bool isPaused = false;
    unsigned long lastTickTime = 0;

    while(1) {
        // 1. LEER EL BUZÓN DE ÓRDENES SIN BLOQUEARSE
        if (xQueueReceive(audioCommandQueue, &cmd, 0) == pdTRUE) { 
            switch(cmd.type) {
                case CMD_PLAY_FILE:{
                    if (mp3->isRunning()) mp3->stop();
                    if (file) { file->close(); delete file; }
                    if (id3) { delete id3; }
                    
                    // 1. IMPRIMIMOS LA RUTA PARA VERLA EN EL PC
                    Serial.print("Intentando reproducir: ");
                    Serial.println(cmd.filepath);

                    file = new AudioFileSourceSD(cmd.filepath);
                    id3 = new AudioFileSourceID3(file); 
                    mp3->begin(id3, out);

                    if (out != nullptr) out->SetGain(0.8);

                    isPaused = false;
                    
                    // Avisar de que el ID3 está listo
                    Mp3Event metaEvent = AUDIO_META_READY;
                    xQueueSend(eventQueue, &metaEvent, 0);
                    break;
                }
                case CMD_VOLUME:
                    // SetGain usa un valor de 0.0 a 1.0 (o un poco más si quieres amplificar)
                    // Dividimos nuestro volumen (0-100) entre 100.0
                    if (out != nullptr) {
                        out->SetGain((float)cmd.volume_level / 100.0);
                    }
                    break;

                case CMD_PAUSE:
                    isPaused = true;
                    if (out != nullptr) {
                        out->stop(); // ¡Corta el grifo del I2S! Adiós al ruido en bucle.
                    }
                    break;

                case CMD_RESUME:
                    if (out != nullptr) {
                        out->begin(); // Vuelve a encender el I2S con los mismos pines
                    }
                    isPaused = false;
                    break;

                case CMD_STOP:
                    if (mp3->isRunning()) mp3->stop();
                    isPaused = false;
                    break;
            }
        }

        // 2. DECODIFICAR MÚSICA SI NO ESTÁ PAUSADO
        if (mp3->isRunning() && !isPaused) {
            if (!mp3->loop()) {
                mp3->stop();
                // LA CANCIÓN ACABÓ: Avisamos al cerebro (TaskUI)
                Mp3Event event = TRACK_FINISHED; 
                xQueueSend(eventQueue, &event, portMAX_DELAY);
            } else {
                // RELOJ INTERNO: Avisar cada 1 segundo exacto
                if (millis() - lastTickTime >= 1000) {
                     lastTickTime = millis();
                     Mp3Event tickEvent = AUDIO_TIME_TICK;
                     xQueueSend(eventQueue, &tickEvent, 0);
                }
            }
        } else {
            // Dormir para no recalentar el ESP32
            vTaskDelay(pdMS_TO_TICKS(10)); 
        }
    }
}
