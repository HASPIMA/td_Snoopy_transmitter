#include "serial_input.h"
#include <strings.h>

struct Alias {
  const char *text;
  Comando cmd;
};

static const Alias ALIASES[] = {
  { "izq",       CMD_PREV },
  { "izquierda", CMD_PREV },
  { "prev",      CMD_PREV },
  { "der",       CMD_NEXT },
  { "derecha",   CMD_NEXT },
  { "next",      CMD_NEXT },
  { "arriba",    CMD_VOL_UP },
  { "up",        CMD_VOL_UP },
  { "abajo",     CMD_VOL_DOWN },
  { "down",      CMD_VOL_DOWN },
  { "centro",    CMD_PLAY_STOP },
  { "play",      CMD_PLAY_STOP },
  { "stop",      CMD_PLAY_STOP },
};
static const size_t N_ALIASES = sizeof(ALIASES) / sizeof(ALIASES[0]);

static void (*s_onCommand)(Comando) = nullptr;
static void (*s_onTrack)(int16_t) = nullptr;

// "pista N" / "track N": devuelve N (1..9999) o 0 si la linea no es eso
static int16_t parse_track(const char *line) {
  const char *prefixes[] = { "pista ", "track " };
  for (const char *p : prefixes) {
    size_t n = strlen(p);
    if (strncasecmp(line, p, n) == 0) {
      char *end;
      long track = strtol(line + n, &end, 10);
      if (*end == '\0' && track >= 1 && track <= 9999) return (int16_t)track;
    }
  }
  return 0;
}

static void handle_line(const char *line) {
  int16_t track = parse_track(line);
  if (track > 0) {
    Serial.printf("Comando aceptado: pista %d\n", track);
    if (s_onTrack != nullptr) {
      s_onTrack(track);
    }
    return;
  }

  for (size_t i = 0; i < N_ALIASES; i++) {
    if (strcasecmp(line, ALIASES[i].text) == 0) {
      Serial.printf("Comando aceptado: %s\n", ALIASES[i].text);
      if (s_onCommand != nullptr) {
        s_onCommand(ALIASES[i].cmd);
      }
      return;
    }
  }
  Serial.printf("Comando desconocido ignorado: '%s'\n", line);
}

static void serial_task(void *) {
  char rxBuffer[32];
  uint8_t idx = 0;

  for (;;) {
    while (Serial.available() > 0) {
      char c = Serial.read();

      if (c == '\r') continue;

      if (c == '\n') {
        if (idx > 0) {
          rxBuffer[idx] = '\0';
          handle_line(rxBuffer);
          idx = 0;
        }
      } else if (idx < sizeof(rxBuffer) - 1) {
        rxBuffer[idx++] = c;
      } else {
        idx = 0;
      }
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void serial_input_begin(void (*onCommand)(Comando), void (*onTrack)(int16_t)) {
  s_onCommand = onCommand;
  s_onTrack = onTrack;
  xTaskCreatePinnedToCore(serial_task, "SerialTask", 3072, nullptr, 2, nullptr, 1);
}
