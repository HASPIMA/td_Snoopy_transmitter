# ESP32 Remote Control por ESP-NOW

Control remoto inalámbrico basado en una ESP32-S3 SuperMini. El **emisor** tiene cinco botones, una pantalla OLED y una tira LED. Detecta las pulsaciones y las transmite por **ESP-NOW** a un **receptor**, que ejecuta la acción correspondiente: siguiente, anterior, subir volumen, bajar volumen y reproducir/pausar.

Este repositorio contiene solo el emisor. El receptor es un sketch aparte que debe usar el mismo `remote_protocol.h` (ver [Protocolo](#protocolo)).

## Características

- Cinco comandos: `NEXT`, `PREVIOUS`, `VOLUME UP`, `VOLUME DOWN`, `PLAY/STOP`.
- Detección de **flanco de bajada** con antirrebote por software.
- Comandos también desde el monitor serie.
- Pantalla OLED con el comando presionado y el estado del envío.
- Tira LED que reacciona a cada comando.
- Arquitectura modular basada en tareas y colas de FreeRTOS.
- Comunicación directa entre placas, sin router ni WiFi.
- Paquete de solo 2 bytes con número de secuencia para detectar pérdidas.

## Cómo funciona

```
Botones ──┐                               ┌─> cola -> [radio_task] -> ESP-NOW -> receptor
          ├─> command_submit() ──────────┤
Serial ───┘   (command_bus)               └─> estado compartido -> [pantalla] y [tira LED]
```

1. `buttons_task` muestrea los cinco pines cada 10 ms. Una pulsación se acepta solo si la lectura se mantiene estable en dos muestras consecutivas y el estado pasó de `HIGH` a `LOW`.
2. `serial_task` lee líneas del monitor serie y las traduce a comandos.
3. Ambos llaman a `command_submit()` (`command_bus.cpp`), que actualiza el estado compartido (último comando, hora y si está en PLAY o STOP) y deja el comando en una cola.
4. `radio_task` (`espnow_link.cpp`) espera en la cola, arma el paquete y lo envía por ESP-NOW. El callback de envío registra si el receptor confirmó.
5. La pantalla y la tira LED leen el estado compartido y el estado del envío en sus propias tareas.

## Estructura del proyecto

```
esp_remote/
├── esp_remote.ino            Punto de entrada: crea la cola e inicia los módulos
├── remote_protocol.h         Comandos y formato del paquete (compartido con el receptor)
├── buttons.h / .cpp          Lectura de botones, antirrebote y detección de flanco
├── serial_input.h / .cpp     Comandos escritos en el monitor serie
├── command_bus.h / .cpp      Punto único de entrada de comandos y estado compartido
├── espnow_link.h / .cpp      Inicialización de ESP-NOW, envío y estado de la entrega
├── display_ui.h / .cpp       Pantalla OLED
├── icons.h / .cpp            Íconos de 32×32 de cada comando
└── led_strip.h / .cpp        Efecto de la tira LED
```

## Hardware

- 1 × ESP32-S3 SuperMini (emisor) y 1 × ESP32 con WiFi (receptor).
- 5 × pulsadores normalmente abiertos.
- 1 × OLED SSD1306 de 0.96" por I2C.
- 1 × tira LED direccionable (WS2812 / NeoPixel).

### Conexión de los botones

Cada botón se conecta entre su pin y **GND**. No necesita resistencia externa porque se usa la resistencia pull-up interna (`INPUT_PULLUP`).

| Botón | Comando | Pin |
|---|---|---|
| Anterior (izquierda) | `CMD_PREV` | GPIO 2 |
| Siguiente (derecha) | `CMD_NEXT` | GPIO 4 |
| Volumen + (arriba) | `CMD_VOL_UP` | GPIO 5 |
| Volumen − (abajo) | `CMD_VOL_DOWN` | GPIO 8 |
| Play / Stop (centro) | `CMD_PLAY_STOP` | GPIO 1 |

Los pines se cambian en la tabla `BUTTONS[]` de `buttons.cpp`.

### Pantalla OLED

Alimentada a 3V3: **SDA = GPIO 6**, **SCL = GPIO 7**. Al arrancar, el emisor la busca en 0x3C y 0x3D, y también con SDA y SCL al revés (si están cruzados, lo avisa por el serial). Si no la encuentra, el control sigue funcionando sin pantalla.

- **En reposo:** muestra el ícono del grupo.
- **Al presionar un botón (1.5 s):** muestra su ícono, su nombre (ANT, SIG, VOL+, VOL−, PLAY/STOP), la cruz de botones con el presionado relleno y el estado del envío: `enviando...`, `recibido` (el receptor confirmó), `sin receptor` (MAC equivocada o receptor apagado) o `sin radio` (ESP-NOW no arrancó).

### Tira LED

Datos en **GPIO 9**. En `led_strip.cpp` hay que completar la cantidad de LEDs (`STRIP_COUNT`), el tipo de cinta (`STRIP_TYPE`) y el color (`COLOR_R/G/B`). En reposo queda a un brillo base (`BASE_LEVEL`); cada comando la sube o baja un momento y vuelve al nivel base en 0.5 s.

### Comandos por el monitor serie

A 115200 baudios, con fin de línea activado. No distingue mayúsculas.

| Comando | Palabras aceptadas |
|---|---|
| Anterior | `prev`, `izq`, `izquierda` |
| Siguiente | `next`, `der`, `derecha` |
| Volumen + | `up`, `arriba` |
| Volumen − | `down`, `abajo` |
| Play / Stop | `play`, `stop`, `centro` |

## Requisitos de software

- Arduino IDE 2.x (o PlatformIO).
- Core de Espressif para ESP32, versión **3.x** (probado con 3.3.12).
- Librerías: Adafruit GFX, Adafruit SSD1306 y Adafruit NeoPixel.
- En la placa ESP32-S3, activar **USB CDC On Boot** para ver el monitor serie por USB.

## Puesta en marcha

1. **Receptor.** Carga su sketch y abre el monitor serie a 115200 baudios para leer su dirección MAC, por ejemplo `A4:CF:12:34:56:78`.
2. **Emisor.** En `esp_remote.ino`, escribe esa MAC en `RECEIVER_MAC` (el valor `AA:BB:CC:DD:EE:FF` que trae es solo de ejemplo):

   ```cpp
   static const uint8_t RECEIVER_MAC[6] = { 0xA4, 0xCF, 0x12, 0x34, 0x56, 0x78 };
   ```

3. Carga el sketch `esp_remote/` en la placa emisora. Al arrancar imprime su propia MAC (`MAC de este emisor: ...`), útil si el receptor filtra por emisor.
4. Presiona un botón. La pantalla debe mostrar `recibido` y el monitor serie del receptor, el comando.

## Protocolo

ESP-NOW solo transporta bytes, por lo que el proyecto define su propio paquete de 2 bytes en `remote_protocol.h`. El receptor debe usar una copia **idéntica** de ese archivo.

```cpp
typedef struct __attribute__((packed)) {
  uint8_t cmd;
  uint8_t seq;
} RemotePacket;
```

| Byte | Campo | Descripción |
|---|---|---|
| 0 | `cmd` | Código del comando |
| 1 | `seq` | Contador de envíos (0 a 255, luego reinicia) |

### Comandos

| Valor | Nombre | Acción |
|---|---|---|
| 1 | `CMD_PREV` | Anterior |
| 2 | `CMD_NEXT` | Siguiente |
| 3 | `CMD_VOL_UP` | Subir volumen |
| 4 | `CMD_VOL_DOWN` | Bajar volumen |
| 5 | `CMD_PLAY_STOP` | Reproducir / detener |

El valor `0` (`CMD_NINGUNO`) queda reservado como inválido.

En el receptor, el callback de recepción debe validar que el paquete mida `sizeof(RemotePacket)` antes de leerlo. Con el core 3.x su firma es `(const esp_now_recv_info_t *info, const uint8_t *data, int len)`; con el core 2.x era `(const uint8_t *mac, const uint8_t *data, int len)`.

## Personalización

**Agregar un botón**

1. Añade un valor al enum `Comando` en `remote_protocol.h`, antes de `CMD_TOTAL` (en el emisor y en el receptor).
2. Añade una fila a `BUTTONS[]` en `buttons.cpp`.
3. Añade su posición en `CRUZ[]` y su nombre en `display_ui.cpp`, su ícono en `icons.cpp` y su efecto en `LEVEL_OFFSET[]` de `led_strip.cpp`.
4. Añade el `case` correspondiente en el receptor.

**Ajustar la sensibilidad.** `SAMPLE_MS` en `buttons.cpp` define el periodo de muestreo y, con él, el tiempo de antirrebote.

## Solución de problemas

- **La pantalla dice `sin receptor`.** La MAC en `RECEIVER_MAC` está mal, el receptor está apagado o están en canales WiFi distintos.
- **La pantalla dice `sin radio`.** ESP-NOW no arrancó; el monitor serie muestra el error.
- **La MAC aparece como `00:00:00:00:00:00`.** En el core 3.x, `WiFi.macAddress()` devuelve ceros si se llama justo después de `WiFi.mode()`, porque la interfaz de red todavía no existe. Por eso `espnow_link.cpp` la lee con `esp_wifi_get_mac(WIFI_IF_STA, mac)`, que consulta directo al driver.

## Limitaciones conocidas

- El cifrado está desactivado (`encrypt = false`). Cualquier dispositivo que conozca la MAC y el formato podría enviar comandos al receptor.
- El número de secuencia se transmite, pero aún no se usa para detectar pérdidas.
- Emisor y receptor deben usar el mismo canal WiFi. Con `channel = 0` ambos usan el canal por defecto.
- El estado PLAY/STOP se lleva solo en el emisor; si el receptor se reinicia, pueden quedar desincronizados.

## Posibles mejoras

- Repetición automática al mantener presionados los botones de volumen.
- Cifrado de los paquetes con clave compartida.
- Uso del campo `seq` para detectar y registrar paquetes perdidos.
- Librería propia para compartir `remote_protocol.h` entre emisor y receptor.

## Licencia

Completar con la licencia del proyecto.
