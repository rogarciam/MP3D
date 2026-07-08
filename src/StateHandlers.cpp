// src/StateHandlers.cpp
#include <TFT_eSPI.h> 
#include "Mp3States.h"

void handleMainMenu(Mp3Context *ctx, Mp3Event event) {
  switch(event) {
        case BTN_DW:
          if(ctx->selectedIndex < ctx->currentListSize - 1){ 
            ctx->selectedIndex++;
          }
        break;
        case BTN_UP:
          if(ctx->selectedIndex > 0){
              ctx->selectedIndex--;
            }
        break;
        case BTN_ENTER:
          ctx->history[ctx->historyDepth]= ctx->currentState; 
          ctx->historyIdx[ctx->historyDepth]= ctx->selectedIndex;  
          ctx->historyDepth++;
          ctx->stateChange=true;
          switch(ctx->selectedIndex){
            case 0:
            if (ctx->playingIndex != -1 && ctx->playingIndex != 9999) { 
                ctx->history[ctx->historyDepth] = ctx->currentState;
                ctx->historyIdx[ctx->historyDepth] = ctx->selectedIndex;
                ctx->historyDepth++;
                
                ctx->currentState = PLAYER_SCREEN;
                ctx->stateChange = true;
            }
            break;
            case 1:{
            ctx->currentState=LIST_SONGS;   
            File f = SD.open("/SONGS.DAT", FILE_READ);
            if (f) {
              ctx->currentListSize = (f.size()/sizeof(SongRecord));
              f.close();
            } else {
              ctx->currentListSize = 0; 
            }
            break;}
            case 2:
            ctx->currentState=LIST_ALBUMS;   
            ctx->currentListSize=3;
            break;
            case 3: 
            if (ctx->totalSongs > 0) { 
                uint32_t randomSong = esp_random() % ctx->totalSongs;
                
                SongRecord cancionElegida; 
                if (getSongByIndex(randomSong, cancionElegida)) {
                    AudioCommand cmd;
                    cmd.type = CMD_PLAY_FILE; 
                    strcpy(cmd.filepath, cancionElegida.filepath); 
                    cmd.volume_level = ctx->volume; 
                    
                    xQueueSend(audioCommandQueue, &cmd, 0);
                    
                    ctx->playingIndex = randomSong;
                    ctx->isPlaying = true;
                    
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
            ctx->currentState=SETTINGS;     
            break;
          }
          ctx->selectedIndex=0;   
        break;
        default:
        break;
  }
}

void handleSettings(Mp3Context *ctx, Mp3Event event){
  switch(event){
    case BTN_DW:
          if(ctx->selectedIndex < ctx->currentListSize-1){ 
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
        case 0:       
            ctx->history[ctx->historyDepth] = ctx->currentState; 
            ctx->historyIdx[ctx->historyDepth] = ctx->selectedIndex;  
            ctx->historyDepth++;
            ctx->currentState = E_BRIGHT;
            ctx->stateChange = true; // <--- CORRECCIÓN BUG 1: Forzar renderizado inicial al entrar
            break;
        case 1:     
            ctx->dark_mode = !ctx->dark_mode;
            if(ctx->dark_mode){
                colorFondo = TFT_BLACK;
                colorTexto = TFT_WHITE;
                colorSel = TFT_BLUE;
                colorNoSel = TFT_LIGHTGREY;
            } else {
                colorFondo = TFT_WHITE;
                colorTexto = TFT_BLACK;
                colorSel = TFT_BLUE;
                colorNoSel = TFT_LIGHTGREY;
            }
            ctx->stateChange = true;
            break;
        case 2:     
            ctx->dark_mode = !ctx->dark_mode;
            if(ctx->dark_mode){
                colorFondo = TFT_BLACK;
                colorTexto = TFT_GREEN;
                colorSel = TFT_BLACK;
                colorNoSel = TFT_DARKGREEN;
            } else {
                colorFondo = TFT_WHITE;
                colorTexto = TFT_BLACK;
                colorSel = TFT_BLUE;
                colorNoSel = TFT_LIGHTGREY;
            }
            ctx->stateChange = true;
            break;
      }
      break;
    default:
    break;
  }
}

void handleBrillo(Mp3Context *ctx, Mp3Event event){
    switch(event){
        case BTN_UP:
            if(ctx->brillo < 100){ 
                ctx->brillo++;
                setHardwareBrightness(ctx->brillo); // Invocación del Helper de Hardware (PWM)
            }
            break;
        case BTN_DW:
            if(ctx->brillo > 0){
                ctx->brillo--;
                setHardwareBrightness(ctx->brillo); // Invocación del Helper de Hardware (PWM)
            }
            break;
        case BTN_ENTER:
        case BTN_BACK:
            ctx->historyDepth--;
            ctx->currentState = ctx->history[ctx->historyDepth];
            ctx->selectedIndex = ctx->historyIdx[ctx->historyDepth];
            ctx->stateChange = true;
            // Forzamos el retorno visual al padre como establecía la FSM original
            ctx->currentState = SETTINGS;
            break;
        default:
            break;
    }
}

void handleListSongs(Mp3Context *ctx, Mp3Event event){
  switch(event){
    case BTN_DW:
      if(ctx->selectedIndex < ctx->currentListSize - 1) {
        ctx->selectedIndex++;
        if(ctx->selectedIndex >= (ctx->scrollOffset + 5)) {
            ctx->scrollOffset++; 
        }
        ctx->stateChange = false; 
      }
    break;
    case BTN_UP:
      if(ctx->selectedIndex > 0){
        ctx->selectedIndex--;
        if(ctx->selectedIndex < ctx->scrollOffset) {
          ctx->scrollOffset--; 
        }
        ctx->stateChange = false; 
      }
    break;
    case BTN_ENTER: {
    ctx->playingIndex = ctx->selectedIndex;
    ctx->playingListSize = ctx->currentListSize; 
    ctx->playMode = M_NORMAL; 

    SongRecord cancionElegida;
    if (getSongByIndex(ctx->playingIndex, cancionElegida)) {
        AudioCommand orden;
        orden.type = CMD_PLAY_FILE;
        strncpy(orden.filepath, cancionElegida.filepath, sizeof(orden.filepath));
        xQueueSend(audioCommandQueue, &orden, portMAX_DELAY);
        
        ctx->isPlaying = true;
        ctx->elapsedSecs = 0; 
        strncpy(ctx->currentSongName, cancionElegida.title, sizeof(ctx->currentSongName));
    }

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
      ctx->currentListSize=5;
      ctx->scrollOffset = 0;
    break;
    default:
    break;
  }
}

void handlePlayer(Mp3Context *ctx, Mp3Event event) {
    switch(event) {
        case BTN_BACK:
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

        case BTN_DW: 
        case BTN_UP: { 
            if (event == BTN_DW) {
                if (ctx->volume < 100) ctx->volume += 5; 
            } else {
                if (ctx->volume > 0) ctx->volume -= 5;   
            }

            AudioCommand cmd;
            cmd.type = CMD_VOLUME;
            cmd.volume_level = ctx->volume;
            xQueueSend(audioCommandQueue, &cmd, portMAX_DELAY);
            
            ctx->stateChange = true; 
            break;
        }
        default:
        break;
    }
}

void handleSdMissing(Mp3Context *ctx, Mp3Event event) {
    if (event == BTN_ENTER) {
        Serial.println("Reintentando inicialización de la tarjeta SD...");
        if (SD.begin(SD_CS, spiSD)) {
            Serial.println("Reintento Exitoso. SD detectada.");
            sdConnected = true;
            buildSongsDatabase();
            
            File f = SD.open("/SONGS.DAT", FILE_READ);
            if (f) {
                ctx->totalSongs = (f.size() / sizeof(SongRecord));
                f.close();
            } else {
                ctx->totalSongs = 0;
            }
            
            ctx->currentState = MAIN_MENU;
            ctx->selectedIndex = 0;
            ctx->stateChange = true;
        } else {
            Serial.println("Fallo del reintento de conexión con la SD.");
            ctx->stateChange = true; 
        }
    }
}