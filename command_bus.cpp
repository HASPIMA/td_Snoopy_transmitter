#include "command_bus.h"
#include "remote_protocol.h"

static QueueHandle_t s_radioQueue = nullptr;
// El arbol empieza a reproducir la pista 1 al arrancar
static CommandState s_state = { CMD_NINGUNO, 0, true, 0 };
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;

static void send(RemoteCmd cmd, int16_t arg = 0) {
  if (s_radioQueue == nullptr) return;
  RemotePacket pkt = { cmd, 0, arg };  // espnow_link pone el seq
  if (xQueueSend(s_radioQueue, &pkt, 0) != pdTRUE) return;

  portENTER_CRITICAL(&s_lock);
  s_state.sent++;
  portEXIT_CRITICAL(&s_lock);
}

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

  switch (cmd) {
    case CMD_PREV:     send(REMOTE_CMD_PREV);        break;
    case CMD_NEXT:     send(REMOTE_CMD_NEXT);        break;
    case CMD_VOL_UP:   send(REMOTE_CMD_VOLUME_UP);   break;
    case CMD_VOL_DOWN: send(REMOTE_CMD_VOLUME_DOWN); break;
    case CMD_PLAY_STOP:
      Serial.println(playing ? F("Estado: PLAY") : F("Estado: STOP"));
      send(playing ? REMOTE_CMD_RESUME : REMOTE_CMD_PAUSE);
      break;
    default: break;
  }
}

void command_play_track(int16_t track) {
  if (track < 1) return;

  portENTER_CRITICAL(&s_lock);
  s_state.playing = true;
  portEXIT_CRITICAL(&s_lock);

  send(REMOTE_CMD_PLAY_TRACK, track);
}

CommandState command_state() {
  portENTER_CRITICAL(&s_lock);
  CommandState copy = s_state;
  portEXIT_CRITICAL(&s_lock);
  return copy;
}
