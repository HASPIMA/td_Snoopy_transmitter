#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "remote_protocol.h"

struct CommandState {
  Comando last;
  uint32_t timeMs;
  bool playing;
};

void command_bus_begin(QueueHandle_t radioQueue);
void command_submit(Comando cmd);
CommandState command_state();
