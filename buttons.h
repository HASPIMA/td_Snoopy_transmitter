#pragma once
#include <Arduino.h>
#include "remote_protocol.h"

void buttons_begin(void (*onPress)(Comando));
