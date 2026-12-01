#include "display_ui.h"
#include "command_bus.h"
#include "espnow_link.h"
#include "icons.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH   128
#define SCREEN_HEIGHT  64
#define OLED_RESET     -1
#define I2C_SDA        6    // ESP32-S3 SuperMini, como esta soldada en la casita
#define I2C_SCL        7

static const uint32_t ICON_HOLD_MS = 1500;

static Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Cruz de botones como se ve desde afuera de la casita (ANT izquierda, SIG derecha)
struct PuntoCruz { int8_t x, y; };
static const PuntoCruz CRUZ[CMD_TOTAL] = {
  {   0,  0 },   // CMD_NINGUNO (no se dibuja)
  {  94, 32 },   // CMD_PREV
  { 122, 32 },   // CMD_NEXT
  { 108, 17 },   // CMD_VOL_UP
  { 108, 47 },   // CMD_VOL_DOWN
  { 108, 32 },   // CMD_PLAY_STOP
};

static const char *nombre(Comando cmd, bool playing) {
  switch (cmd) {
    case CMD_PREV:      return "ANT";
    case CMD_NEXT:      return "SIG";
    case CMD_VOL_UP:    return "VOL+";
    case CMD_VOL_DOWN:  return "VOL-";
    case CMD_PLAY_STOP: return playing ? "PLAY" : "STOP";
    default:            return "";
  }
}

static const char *texto_envio(EstadoEnvio e) {
  switch (e) {
    case ENVIO_PENDIENTE: return "enviando...";
    case ENVIO_OK:        return "recibido";
    case ENVIO_FALLO:     return "sin receptor";
    default:              return "sin radio";
  }
}

static void dibujar(Comando cmd, bool playing, EstadoEnvio envio) {
  display.clearDisplay();
  const unsigned char *icon = icon_for(cmd, playing);

  if (cmd == CMD_NINGUNO) {  // reposo: icono del grupo centrado
    display.drawBitmap((SCREEN_WIDTH - ICON_WIDTH) / 2, (SCREEN_HEIGHT - ICON_HEIGHT) / 2,
                       icon, ICON_WIDTH, ICON_HEIGHT, SSD1306_WHITE);
  } else {
    display.drawBitmap(2, 6, icon, ICON_WIDTH, ICON_HEIGHT, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(2);
    display.setCursor(38, 14);
    display.print(nombre(cmd, playing));
    display.setTextSize(1);
    display.setCursor(2, 54);
    display.print(texto_envio(envio));

    for (int c = CMD_PREV; c < CMD_TOTAL; c++) {
      if (c == cmd) display.fillCircle(CRUZ[c].x, CRUZ[c].y, 5, SSD1306_WHITE);
      else          display.drawCircle(CRUZ[c].x, CRUZ[c].y, 5, SSD1306_WHITE);
    }
  }
  display.display();
}

static void display_task(void *) {
  Comando shownCmd = CMD_TOTAL;   // fuerza el primer dibujo
  bool shownPlaying = false;
  uint32_t shownTime = 0;
  EstadoEnvio shownEnvio = ENVIO_NINGUNO;

  for (;;) {
    CommandState state = command_state();
    Comando current = state.last;
    if (current != CMD_NINGUNO && (millis() - state.timeMs) >= ICON_HOLD_MS) {
      current = CMD_NINGUNO;
    }
    EstadoEnvio envio = espnow_link_status();

    if (current != shownCmd || state.playing != shownPlaying ||
        (current != CMD_NINGUNO && (state.timeMs != shownTime || envio != shownEnvio))) {
      dibujar(current, state.playing, envio);
      shownCmd = current;
      shownPlaying = state.playing;
      shownTime = state.timeMs;
      shownEnvio = envio;
    }

    vTaskDelay(pdMS_TO_TICKS(50));
  }
}

// Busca la OLED en GPIO6/7 (y al reves, por si SDA y SCL quedaron cruzados), en 0x3C o 0x3D
static bool buscar_oled() {
  const int pares[][2] = { { I2C_SDA, I2C_SCL }, { I2C_SCL, I2C_SDA } };
  for (auto &p : pares) {
    Wire.begin(p[0], p[1], 400000);
    for (uint8_t addr : { 0x3C, 0x3D }) {
      Wire.beginTransmission(addr);
      if (Wire.endTransmission() == 0 && display.begin(SSD1306_SWITCHCAPVCC, addr)) {
        Serial.printf("OLED en 0x%02X (SDA=GPIO%d, SCL=GPIO%d)%s\n", addr, p[0], p[1],
                      p[0] == I2C_SDA ? "" : "  <- SDA y SCL estan cruzados en la soldadura");
        return true;
      }
    }
    Wire.end();
  }
  return false;
}

bool display_begin() {
  if (!buscar_oled()) return false;
  xTaskCreatePinnedToCore(display_task, "OLED_Task", 4096, nullptr, 1, nullptr, 1);
  return true;
}
