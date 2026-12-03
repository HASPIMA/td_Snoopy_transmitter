#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "comando.h"

struct CommandState {
  Comando last;
  uint32_t timeMs;
  bool playing;
  uint32_t sent;   // comandos enviados al arbol (sube en cada envio)
};

// radioQueue: cola de RemotePacket que vacia espnow_link.
void command_bus_begin(QueueHandle_t radioQueue);
void command_submit(Comando cmd);
// Reproduce /MP3/NNNN.mp3 en el arbol (solo desde el monitor serie).
void command_play_track(int16_t track);
CommandState command_state();
