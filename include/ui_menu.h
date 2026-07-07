#ifndef UI_MENU_H
#define UI_MENU_H

#include <Arduino.h>
#include "Mp3States.h"

// Display drawing functions (from Display.cpp)
void dibujarHeader(const char* titulo, const Mp3Context *ctx);
void actualizarPantalla(Mp3Context *ctx);
void dibujarBrillo(const Mp3Context *ctx);
void dibujarSettings(const Mp3Context *ctx);
void dibujarMenuPrincipal(const Mp3Context *ctx);
void dibujarCanciones(const Mp3Context *ctx);
void drawPlayerScreen(Mp3Context *ctx);
void dibujarSDFalta(const Mp3Context *ctx);

// State handling functions (from StateHandlers.cpp)
void handleMainMenu(Mp3Context *ctx, Mp3Event event);
void handleSettings(Mp3Context *ctx, Mp3Event event);
void handleBrillo(Mp3Context *ctx, Mp3Event event);
void handleListSongs(Mp3Context *ctx, Mp3Event event);
void handlePlayer(Mp3Context *ctx, Mp3Event event);
void handleSDMissing(Mp3Context *ctx, Mp3Event event);

#endif // UI_MENU_H
