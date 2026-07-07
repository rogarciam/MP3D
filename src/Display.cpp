//Display.cpp
#include <TFT_eSPI.h>
#include "Mp3States.h"
#include <SPI.h>
#include "ui_menu.h"
#include "audio_system.h"

extern TFT_eSPI tft;

uint16_t colorFondo   = TFT_BLACK;//color de caja no seleccionada
uint16_t colorTexto   = TFT_WHITE; //color de texto seleccionado
uint16_t colorNoSel = TFT_LIGHTGREY; //color de texto no seleccionado
uint16_t colorSel = TFT_BLUE;//color de caja seleccionada

// Fíjate que ahora recibe el ctx completo
void dibujarHeader(const char* titulo, const Mp3Context *ctx) {
    // 1. LA VACUNA (Obligamos a que use la letra pequeña y estándar)
    tft.setTextSize(1);
    tft.setTextFont(2);

    // 2. Dibujamos la barra de fondo del header (ajusta colores a tu gusto)
    // Asumo que tu header mide unos 35px de alto
    tft.fillRect(0, 0, 320, 35, colorFondo); 
    tft.drawLine(0, 35, 320, 35, TFT_DARKGREY); // Línea separadora bonita



    // 3. Dibujar el Icono de Play/Pause (Arriba a la izquierda)
    int iconX = 10;
    int iconY = 10;
    
    // Solo dibujamos icono si hay una canción seleccionada (no es 9999 o -1)
    if (ctx->playingIndex != 9999 && ctx->playingIndex != -1) {
        if (ctx->isPlaying) {
            // Símbolo PLAY ► (Triángulo Verde)
            tft.fillTriangle(iconX, iconY, iconX, iconY + 14, iconX + 12, iconY + 7, TFT_GREEN);
        } else {
            // Símbolo PAUSE || (Dos barras Naranjas)
            tft.fillRect(iconX, iconY, 4, 14, TFT_ORANGE);
            tft.fillRect(iconX + 8, iconY, 4, 14, TFT_ORANGE);
        }
    }

    // 4. Escribimos el Título de la pantalla centrado o al lado del icono
    tft.setTextColor(colorTexto, colorFondo);
    tft.drawString(titulo, 35, 10, 2);

    // 5. Porcentaje de Batería (Arriba a la derecha)
    tft.setCursor(270, 10);
    tft.printf("%d%%", ctx->porcentajeBat);
}
void actualizarPantalla(Mp3Context *ctx) {
  // 1. ¿Acabamos de cambiar de menú? Pintamos fondo y header UNA VEZ.
  if(ctx->stateChange) {  
      tft.fillScreen(colorFondo);
      switch(ctx->currentState){
          case MAIN_MENU: dibujarHeader("MENU PRINCIPAL", ctx); break;
          case LIST_ALBUMS: dibujarHeader("ALBUMES", ctx); break;
          case LIST_SONGS: dibujarHeader("CANCIONES", ctx); break;
          case PLAYER_SCREEN: dibujarHeader("REPRODUCTOR", ctx); break;
          case SETTINGS: dibujarHeader("AJUSTES", ctx); break;
          case SD_MISSING: dibujarHeader("ALERTA SD", ctx); break;
      }
  } 
  // ¡Hemos eliminado el else { fillRect } que causaba el Jitter masivo!

  // 2. Dibujar el contenido interior según el estado
  switch (ctx->currentState) {
      case MAIN_MENU: dibujarMenuPrincipal(ctx); break;
      case PLAYER_SCREEN: drawPlayerScreen(ctx); break;
      case SETTINGS: dibujarSettings(ctx); break;
      case E_BRIGHT: dibujarBrillo(ctx); break;
      case LIST_SONGS: dibujarCanciones(ctx); break;
      case SD_MISSING: dibujarSDFalta(ctx); break;
  }

  // 3. AHORA SÍ: Apagamos el chivato después de que todos lo hayan leído
  if(ctx->stateChange) {
      ctx->stateChange = false;
  }
}

