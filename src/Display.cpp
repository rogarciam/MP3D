// src/Display.cpp
#include <TFT_eSPI.h>
#include "Mp3States.h"
#include <SPI.h>

// Definición de Colores globales
uint16_t colorFondo   = TFT_BLACK;
uint16_t colorTexto   = TFT_WHITE; 
uint16_t colorNoSel   = TFT_LIGHTGREY; 
uint16_t colorSel     = TFT_BLUE;

void dibujarHeader(const char* titulo, const Mp3Context *ctx) {
    tft.setTextSize(1);
    tft.setTextFont(2);

    tft.fillRect(0, 0, 320, 35, colorFondo); 
    tft.drawLine(0, 35, 320, 35, TFT_DARKGREY); 

    int iconX = 10;
    int iconY = 10;
    
    if (ctx->playingIndex != 9999 && ctx->playingIndex != -1) {
        if (ctx->isPlaying) {
            tft.fillTriangle(iconX, iconY, iconX, iconY + 14, iconX + 12, iconY + 7, TFT_GREEN);
        } else {
            tft.fillRect(iconX, iconY, 4, 14, TFT_ORANGE);
            tft.fillRect(iconX + 8, iconY, 4, 14, TFT_ORANGE);
        }
    }

    tft.setTextColor(colorTexto, colorFondo);
    tft.drawString(titulo, 35, 10, 2);

    tft.setCursor(270, 10);
    tft.printf("%d%%", ctx->porcentajeBat);
}

void actualizarPantalla(Mp3Context *ctx) {
  if(ctx->stateChange) {  
      tft.fillScreen(colorFondo);
      switch(ctx->currentState){
          case MAIN_MENU: dibujarHeader("MENU PRINCIPAL", ctx); break;
          case LIST_ALBUMS: dibujarHeader("ALBUMES", ctx); break;
          case LIST_SONGS: dibujarHeader("CANCIONES", ctx); break;
          case PLAYER_SCREEN: dibujarHeader("REPRODUCTOR", ctx); break;
          case SETTINGS: dibujarHeader("AJUSTES", ctx); break;
          case SD_MISSING: dibujarHeader("ERROR HARDWARE", ctx); break;
          default: break;
      }
  } 

  switch (ctx->currentState) {
      case MAIN_MENU: dibujarMenuPrincipal(ctx); break;
      case PLAYER_SCREEN: drawPlayerScreen(ctx); break;
      case SETTINGS: dibujarSettings(ctx); break;
      case E_BRIGHT: dibujarBrillo(ctx); break;
      case LIST_SONGS: dibujarCanciones(ctx); break;
      case SD_MISSING: dibujarSdMissing(ctx); break;
      default: break;
  }

  if(ctx->stateChange) {
      ctx->stateChange = false;
  }
}

void dibujarBrillo(const Mp3Context *ctx){
    int x_offset = 60;
    int y_offset = 90;
    static int lastBrillo = -1;

    // Reseteamos el renderizador si acabamos de entrar a esta pantalla
    if (ctx->stateChange) {
        lastBrillo = -1;
    }

    if (lastBrillo == ctx->brillo) {
        return;
    }

    // 1. Renderizado Estático (Fondo principal, ejecuta SOLO al entrar)
    if (lastBrillo == -1) {
        tft.fillRect(x_offset, y_offset, 200, 100, TFT_LIGHTGREY);
        tft.fillRect(x_offset, y_offset, 200, 24, TFT_BLUE);
        tft.drawRect(x_offset, y_offset, 200, 100, TFT_GREEN);
        
        tft.setTextColor(TFT_WHITE, TFT_BLUE);
        tft.drawString("Brillo", x_offset + 5, y_offset + 4, 2);
    }

    // 2. Renderizado Dinámico: Slider de Brillo
    tft.fillRect(x_offset + 50, y_offset + 40, 100, 20, TFT_LIGHTGREY);
    tft.fillRect(x_offset + 50, y_offset + 40, ctx->brillo, 20, TFT_RED);
    tft.drawRect(x_offset + 50, y_offset + 40, 100, 20, TFT_BLACK);

    // 3. CORRECCIÓN BUG 2: Limpiado de residuos y repintado de texto
    // Dibujamos un parche gris exacto donde va el texto numérico (ancho 60px es suficiente)
    tft.fillRect(x_offset + 70, y_offset + 70, 60, 20, TFT_LIGHTGREY);

    tft.setTextColor(TFT_BLACK, TFT_LIGHTGREY);
    tft.setTextDatum(TC_DATUM); // Alineación centro superior
    
    char buf[8];
    // %3d fuerza espacios en blanco a la izquierda ("  5", " 50", "100")
    snprintf(buf, sizeof(buf), "%3d%%", ctx->brillo);
    tft.drawString(buf, x_offset + 100, y_offset + 70, 2);
    
    tft.setTextDatum(TL_DATUM); // Restaurar datum a Top-Left por defecto

    lastBrillo = ctx->brillo;
}

