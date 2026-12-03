# ESP32 Remote Control por ESP-NOW

Control remoto inalámbrico basado en una ESP32-S3 SuperMini. El **emisor** tiene cinco botones, una pantalla OLED y una tira LED. Detecta las pulsaciones y las transmite por **ESP-NOW** al reproductor del árbol ([`treePlayer`](../treePlayer)), que ejecuta la acción correspondiente: siguiente, anterior, subir volumen, bajar volumen y pausar/reanudar.

Este repositorio contiene solo el emisor. El receptor es `treePlayer`, y él define qué comandos existen: `remote_protocol.h` es una copia de `treePlayer/remote_protocol.h` (ver [Protocolo](#protocolo)).

## Características

- Cinco botones: anterior, siguiente, volumen +, volumen − y play/stop (envía pausa o reanudar).
- Reproducir una pista concreta desde el monitor serie (`pista N`).
- Detección de **flanco de bajada** con antirrebote por software.
- Comandos también desde el monitor serie.
- Pantalla OLED con el comando presionado y el estado del envío.
- Tira de 5 LEDs RGB que cambia de color continuamente y hace un arcoíris con cada comando enviado.
- Arquitectura modular basada en tareas y colas de FreeRTOS.
- Comunicación directa entre placas, sin router ni WiFi.
- Paquete de 4 bytes con número de secuencia para detectar pérdidas.

## Cómo funciona

```
Botones ──┐                               ┌─> cola -> [radio_task] -> ESP-NOW -> receptor
          ├─> command_submit() ──────────┤
Serial ───┘   (command_bus)               └─> estado compartido -> [pantalla] y [tira LED]
```

1. `buttons_task` muestrea los cinco pines cada 10 ms. Una pulsación se acepta solo si la lectura se mantiene estable en dos muestras consecutivas y el estado pasó de `HIGH` a `LOW`.
2. `serial_task` lee líneas del monitor serie y las traduce a comandos.
3. Ambos llaman a `command_submit()` (`command_bus.cpp`), que actualiza el estado compartido (último comando, hora y si está en PLAY o STOP), traduce la acción a un comando del árbol (`RemoteCmd`) y lo deja en una cola. PLAY/STOP alterna el estado y envía `REMOTE_CMD_PAUSE` o `REMOTE_CMD_RESUME`.
4. `radio_task` (`espnow_link.cpp`) espera en la cola, arma el paquete y lo envía por ESP-NOW. El callback de envío registra si el receptor confirmó.
5. La pantalla y la tira LED leen el estado compartido y el estado del envío en sus propias tareas.

## Estructura del proyecto

```
esp_remote/
├── esp_remote.ino            Punto de entrada: crea la cola e inicia los módulos
├── comando.h                 Acciones locales (botones, pantalla, tira LED)
├── remote_protocol.h         Copia del protocolo de treePlayer (no editar aquí)
├── buttons.h / .cpp          Lectura de botones, antirrebote y detección de flanco
├── serial_input.h / .cpp     Comandos escritos en el monitor serie
├── command_bus.h / .cpp      Punto único de entrada de comandos y estado compartido
├── espnow_link.h / .cpp      Inicialización de ESP-NOW, envío y estado de la entrega
├── display_ui.h / .cpp       Pantalla OLED
├── icons.h / .cpp            Íconos de 32×32 de cada comando
└── led_strip.h / .cpp        Efecto de la tira LED
```

## Hardware

- 1 × ESP32-S3 SuperMini (emisor). El receptor es la placa de `treePlayer`.
- 5 × pulsadores normalmente abiertos.
- 1 × OLED SSD1306 de 0.96" por I2C.
- 1 × tira de 5 LEDs RGB direccionables (WS2812 / NeoPixel).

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

5 LEDs (`STRIP_COUNT`) con datos en **GPIO 11** (`STRIP_PIN`), tipo `NEO_GRB` (`STRIP_TYPE`) y brillo 60 de 255 (`BRIGHTNESS`), todo en `led_strip.cpp`.

- **En reposo:** los LEDs recorren el círculo de colores lentamente (una vuelta cada 12 s, `IDLE_CYCLE_MS`), con un pequeño desfase entre ellos.
- **Al enviar un comando** (botón o serie): arcoíris completo girando rápido sobre la tira durante 1.5 s (`RAINBOW_MS`). Otro comando lo reinicia. Al terminar, vuelve al color de reposo en el que estaba.

### Comandos por el monitor serie

A 115200 baudios, con fin de línea activado. No distingue mayúsculas.

| Comando | Palabras aceptadas |
|---|---|
| Anterior | `prev`, `izq`, `izquierda` |
| Siguiente | `next`, `der`, `derecha` |
| Volumen + | `up`, `arriba` |
| Volumen − | `down`, `abajo` |
| Play / Stop | `play`, `stop`, `centro` |
| Reproducir `/MP3/NNNN.mp3` | `pista N`, `track N` (N de 1 a 9999) |

## Requisitos de software

- Arduino IDE 2.x (o PlatformIO).
- Core de Espressif para ESP32, versión **3.x** (probado con 3.3.12).
- Librerías: Adafruit GFX, Adafruit SSD1306 y Adafruit NeoPixel.
- En la placa ESP32-S3, activar **USB CDC On Boot** para ver el monitor serie por USB.

## Puesta en marcha

1. **Receptor.** Carga `treePlayer` y abre su monitor serie a 115200 baudios. Al arrancar imprime su MAC: `ESP-NOW ready. Tree player MAC (RECEIVER_MAC on the remote): A4:CF:12:34:56:78`.
2. **Emisor.** En `esp_remote.ino`, escribe esa MAC en `RECEIVER_MAC` (el valor `AA:BB:CC:DD:EE:FF` que trae es solo de ejemplo):

   ```cpp
   static const uint8_t RECEIVER_MAC[6] = { 0xA4, 0xCF, 0x12, 0x34, 0x56, 0x78 };
   ```

3. Carga el sketch `esp_remote/` en la placa emisora. Al arrancar imprime su propia MAC (`MAC de este emisor: ...`), útil si el receptor filtra por emisor.
4. Presiona un botón. La pantalla debe mostrar `recibido` y el monitor serie del árbol, `Remote: command ...`.

## Protocolo

ESP-NOW solo transporta bytes, así que el formato está en `remote_protocol.h`. **`treePlayer` es la fuente de verdad:** solo existen por ESP-NOW los comandos que el reproductor implementa. El archivo de este repositorio es una copia idéntica de `treePlayer/remote_protocol.h`; si cambia allá, se vuelve a copiar aquí.

```cpp
typedef struct __attribute__((packed)) {
  uint8_t cmd;   // RemoteCmd
  uint8_t seq;
  int16_t arg;
} RemotePacket;
```

| Byte | Campo | Descripción |
|---|---|---|
| 0 | `cmd` | Código del comando |
| 1 | `seq` | Contador de envíos (0 a 255, luego reinicia); lo pone `espnow_link` |
| 2-3 | `arg` | Argumento (`int16_t`, little-endian): número de pista en `PLAY_TRACK`, 0 en los demás |

### Comandos

| Valor | Nombre | Acción en el árbol | Origen en el control |
|---|---|---|---|
| 1 | `REMOTE_CMD_NEXT` | Siguiente | Botón SIG |
| 2 | `REMOTE_CMD_PREV` | Anterior | Botón ANT |
| 3 | `REMOTE_CMD_PAUSE` | Pausar | Botón PLAY, al pasar a STOP |
| 4 | `REMOTE_CMD_RESUME` | Reanudar | Botón PLAY, al pasar a PLAY |
| 5 | `REMOTE_CMD_VOLUME_UP` | Subir volumen | Botón VOL+ |
| 6 | `REMOTE_CMD_VOLUME_DOWN` | Bajar volumen | Botón VOL− |
| 7 | `REMOTE_CMD_PLAY_TRACK` | Reproducir la pista `arg` | Serie: `pista N` |

El valor `0` queda reservado como inválido. El árbol ignora paquetes de otro tamaño y códigos desconocidos.

Las acciones de los botones (`Comando`, en `comando.h`) son locales: alimentan la pantalla y la tira LED, y `command_bus.cpp` las traduce a `RemoteCmd`. `CMD_PLAY_STOP` no existe en el protocolo.

## Personalización

**Agregar un botón**

1. El comando debe existir en `treePlayer`. Si no existe, primero se agrega allá (ver su README) y se copia `remote_protocol.h` aquí.
2. Añade un valor al enum `Comando` en `comando.h`, antes de `CMD_TOTAL`.
3. Añade una fila a `BUTTONS[]` en `buttons.cpp` y su traducción a `RemoteCmd` en `command_submit()` (`command_bus.cpp`).
4. Añade su posición en `CRUZ[]` y su nombre en `display_ui.cpp`, y su ícono en `icons.cpp`.

**Ajustar la sensibilidad.** `SAMPLE_MS` en `buttons.cpp` define el periodo de muestreo y, con él, el tiempo de antirrebote.

## Solución de problemas

- **La pantalla dice `sin receptor`.** La MAC en `RECEIVER_MAC` está mal, el receptor está apagado o están en canales WiFi distintos.
- **La pantalla dice `sin radio`.** ESP-NOW no arrancó; el monitor serie muestra el error.
- **La MAC aparece como `00:00:00:00:00:00`.** En el core 3.x, `WiFi.macAddress()` devuelve ceros si se llama justo después de `WiFi.mode()`, porque la interfaz de red todavía no existe. Por eso `espnow_link.cpp` la lee con `esp_wifi_get_mac(WIFI_IF_STA, mac)`, que consulta directo al driver.

## Limitaciones conocidas

- El cifrado está desactivado (`encrypt = false`). Cualquier dispositivo que conozca la MAC y el formato podría enviar comandos al receptor.
- El número de secuencia se transmite, pero aún no se usa para detectar pérdidas.
- Emisor y receptor deben usar el mismo canal WiFi. Con `channel = 0` ambos usan el canal por defecto.
- El estado PLAY/STOP se lleva solo en el emisor y arranca en PLAY porque el árbol reproduce la pista 1 al encender. Si el árbol se reinicia (o se pausa desde su consola), quedan desincronizados; se corrige presionando PLAY una vez más.

## Posibles mejoras

- Repetición automática al mantener presionados los botones de volumen.
- Cifrado de los paquetes con clave compartida.
- Uso del campo `seq` para detectar y registrar paquetes perdidos.
- Librería propia para compartir `remote_protocol.h` entre emisor y receptor en lugar de copiarlo.

## Licencia

Completar con la licencia del proyecto.