void dibujarSDFalta(const Mp3Context *ctx) {
  int x_offset = 30;
  int y_offset = 70;
  int width = 260;
  int height = 120;

  // Fondo de la tarjeta/cuadro de diálogo (Gris claro/blanco con borde rojo/naranja llamativo)
  tft.fillRect(x_offset, y_offset, width, height, TFT_LIGHTGREY);
  tft.drawRect(x_offset, y_offset, width, height, TFT_RED);
  tft.drawRect(x_offset + 1, y_offset + 1, width - 2, height - 2, TFT_RED);

  // Barra de título del cuadro de diálogo
  tft.fillRect(x_offset, y_offset, width, 26, TFT_RED);
  tft.setTextColor(TFT_WHITE, TFT_RED);
  tft.setTextSize(1);
  tft.setTextFont(2);
  tft.drawString("ALERTA DE SISTEMA", x_offset + 10, y_offset + 5, 2);

  // Texto interior
  tft.setTextColor(TFT_BLACK, TFT_LIGHTGREY);
  tft.setTextDatum(MC_DATUM); // Centrado en X e Y
  tft.drawString("Introduce Tarjeta SD", x_offset + (width / 2), y_offset + 55, 2);
  
  tft.setTextSize(1);
  tft.setTextColor(TFT_DARKGREY, TFT_LIGHTGREY);
  tft.drawString("Presiona BACK o ENTER para volver", x_offset + (width / 2), y_offset + 85, 2);
  tft.setTextDatum(TL_DATUM); // Restaurar alineación por defecto
}

void dibujarBrillo(const Mp3Context *ctx){
  int x_offset=60;
  int y_offset=90;
  tft.fillRect(x_offset,y_offset,200,100,TFT_LIGHTGREY);
  tft.fillRect(x_offset,y_offset,200,24,TFT_BLUE);
  tft.drawRect(x_offset,y_offset,200,100,TFT_GREEN);
  tft.drawString("Brillo",x_offset + 5, y_offset + 4 ,2);
  tft.fillRect(x_offset + 50, y_offset + 40, ctx->brillo, 20, TFT_RED);
  tft.drawRect(x_offset + 50, y_offset + 40, 100, 20, TFT_BLACK);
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

  tft.setTextSize(1); // Prevenir la letra gigante

  for (int i = 0; i < 3; i++) {
      int y_pos = y_inicial + (i * separacion);

      if (i == ctx->selectedIndex) {
          tft.fillRect(10, y_pos - 5, 300, 30, colorSel);
          tft.setTextColor(colorTexto, colorSel);
      } else {
          // Borrador del rastro azul
          tft.fillRect(10, y_pos - 5, 300, 30, colorFondo);
          tft.setTextColor(colorNoSel, colorFondo);
      }

      tft.drawString(opciones[i], x, y_pos, 2);

      // Dibujar los números y widgets a la derecha
      switch(i){
          case 0:  
              tft.setTextDatum(TR_DATUM);
              tft.drawNumber(ctx->brillo, x_widget, y_pos, 2); // El '2' al final es la fuente
              tft.setTextDatum(TL_DATUM);
              break;
          case 1:
              tft.drawRect(x_widget, y_pos, 16, 16, colorTexto);
              break;
          case 2:  
              tft.setTextDatum(TR_DATUM);
              // NOTA: uso ctx->volumen porque así lo tenías en tu código original
              tft.drawNumber(ctx->volumen, x_widget, y_pos, 2); 
              tft.setTextDatum(TL_DATUM);
              break;
      }
  }
  
  lastSelectedIndex = ctx->selectedIndex;
}

void dibujarMenuPrincipal(const Mp3Context *ctx) {
  static int lastSelectedIndex = -1;

  // Si venimos de otra pantalla, forzamos a dibujar todo
  if (ctx->stateChange) {
      lastSelectedIndex = -1;
  }

  // Si no hemos movido la rueda, no hacemos nada (Cero Jitter)
  if (lastSelectedIndex == ctx->selectedIndex) {
      return;
  }

  const char* opciones[] = {"SONANDO AHORA", "CANCIONES", "ALBUMES", "ALEATORIO", "AJUSTES"};
  int x = 20;
  int y_inicial = 52;
  int separacion = 40;

  tft.setTextSize(1); // Prevenir el virus de la letra gigante

  for (int i = 0; i < 5; i++) {
      int y_pos = y_inicial + (i * separacion);

      if (i == ctx->selectedIndex) {
          // Cajita azul
          tft.fillRect(10, y_pos - 5, 300, 30, colorSel);
          tft.setTextColor(colorTexto, colorSel); 
      } else {
          // LA MAGIA: Pintamos el fondo del color original para BORRAR el rastro azul
          tft.fillRect(10, y_pos - 5, 300, 30, colorFondo);
          tft.setTextColor(colorNoSel, colorFondo);
      }

      // El '2' final es el número de fuente que usabas originalmente
      tft.drawString(opciones[i], x, y_pos, 2);
  }

  lastSelectedIndex = ctx->selectedIndex;
}

