//StateHandlers.cpp
#include <TFT_eSPI.h> 
#include "Mp3States.h"
#include "Mp3States.h"
//firma de 
extern uint16_t colorFondo;
extern uint16_t colorTexto;
extern uint16_t colorNoSel;
extern uint16_t colorSel;

extern bool getSongByIndex(uint32_t index, SongRecord &outputSong);

void handleMainMenu(Mp3Context *ctx, Mp3Event event) {
  switch(event) {
        case BTN_DW:
          if(ctx->selectedIndex < ctx->currentListSize - 1){ //determinamos el número superior de seleccion
            ctx->selectedIndex++;
          }
        break;
        case BTN_UP:
          if(ctx->selectedIndex > 0){
              ctx->selectedIndex--;
            }
        break;
        case BTN_ENTER:
          ctx->history[ctx->historyDepth]= ctx->currentState; //guardamos el menú anterior antes de entrar al siguiente
          ctx->historyIdx[ctx->historyDepth]= ctx->selectedIndex;  //guardamos el número de seleccion para cuando volvamos tenerlo
          ctx->historyDepth++;
          ctx->stateChange=true;
          switch(ctx->selectedIndex){
            case 0:
            if (ctx->playingIndex != -1 && ctx->playingIndex != 9999) { 
                
                // Guardamos de dónde venimos para el botón BACK
                ctx->history[ctx->historyDepth] = ctx->currentState;
                ctx->historyIdx[ctx->historyDepth] = ctx->selectedIndex;
                ctx->historyDepth++;
                
                // Saltamos a la pantalla
                ctx->currentState = PLAYER_SCREEN;
                ctx->stateChange = true;
            }
            break;
            case 1:{
            ctx->currentState=LIST_SONGS;   //Leva al usuario a lista de todas las canciones
            File f = SD.open("/SONGS.DAT", FILE_READ);
            if (f) {
            ctx->currentListSize = (f.size()/sizeof(SongRecord));
            } else {
            ctx->currentListSize = 0; // Si hay error, la lista es 0
            }
            f.close();
            break;}
            case 2:
            ctx->currentState=LIST_ALBUMS;   //Lleva al usuario a la lista de albumes

            ctx->currentListSize=3;//función de obtener tamaño lista de albumes de sd
            break;
            case 3: // ALEATORIO
            // Si la variable se llama diferente en tu código (ej. totalFiles), cámbiala aquí
            if (ctx->totalSongs > 0) { 
                
                // Sorteamos un número
                uint32_t randomSong = esp_random() % ctx->totalSongs;
                
                // 1. Extraemos la información de la canción elegida al azar
                SongRecord cancionElegida; // (Asegúrate de que este es el nombre de tu struct de canciones)
                if (getSongByIndex(randomSong, cancionElegida)) {
                    
                    // 2. Preparamos el comando exacto que espera tu motor de audio
                    AudioCommand cmd;
                    cmd.type = CMD_PLAY_FILE; // Este es el comando que tú declaraste
                    strcpy(cmd.filepath, cancionElegida.filepath); // Copiamos la ruta
                    cmd.volume_level = ctx->volume; // Le pasamos el volumen actual
                    
                    xQueueSend(audioCommandQueue, &cmd, 0);
                    
                    // 3. Actualizamos el estado
                    ctx->playingIndex = randomSong;
                    ctx->isPlaying = true;
                    
                    // 4. Pasamos al reproductor
                    ctx->history[ctx->historyDepth] = ctx->currentState;
                    ctx->historyIdx[ctx->historyDepth] = ctx->selectedIndex;
                    ctx->historyDepth++;
                    
                    ctx->currentState = PLAYER_SCREEN;
                    ctx->stateChange = true;
                }
            }
            break;
            case 4:
            ctx->currentListSize=3;
            ctx->currentState=SETTINGS;     //Lleva al usuario al menu de ajustes
            break;
          }
          ctx->selectedIndex=0;   //Cuando entramos en un menu reseteamos el valor del índice a 0
        break;
  }
}
void handleSettings(Mp3Context *ctx, Mp3Event event){
  switch(event){
    case BTN_DW:
          if(ctx->selectedIndex < ctx->currentListSize-1){ //determinamos el número superior de seleccion
            ctx->selectedIndex++;
          }
        break;
    case BTN_UP:
      if(ctx->selectedIndex > 0){
          ctx->selectedIndex--;
        }
    break;
    case BTN_BACK:
      ctx->historyDepth--;
      ctx->currentState=ctx->history[ctx->historyDepth];
      ctx->selectedIndex=ctx->historyIdx[ctx->historyDepth];
      ctx->stateChange=true;
      ctx->currentListSize=5;
    break;
    case BTN_ENTER:
      switch(ctx->selectedIndex){
        case 0:       //editar_brillo
        ctx->history[ctx->historyDepth]= ctx->currentState; //guardamos el menú anterior antes de entrar al siguiente
        ctx->historyIdx[ctx->historyDepth]= ctx->selectedIndex;  //guardamos el número de seleccion para cuando volvamos tenerlo
        ctx->historyDepth++;
        ctx->currentState=E_BRIGHT;
        break;
        case 1:     //editar modo claro oscuro
        ctx->dark_mode=!ctx->dark_mode;
        if(ctx->dark_mode){
          colorFondo=TFT_BLACK;
          colorTexto=TFT_WHITE;
          colorSel=TFT_BLUE;
          colorNoSel=TFT_LIGHTGREY;
          ctx->stateChange = true;
        }else{
          colorFondo=TFT_WHITE;
          colorTexto=TFT_BLACK;
          colorSel=TFT_BLUE;
          colorNoSel=TFT_LIGHTGREY;
          ctx->stateChange = true;
        }
        break;
        case 2:     //EDITAR MATRIX
        ctx->dark_mode=!ctx->dark_mode;
        if(ctx->dark_mode){
          colorFondo=TFT_BLACK;
          colorTexto=TFT_GREEN;
          colorSel=TFT_BLACK;
          colorNoSel=TFT_DARKGREEN;
          ctx->stateChange = true;
        }else{
          colorFondo=TFT_WHITE;
          colorTexto=TFT_BLACK;
          colorSel=TFT_BLUE;
          colorNoSel=TFT_LIGHTGREY;
          ctx->stateChange = true;
        }
        break;
      }
    break;
  }
}

