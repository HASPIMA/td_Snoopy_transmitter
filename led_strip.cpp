#include "led_strip.h"
#include "command_bus.h"
#include <Adafruit_NeoPixel.h>

static const uint8_t  STRIP_PIN   = 11;
static const uint16_t STRIP_COUNT = 5;
static const neoPixelType STRIP_TYPE = NEO_GRB + NEO_KHZ800;
static const uint8_t  BRIGHTNESS  = 60;     // 0..255, bajo si se alimenta por USB

// Reposo: todos los LEDs recorren el circulo de colores lentamente, con un
// pequeno desfase entre ellos
static const uint32_t IDLE_CYCLE_MS = 12000;               // una vuelta completa de color
static const uint16_t IDLE_SPREAD   = 65536 / (STRIP_COUNT * 4);

// Al enviar un comando: arcoiris completo girando rapido sobre la tira
static const uint32_t RAINBOW_MS       = 1500;             // duracion del efecto
static const uint32_t RAINBOW_CYCLE_MS = 500;              // una vuelta del arcoiris

static const uint32_t UPDATE_MS = 20;

static Adafruit_NeoPixel strip(STRIP_COUNT, STRIP_PIN, STRIP_TYPE);

static void show_hues(uint16_t baseHue, uint16_t step) {
  for (uint16_t i = 0; i < STRIP_COUNT; i++) {
    uint16_t hue = baseHue + i * step;
    strip.setPixelColor(i, strip.gamma32(strip.ColorHSV(hue, 255, 255)));
  }
  strip.show();
}

static void strip_task(void *) {
  uint32_t lastSent = command_state().sent;
  uint32_t rainbowStart = 0;
  bool rainbow = false;
  float idleHue = 0;            // 0..65536, solo avanza en reposo
  uint32_t lastMs = millis();

  for (;;) {
    uint32_t now = millis();
    uint32_t dt = now - lastMs;
    lastMs = now;

    uint32_t sent = command_state().sent;
    if (sent != lastSent) {     // otro comando reinicia el arcoiris
      lastSent = sent;
      rainbowStart = now;
      rainbow = true;
    }
    if (rainbow && now - rainbowStart >= RAINBOW_MS) {
      rainbow = false;          // vuelve al reposo donde lo dejo
    }

    if (rainbow) {
      uint32_t elapsed = now - rainbowStart;
      uint16_t base = (uint16_t)((uint64_t)(elapsed % RAINBOW_CYCLE_MS) * 65536 / RAINBOW_CYCLE_MS);
      show_hues(base, 65536 / STRIP_COUNT);
    } else {
      idleHue += 65536.0f * dt / IDLE_CYCLE_MS;
      if (idleHue >= 65536.0f) idleHue -= 65536.0f;
      show_hues((uint16_t)idleHue, IDLE_SPREAD);
    }

    vTaskDelay(pdMS_TO_TICKS(UPDATE_MS));
  }
}

void led_strip_begin() {
  strip.begin();
  strip.setBrightness(BRIGHTNESS);
  strip.clear();
  strip.show();
  xTaskCreate(strip_task, "led_strip", 3072, nullptr, 1, nullptr);
}
