#include "led_strip.h"
#include "command_bus.h"
#include <Adafruit_NeoPixel.h>
#include <math.h>

static const uint8_t  STRIP_PIN   = 9;                      // GPIO libre (6 y 7 son de la OLED)
static const uint16_t STRIP_COUNT = 30;                     // completar cantidad de LEDs
static const neoPixelType STRIP_TYPE = NEO_GRB + NEO_KHZ800; // completar tipo de cinta

static const uint8_t COLOR_R = 255;  // completar color
static const uint8_t COLOR_G = 255;  // completar color
static const uint8_t COLOR_B = 255;  // completar color

static const float    GAMMA        = 2.8f;
static const uint16_t TABLE_SIZE   = 1024;
static const int32_t  BASE_LEVEL   = 600;
static const uint32_t RETURN_MS    = 500;
static const uint32_t UPDATE_MS    = 15;

static const int16_t LEVEL_OFFSET[CMD_TOTAL] = {
  0,
  100,
  100,
  150,
  -150,
  100
};

static Adafruit_NeoPixel strip(STRIP_COUNT, STRIP_PIN, STRIP_TYPE);
static uint8_t gammaTable[TABLE_SIZE];

static void build_gamma_table() {
  for (uint16_t i = 0; i < TABLE_SIZE; i++) {
    float linear = (float)i / (TABLE_SIZE - 1);
    gammaTable[i] = (uint8_t)(powf(linear, GAMMA) * 255.0f + 0.5f);
  }
}

static void show_level(int32_t level) {
  uint32_t scale = gammaTable[level];
  strip.fill(strip.Color((COLOR_R * scale) / 255,
                         (COLOR_G * scale) / 255,
                         (COLOR_B * scale) / 255));
  strip.show();
}

static void strip_task(void *) {
  uint32_t lastSeenMs = 0;
  uint32_t effectStartMs = 0;
  int32_t peakLevel = BASE_LEVEL;
  int32_t lastWritten = -1;

  for (;;) {
    CommandState state = command_state();

    if (state.last != CMD_NINGUNO && state.timeMs != lastSeenMs) {
      lastSeenMs = state.timeMs;
      effectStartMs = state.timeMs;
      peakLevel = constrain(BASE_LEVEL + LEVEL_OFFSET[state.last], 0, TABLE_SIZE - 1);
    }

    uint32_t elapsed = millis() - effectStartMs;
    int32_t level = BASE_LEVEL;
    if (elapsed < RETURN_MS) {
      level = BASE_LEVEL + (peakLevel - BASE_LEVEL) * (int32_t)(RETURN_MS - elapsed) / (int32_t)RETURN_MS;
    }

    if (level != lastWritten) {
      show_level(level);
      lastWritten = level;
    }

    vTaskDelay(pdMS_TO_TICKS(UPDATE_MS));
  }
}

void led_strip_begin() {
  build_gamma_table();
  strip.begin();
  show_level(BASE_LEVEL);
  xTaskCreate(strip_task, "led_strip", 3072, nullptr, 1, nullptr);
}
