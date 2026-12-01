#include "espnow_link.h"
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

static uint8_t s_peer[6];
static uint8_t s_seq = 0;
static QueueHandle_t s_queue = nullptr;
static volatile EstadoEnvio s_status = ENVIO_NINGUNO;

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
static void on_sent(const esp_now_send_info_t *, esp_now_send_status_t status) {
#else
static void on_sent(const uint8_t *, esp_now_send_status_t status) {
#endif
  s_status = (status == ESP_NOW_SEND_SUCCESS) ? ENVIO_OK : ENVIO_FALLO;
}

static void radio_task(void *) {
  uint8_t cmd;
  for (;;) {
    if (xQueueReceive(s_queue, &cmd, portMAX_DELAY) == pdTRUE) {
      RemotePacket pkt = { cmd, s_seq++ };
      s_status = ENVIO_PENDIENTE;
      esp_err_t err = esp_now_send(s_peer, (const uint8_t *)&pkt, sizeof(pkt));
      if (err != ESP_OK) {
        s_status = ENVIO_FALLO;
        Serial.printf("esp_now_send error: %d\n", err);
      }
    }
  }
}

bool espnow_link_begin(const uint8_t peerMac[6], QueueHandle_t radioQueue) {
  memcpy(s_peer, peerMac, 6);
  s_queue = radioQueue;
  if (s_queue == nullptr) return false;

  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error iniciando ESP-NOW");
    return false;
  }
  esp_now_register_send_cb(on_sent);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, s_peer, 6);
  peer.channel = 0;
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("Error agregando peer");
    return false;
  }

  // WiFi.macAddress() lee la interfaz de red, que se crea de forma asincrona
  // y puede no existir aun (devuelve 00:00:...); se consulta al driver directo
  uint8_t mac[6];
  esp_wifi_get_mac(WIFI_IF_STA, mac);
  Serial.printf("MAC de este emisor: %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  return xTaskCreate(radio_task, "espnow_tx", 3072, nullptr, 3, nullptr) == pdPASS;
}

EstadoEnvio espnow_link_status() {
  return s_status;
}
