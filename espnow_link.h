#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "remote_protocol.h"

// Resultado del ultimo envio, segun el callback de ESP-NOW
enum EstadoEnvio : uint8_t {
  ENVIO_NINGUNO = 0,  // todavia no se ha enviado nada (o ESP-NOW no arranco)
  ENVIO_PENDIENTE,    // entregado a la radio, esperando confirmacion
  ENVIO_OK,           // el receptor confirmo la recepcion
  ENVIO_FALLO         // nadie confirmo (MAC equivocada o receptor apagado)
};

// radioQueue: cola de RemotePacket. Crea la tarea que la vacia, numera cada
// paquete (seq) y lo envia por ESP-NOW.
bool espnow_link_begin(const uint8_t peerMac[6], QueueHandle_t radioQueue);
EstadoEnvio espnow_link_status();
