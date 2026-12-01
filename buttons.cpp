#include "buttons.h"

struct ButtonDef {
  uint8_t pin;
  Comando cmd;
};

// Pines de la ESP32-S3 SuperMini, tal como estan soldados en la casita (cada boton entre su pin y GND)
static const ButtonDef BUTTONS[] = {
  { 2, CMD_PREV },        // ANT  (izquierda, vista desde afuera)
  { 4, CMD_NEXT },        // SIG  (derecha)
  { 5, CMD_VOL_UP },      // VOL+ (arriba)
  { 8, CMD_VOL_DOWN },    // VOL- (abajo)
  { 1, CMD_PLAY_STOP },   // PLAY (centro)
};
static const size_t N_BUTTONS = sizeof(BUTTONS) / sizeof(BUTTONS[0]);
static const uint32_t SAMPLE_MS = 10;

static void (*s_onPress)(Comando) = nullptr;

static void buttons_task(void *) {
  bool stableState[N_BUTTONS];
  bool previousReading[N_BUTTONS];
  for (size_t i = 0; i < N_BUTTONS; i++) {
    stableState[i] = HIGH;
    previousReading[i] = HIGH;
  }

  for (;;) {
    for (size_t i = 0; i < N_BUTTONS; i++) {
      bool currentState = digitalRead(BUTTONS[i].pin);

      if (currentState == previousReading[i]) {
        if (stableState[i] == HIGH && currentState == LOW && s_onPress != nullptr) {
          s_onPress(BUTTONS[i].cmd);
        }
        stableState[i] = currentState;
      }
      previousReading[i] = currentState;
    }
    vTaskDelay(pdMS_TO_TICKS(SAMPLE_MS));
  }
}

void buttons_begin(void (*onPress)(Comando)) {
  s_onPress = onPress;
  for (size_t i = 0; i < N_BUTTONS; i++) {
    pinMode(BUTTONS[i].pin, INPUT_PULLUP);
  }
  xTaskCreate(buttons_task, "buttons", 3072, nullptr, 2, nullptr);
}
