#pragma once
#include <Arduino.h>
#include "comando.h"

// onTrack recibe N al escribir "pista N" o "track N".
void serial_input_begin(void (*onCommand)(Comando), void (*onTrack)(int16_t));
