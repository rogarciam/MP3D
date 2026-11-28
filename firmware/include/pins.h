// pins.h — Única fuente de verdad de los pines del MP3D.
// Origen: PCB mp3d_pcb/mp3d.kicad_pcb, comprobada contra los Gerber
// fabricados (Produccion_V1, 18-jul-2026). Si no coincide con la PCB, manda la PCB.
// El ESP32 está soldado: NO cambiar un pin sin cambiar la placa.
#pragma once

// --- Tarjeta microSD (bus SPI propio -> periférico HSPI/SPI3) ---
#define PIN_SD_SCK    18
#define PIN_SD_MISO   17
#define PIN_SD_MOSI   13
#define PIN_SD_CS      5

// --- Pantalla ST7789 (bus SPI propio -> periférico FSPI/SPI2, sin MISO) ---
// TFT_eSPI no lee este archivo: sus pines van como -D en platformio.ini.
// src/pin_check.cpp comprueba en compilación que ambos coinciden.
#define PIN_TFT_SCLK  12
#define PIN_TFT_MOSI  11
#define PIN_TFT_CS    10
#define PIN_TFT_DC     9
#define PIN_TFT_RST    4
#define PIN_TFT_BL     3   // retroiluminación (PWM). Ojo: GPIO3 es pin de strapping

// --- DAC PCM5102A por I2S ---
#define PIN_I2S_BCK   14
#define PIN_I2S_LRCK  15
#define PIN_I2S_DOUT  16

// --- Entrada (todos activos a nivel bajo, sin pull-up externo: usar INPUT_PULLUP) ---
#define PIN_ENC_A     21   // red CEA en la PCB
#define PIN_ENC_B     47   // red CEB en la PCB
#define PIN_BTN_ENTER  1
#define PIN_BTN_BACK   2
#define PIN_BTN_OPTIONS 6  // pulsador del encoder. NO soldado todavía: no usar

// --- Batería ---
// Divisor R1/R2 100k/100k sobre la salida del TP4056 -> el pin ve V_bat / 2.
// NO soldado todavía: el pin está al aire y la lectura no vale nada.
#define PIN_BAT_ADC    7   // ADC1_CH6
#define BAT_DIVIDER    2.0f
#define HAS_BAT_DIVIDER 0  // poner a 1 cuando se suelden R1 y R2
