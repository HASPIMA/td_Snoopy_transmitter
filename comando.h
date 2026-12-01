#pragma once
#include <stdint.h>

// Acciones locales del control (botones, serie, pantalla y tira LED).
// No son el protocolo: command_bus.cpp las traduce a los comandos del arbol
// definidos en remote_protocol.h (por ejemplo, PLAY/STOP se envia como
// REMOTE_CMD_PAUSE o REMOTE_CMD_RESUME).
enum Comando : uint8_t {
  CMD_NINGUNO = 0,
  CMD_PREV,
  CMD_NEXT,
  CMD_VOL_UP,
  CMD_VOL_DOWN,
  CMD_PLAY_STOP,
  CMD_TOTAL
};
