#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include "Globals.h"

class DisplayManager {
private:
    uint16_t colorFondo;
    uint16_t colorTexto;

public:
    DisplayManager(); 
    void begin(); 
    void clearScreen();
    void drawHeader(const char* title);
};

#endif // DISPLAY_MANAGER_H