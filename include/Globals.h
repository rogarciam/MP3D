#ifndef GLOBALS_H
#define GLOBALS_H

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <FS.h>
#include <SD.h>
#include <SPI.h>
#include "Mp3States.h"

// Configuración de Pines del Sistema
#define SD_SCK  18
#define SD_MISO 17
#define SD_MOSI 13
#define SD_CS   5

#define PIN_ENC_A 47
#define PIN_ENC_B 21
#define PIN_BTN_ENTER 1
#define PIN_BTN_BACK 2

// Instancia única del bus SPI de la SD
extern SPIClass spiSD;

// Colas de FreeRTOS
extern QueueHandle_t audioCommandQueue;
extern QueueHandle_t eventQueue;

// Estado del almacenamiento
extern bool sdDisponible;

// Instancia única del Contexto de Reproducción
extern Mp3Context playerCtx;

// Instancia global de pantalla TFT
extern TFT_eSPI tft;

#endif // GLOBALS_H