void dibujarSettings(const Mp3Context *ctx){
  static int lastSelectedIndex = -1;

  if (ctx->stateChange) {
      lastSelectedIndex = -1;
  }

  if (lastSelectedIndex == ctx->selectedIndex) {
      return;
  }

  const char* opciones[] = {"BRILLO", "MODO OSCURO", "MATRIX"};
  int x = 20;
  int y_inicial = 52;
  int separacion = 40;
  int x_widget = 280;

  tft.setTextSize(1); 

  for (int i = 0; i < 3; i++) {
      int y_pos = y_inicial + (i * separacion);

      if (i == ctx->selectedIndex) {
          tft.fillRect(10, y_pos - 5, 300, 30, colorSel);
          tft.setTextColor(colorTexto, colorSel);
      } else {
          tft.fillRect(10, y_pos - 5, 300, 30, colorFondo);
          tft.setTextColor(colorNoSel, colorFondo);
      }

      tft.drawString(opciones[i], x, y_pos, 2);

      switch(i){
          case 0:  
              tft.setTextDatum(TR_DATUM);
              tft.drawNumber(ctx->brillo, x_widget, y_pos, 2); 
              tft.setTextDatum(TL_DATUM);
              break;
          case 1:
              tft.drawRect(x_widget, y_pos, 16, 16, colorTexto);
              break;
          case 2:  
              tft.setTextDatum(TR_DATUM);
              tft.drawNumber(ctx->volumen, x_widget, y_pos, 2); 
              tft.setTextDatum(TL_DATUM);
              break;
      }
  }
  
  lastSelectedIndex = ctx->selectedIndex;
}

void dibujarMenuPrincipal(const Mp3Context *ctx) {
  static int lastSelectedIndex = -1;

  if (ctx->stateChange) {
      lastSelectedIndex = -1;
  }

  if (lastSelectedIndex == ctx->selectedIndex) {
      return;
  }

  const char* opciones[] = {"SONANDO AHORA", "CANCIONES", "ALBUMES", "ALEATORIO", "AJUSTES"};
  int x = 20;
  int y_inicial = 52;
  int separacion = 40;

  tft.setTextSize(1); 

  for (int i = 0; i < 5; i++) {
      int y_pos = y_inicial + (i * separacion);

      if (i == ctx->selectedIndex) {
          tft.fillRect(10, y_pos - 5, 300, 30, colorSel);
          tft.setTextColor(colorTexto, colorSel); 
      } else {
          tft.fillRect(10, y_pos - 5, 300, 30, colorFondo);
          tft.setTextColor(colorNoSel, colorFondo);
      }

      tft.drawString(opciones[i], x, y_pos, 2);
  }

  lastSelectedIndex = ctx->selectedIndex;
}

void dibujarCanciones(const Mp3Context *ctx){
  static int lastSelectedIndex = -1;
  static int lastScrollOffset = -1;

  if (ctx->stateChange) {
      lastSelectedIndex = -1;
      lastScrollOffset = -1;
  }

  if (lastSelectedIndex == ctx->selectedIndex && lastScrollOffset == ctx->scrollOffset) {
      return; 
  }

  int x = 20;
  int y_inicial = 52;
  int separacion = 40;

  tft.setTextSize(2);

  for (int i = 0; i < 5; i++) {
      int songIndex = ctx->scrollOffset + i;
      int y_pos = y_inicial + (i * separacion);

      if (songIndex == ctx->selectedIndex) {
          tft.fillRect(10, y_pos - 5, 300, 26, colorSel);
          tft.setTextColor(colorTexto, colorSel); 
      } else {
          tft.fillRect(10, y_pos - 5, 300, 26, colorFondo);
          tft.setTextColor(colorNoSel, colorFondo);
      }

      if (songIndex < ctx->currentListSize) {
          SongRecord cancion;
          if (getSongByIndex(songIndex, cancion)) {
              tft.setCursor(x, y_pos);
              tft.printf("%-20.20s", cancion.title); 
          }
      }
  }

  lastSelectedIndex = ctx->selectedIndex;
  lastScrollOffset = ctx->scrollOffset;
}

void drawPlayerScreen(Mp3Context *ctx) {
  static uint32_t lastSongIndex = 9999;
  static uint8_t lastVolume = 255;

  if (ctx->stateChange || lastSongIndex != ctx->playingIndex) {
      if (!ctx->stateChange) {
          tft.fillRect(0, 40, 320, 200, colorFondo); 
      }

      tft.setTextColor(colorTexto);
      tft.setTextSize(2);
      tft.setCursor(10, 80);
      tft.println(ctx->currentSongName); 

      tft.drawRect(20, 160, 280, 8, TFT_DARKGREY);

      lastSongIndex = ctx->playingIndex;
      lastVolume = 255; 
  }

  tft.setTextSize(1);
  tft.setTextColor(TFT_LIGHTGREY, colorFondo); 
  
  tft.setCursor(10, 50);
  if (ctx->isPlaying) {
      tft.print("> REPRODUCIENDO"); 
  } else {
      tft.print("|| PAUSADO      "); 
  }
  
  if (lastVolume != ctx->volume) {
      tft.setCursor(240, 50);
      tft.printf("VOL: %3d%%", ctx->volume);
      lastVolume = ctx->volume;
  }

  tft.setTextColor(colorTexto, colorFondo);
  tft.setCursor(20, 175);
  tft.printf("%02d:%02d", ctx->elapsedSecs / 60, ctx->elapsedSecs % 60);

  if (ctx->totalSecs > 0) {
      int fillWidth = (ctx->elapsedSecs * 280) / ctx->totalSecs;
      if (fillWidth > 0) {
          tft.fillRect(20, 160, fillWidth, 8, colorTexto);
      }
  }
}

void dibujarSdMissing(const Mp3Context *ctx) {
    tft.setTextSize(1);
    tft.setTextFont(2);
    tft.setTextColor(TFT_RED, colorFondo);
    tft.drawCentreString("TARJETA SD NO DETECTADA", 160, 80, 2);
    tft.setTextColor(colorTexto, colorFondo);
    tft.drawCentreString("Inserte la SD y pulse ENTER", 160, 115, 2);
    tft.drawCentreString("para volver a intentar.", 160, 135, 2);
}