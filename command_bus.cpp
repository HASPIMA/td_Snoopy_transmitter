#include "command_bus.h"

static QueueHandle_t s_radioQueue = nullptr;
static CommandState s_state = { CMD_NINGUNO, 0, false };
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;

void command_bus_begin(QueueHandle_t radioQueue) {
  s_radioQueue = radioQueue;
}

void command_submit(Comando cmd) {
  if (cmd <= CMD_NINGUNO || cmd >= CMD_TOTAL) return;

  portENTER_CRITICAL(&s_lock);
  if (cmd == CMD_PLAY_STOP) {
    s_state.playing = !s_state.playing;
  }
  s_state.last = cmd;
  s_state.timeMs = millis();
  bool playing = s_state.playing;
  portEXIT_CRITICAL(&s_lock);

  if (cmd == CMD_PLAY_STOP) {
    Serial.println(playing ? F("Estado: PLAY") : F("Estado: STOP"));
  }

  if (s_radioQueue != nullptr) {
    xQueueSend(s_radioQueue, &cmd, 0);
  }
}

CommandState command_state() {
  portENTER_CRITICAL(&s_lock);
  CommandState copy = s_state;
  portEXIT_CRITICAL(&s_lock);
  return copy;
}
