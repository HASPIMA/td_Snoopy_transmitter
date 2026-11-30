#pragma once
#include <Arduino.h>
#include "remote_protocol.h"

void serial_input_begin(void (*onCommand)(Comando));
