#pragma once
#include <Arduino.h>
#include "remote_protocol.h"

#define ICON_WIDTH  32
#define ICON_HEIGHT 32
#define ICON_BYTES  ((ICON_WIDTH / 8) * ICON_HEIGHT)

const unsigned char *icon_for(Comando cmd, bool playing);
