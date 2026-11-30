#pragma once
#include <stdint.h>

enum Comando : uint8_t {
  CMD_NINGUNO = 0,
  CMD_PREV,
  CMD_NEXT,
  CMD_VOL_UP,
  CMD_VOL_DOWN,
  CMD_PLAY_STOP,
  CMD_TOTAL
};

typedef struct __attribute__((packed)) {
  uint8_t cmd;
  uint8_t seq;
} RemotePacket;
