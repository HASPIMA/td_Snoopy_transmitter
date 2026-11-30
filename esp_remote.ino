#include "buttons.h"
#include "command_bus.h"
#include "display_ui.h"
#include "espnow_link.h"
#include "led_strip.h"
#include "serial_input.h"

static const uint8_t RECEIVER_MAC[6] = { 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF }; // completar MAC del receptor

void setup() {
  Serial.begin(115200);

  if (!display_begin()) {
    Serial.println(F("Error: No se pudo iniciar el SSD1306"));
    for (;;) vTaskDelay(pdMS_TO_TICKS(1000));
  }

  led_strip_begin();

  QueueHandle_t radioQueue = xQueueCreate(10, sizeof(uint8_t));
  command_bus_begin(radioQueue);

  if (!espnow_link_begin(RECEIVER_MAC, radioQueue)) {
    Serial.println(F("Fallo ESP-NOW: la interfaz local sigue funcionando"));
  }

  buttons_begin(command_submit);
  serial_input_begin(command_submit);
}

void loop() {
  vTaskDelay(portMAX_DELAY);
}
