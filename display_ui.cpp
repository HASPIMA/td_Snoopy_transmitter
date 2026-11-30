#include "display_ui.h"
#include "command_bus.h"
#include "icons.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define SCREEN_ADDRESS 0x3C
#define I2C_SDA        8
#define I2C_SCL        9

static const int ICON_X = (SCREEN_WIDTH - ICON_WIDTH) / 2;
static const int ICON_Y = (SCREEN_HEIGHT - ICON_HEIGHT) / 2;
static const uint32_t ICON_HOLD_MS = 1500;

static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

static void display_task(void *) {
  const unsigned char *shown = nullptr;

  for (;;) {
    CommandState state = command_state();
    Comando current = state.last;

    if (current != CMD_NINGUNO && (millis() - state.timeMs) >= ICON_HOLD_MS) {
      current = CMD_NINGUNO;
    }

    const unsigned char *icon = icon_for(current, state.playing);

    if (icon != shown) {
      display.clearDisplay();
      display.drawBitmap(ICON_X, ICON_Y, icon, ICON_WIDTH, ICON_HEIGHT, SSD1306_WHITE);
      display.display();
      shown = icon;
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

bool display_begin() {
  Wire.begin(I2C_SDA, I2C_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    return false;
  }
  xTaskCreatePinnedToCore(display_task, "OLED_Task", 4096, nullptr, 1, nullptr, 1);
  return true;
}
