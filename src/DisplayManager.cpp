#include "DisplayManager.h"

DisplayManager::DisplayManager() : colorFondo(TFT_BLACK), colorTexto(TFT_WHITE) {
}

void DisplayManager::begin() {
    tft.init();
    tft.setRotation(1); 
    tft.fillScreen(colorFondo);
    tft.setTextColor(colorTexto, colorFondo);
}

void DisplayManager::clearScreen() {
    tft.fillScreen(colorFondo);
}

void DisplayManager::drawHeader(const char* title) {
    tft.fillRect(0, 0, 320, 30, TFT_BLUE); 
    tft.setTextColor(TFT_WHITE);
    tft.drawString(title, 10, 5, 4); 
}