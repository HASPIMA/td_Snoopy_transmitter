#pragma once
#include <Arduino.h>
#include "comando.h"

void buttons_begin(void (*onPress)(Comando));