void handleBrillo(Mp3Context *ctx, Mp3Event event){
  switch(event){
    case BTN_UP:
    if(ctx->brillo<99){
      ctx->brillo++;
    }
    break;
    case BTN_DW:
    if(ctx->brillo>0){
      ctx->brillo--;
    }
    break;
    case BTN_ENTER:
      ctx->historyDepth--;
      ctx->currentState=ctx->history[ctx->historyDepth];
      ctx->selectedIndex=ctx->historyIdx[ctx->historyDepth];
      ctx->stateChange=true;
      ctx->currentState=SETTINGS;
    break;
    case BTN_BACK:
    ctx->historyDepth--;
      ctx->currentState=ctx->history[ctx->historyDepth];
      ctx->selectedIndex=ctx->historyIdx[ctx->historyDepth];
      ctx->stateChange=true;
      ctx->currentState=SETTINGS;
    break;
  }
}

void handleListSongs(Mp3Context *ctx, Mp3Event event){
  switch(event){
    case BTN_DW:
      if(ctx->selectedIndex < ctx->currentListSize - 1) {
        ctx->selectedIndex++;
        if(ctx->selectedIndex >= (ctx->scrollOffset + 5)) {
            ctx->scrollOffset++; // Empujamos la ventana hacia abajo
        }
        ctx->stateChange = false; // Avisamos que hay que redibujar
      }
    break;
    case BTN_UP:
      if(ctx->selectedIndex > 0){
        ctx->selectedIndex--;
        if(ctx->selectedIndex < ctx->scrollOffset) {
          ctx->scrollOffset--; // Empujamos la ventana hacia arriba
        }
        ctx->stateChange = false; // Avisamos que hay que redibujar
      }
    break;
    case BTN_ENTER: {
    // 1. Enlazamos el estado interno al cursor visual
    ctx->playingIndex = ctx->selectedIndex;
    // Si estuviéramos en un álbum, ctx->playingListSize se ajustaría al tamaño del álbum.
    // Como estamos en la lista global, usamos el tamaño total:
    ctx->playingListSize = ctx->currentListSize; 
    ctx->playMode = M_NORMAL; // Empezamos siempre en normal por defecto

    // 2. Extraemos los datos del disco ultra-rápido
    SongRecord cancionElegida;
    if (getSongByIndex(ctx->playingIndex, cancionElegida)) {
        
        // 3. Mandamos el mensaje al motor de audio
        AudioCommand orden;
        orden.type = CMD_PLAY_FILE;
        strncpy(orden.filepath, cancionElegida.filepath, sizeof(orden.filepath));
        xQueueSend(audioCommandQueue, &orden, portMAX_DELAY);
        
        // 4. Actualizamos el contexto
        ctx->isPlaying = true;
        ctx->elapsedSecs = 0; 
        strncpy(ctx->currentSongName, cancionElegida.title, sizeof(ctx->currentSongName));
    }

    // 5. Historial y cambio de pantalla
    ctx->history[ctx->historyDepth] = ctx->currentState;
    ctx->historyIdx[ctx->historyDepth] = ctx->selectedIndex;  
    ctx->historyDepth++;
    
    ctx->currentState = PLAYER_SCREEN;
    ctx->stateChange = true;
    break;
}
    case BTN_BACK:
      ctx->historyDepth--;
      ctx->currentState=ctx->history[ctx->historyDepth];
      ctx->selectedIndex=ctx->historyIdx[ctx->historyDepth];
      ctx->stateChange=true;
      ctx->currentState=MAIN_MENU;
      ctx->stateChange=true;
      ctx->currentListSize=5;
      ctx->scrollOffset = 0;
    break;

  }
}
void handlePlayer(Mp3Context *ctx, Mp3Event event) {
    switch(event) {
        case BTN_BACK:
            // Salimos al menú anterior sin cortar la música
            if (ctx->historyDepth > 0) {
                ctx->historyDepth--;
                ctx->currentState = ctx->history[ctx->historyDepth];
                ctx->selectedIndex = ctx->historyIdx[ctx->historyDepth];
            } else {
                ctx->currentState = MAIN_MENU;
            }
            ctx->stateChange = true;
            break;

        case BTN_ENTER: {
            // Play / Pause
            AudioCommand cmd;
            if (ctx->isPlaying) {
                cmd.type = CMD_PAUSE;
                xQueueSend(audioCommandQueue, &cmd, 0);
                ctx->isPlaying = false;
            } else {
                cmd.type = CMD_RESUME;
                xQueueSend(audioCommandQueue, &cmd, 0);
                ctx->isPlaying = true;
            }
            ctx->stateChange = true;
            break;
        }

        case BTN_DW: // Rueda a la derecha (Subir Volumen)
        case BTN_UP: { // Rueda a la izquierda (Bajar Volumen)
            if (event == BTN_DW) {
                if (ctx->volume < 100) ctx->volume += 5; // Sube de 5 en 5
            } else {
                if (ctx->volume > 0) ctx->volume -= 5;   // Baja de 5 en 5
            }

            // Enviamos la orden de volumen al motor de audio
            AudioCommand cmd;
            cmd.type = CMD_VOLUME;
            cmd.volume_level = ctx->volume;
            xQueueSend(audioCommandQueue, &cmd, portMAX_DELAY);
            
            ctx->stateChange = true; // Redibujamos para ver la barra de volumen cambiar
            break;
        }
    }
}