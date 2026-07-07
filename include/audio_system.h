#ifndef AUDIO_SYSTEM_H
#define AUDIO_SYSTEM_H

#include <Arduino.h>
#include <FS.h>
#include <SD.h>
#include "Mp3States.h"

// FreeRTOS Tasks
void TaskAudio(void * pvParameters);
void TaskInputs(void * pvParameters);
void TaskUI(void * pvParameters);

// SD and Database functions
void buildSongsDatabase();
void scanDirectory(File dir, File &dbFile, uint16_t &currentAlbumId);
bool getSongByIndex(uint32_t index, SongRecord &outputSong);

#endif // AUDIO_SYSTEM_H