void dibujarCanciones(const Mp3Context *ctx){
  static int lastSelectedIndex = -1;
  static int lastScrollOffset = -1;

  // 1. Si acabamos de entrar al menú, reseteamos la memoria para forzar el dibujado
  if (ctx->stateChange) {
      lastSelectedIndex = -1;
      lastScrollOffset = -1;
  }

  // 2. Si estamos en el menú pero no hemos movido la rueda, SALIMOS (Cero consumo CPU)
  if (lastSelectedIndex == ctx->selectedIndex && lastScrollOffset == ctx->scrollOffset) {
      return; 
  }

  int x = 20;
  int y_inicial = 52;
  int separacion = 40;

  tft.setTextSize(2);

  // 3. Dibujamos solo los 5 renglones
  for (int i = 0; i < 5; i++) {
      int songIndex = ctx->scrollOffset + i;
      int y_pos = y_inicial + (i * separacion);

      // Coloreado optimizado de las cajas
      if (songIndex == ctx->selectedIndex) {
          tft.fillRect(10, y_pos - 5, 300, 26, colorSel);
          tft.setTextColor(colorTexto, colorSel); // El fondo tapa el texto viejo
      } else {
          tft.fillRect(10, y_pos - 5, 300, 26, colorFondo);
          tft.setTextColor(colorNoSel, colorFondo);
      }

      // Imprimir canción
      if (songIndex < ctx->currentListSize) {
          SongRecord cancion;
          if (getSongByIndex(songIndex, cancion)) {
              tft.setCursor(x, y_pos);
              // %-20.20s rellena de espacios vacíos la derecha, borrando basura previa
              tft.printf("%-20.20s", cancion.title); 
          }
      }
  }

  // Guardamos la posición
  lastSelectedIndex = ctx->selectedIndex;
  lastScrollOffset = ctx->scrollOffset;
}
void drawPlayerScreen(Mp3Context *ctx) {
  static uint32_t lastSongIndex = 9999;
  static uint8_t lastVolume = 255;

  // 1. ZONA ESTÁTICA: Si entramos al menú o pasamos de canción
  if (ctx->stateChange || lastSongIndex != ctx->playingIndex) {
      
      // Si la canción cambió automáticamente (sin stateChange), limpiamos el centro
      if (!ctx->stateChange) {
          tft.fillRect(0, 40, 320, 200, colorFondo); 
      }

      // Título en el centro
      tft.setTextColor(colorTexto);
      tft.setTextSize(2);
      tft.setCursor(10, 80);
      tft.println(ctx->currentSongName); 

      // Contorno de la barra de progreso
      tft.drawRect(20, 160, 280, 8, TFT_DARKGREY);

      lastSongIndex = ctx->playingIndex;
      lastVolume = 255; // Forzamos a que redibuje el número del volumen
  }

  // 2. ZONA DINÁMICA (Números y barra de progreso)
  tft.setTextSize(1);
  tft.setTextColor(TFT_LIGHTGREY, colorFondo); // Con colorFondo detrás no parpadea
  
  // Estado Play/Pause
  tft.setCursor(10, 50);
  if (ctx->isPlaying) {
      tft.print("> REPRODUCIENDO"); 
  } else {
      tft.print("|| PAUSADO      "); 
  }
  
  // Volumen (Solo redibuja si mueves la rueda)
  if (lastVolume != ctx->volume) {
      tft.setCursor(240, 50);
      tft.printf("VOL: %3d%%", ctx->volume);
      lastVolume = ctx->volume;
  }

  // Tiempos
  tft.setTextColor(colorTexto, colorFondo);
  tft.setCursor(20, 175);
  tft.printf("%02d:%02d", ctx->elapsedSecs / 60, ctx->elapsedSecs % 60);

  // Progreso fluido de la barra
  if (ctx->totalSecs > 0) {
      int fillWidth = (ctx->elapsedSecs * 280) / ctx->totalSecs;
      if (fillWidth > 0) {
          tft.fillRect(20, 160, fillWidth, 8, colorTexto);
      }
  }
}