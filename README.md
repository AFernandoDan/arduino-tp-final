# Breakout ESP32 + ILI9341

Juego estilo Breakout (rompeladrillos) para **ESP32** con pantalla **TFT ILI9341 240x320 por SPI** y dos botones para mover la paleta.

## Hardware

- Placa ESP32 (NodeMCU-32S / DOIT DevKit V1)
- Display TFT ILI9341 240x320 (SPI)
- 2 pulsadores
- Buzzer piezoeléctrico (suena en los impactos)

### Conexiones

| ILI9341 | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| LED | 3V3 |
| CS | GPIO15 |
| RESET | GPIO4 |
| DC | GPIO2 |
| MOSI | GPIO23 |
| SCK | GPIO18 |
| MISO | GPIO19 (opcional) |

| Botón | ESP32 |
|---|---|
| Izquierda | GPIO32 → GND |
| Derecha | GPIO33 → GND |
| Buzzer (+) | GPIO25 |
| Buzzer (−) | GND |

## Dependencias

En el **Arduino IDE**:

- Gestor de placas: instalar **esp32** (Espressif).
- Gestor de librerías: instalar **TFT_eSPI** (Bodmer).
- Driver USB: si no aparece el puerto, instalar el **CP210x VCP** (Silicon Labs).

La configuración de pines del display está versionada en `build_opt.h`, en la carpeta del sketch. No hace falta editar la librería en `Arduino/libraries`.

En **terminal** con `arduino-cli`:

```bash
arduino-cli core install esp32:esp32
arduino-cli lib install "TFT_eSPI"
```

## Compilar y subir

### Arduino IDE

1. Placa: **NodeMCU-32S** (o ESP32 Dev Module).
2. Puerto: el del ESP32 (ej. `/dev/ttyUSB0`).
3. Compilar y subir.

### Terminal (`arduino-cli`)

```bash
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 .
arduino-cli upload -p /dev/ttyUSB0 --fqbn esp32:esp32:esp32doit-devkit-v1 .
```

O todo en un paso:

```bash
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 --upload -p /dev/ttyUSB0 .
```

## Configuración del juego

Parámetros en `arduino-tp-final.ino` (bloque "Configuración"):

| Parámetro | Descripción |
|---|---|
| `CONFIG_BALL_SPEED_BASE` | Velocidad base de la pelota (px/frame) |
| `CONFIG_PADDLE_SPEED` | Velocidad de la paleta / tabla deslizante |
| `CONFIG_BUZZER_PIN` | GPIO del buzzer (25) |
| `CONFIG_BUZZER_FREQ` | Frecuencia del beep (Hz) |
| `CONFIG_BUZZER_MS` | Duración del beep (ms) |

El buzzer suena en cada impacto (paleta o ladrillo).

## Probar el display

```bash
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 --upload -p /dev/ttyUSB0 test_display
arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200
```

Debe mostrar pantallas roja, verde y azul, y luego "TFT OK" con un círculo amarillo. En el Arduino IDE: abrir `test_display/test_display.ino`, elegir la placa y subir.

## Hacer el buzzer más fuerte

Un piezo pasivo alimentado directo del GPIO suena bajo porque la excursión es de solo ~3.3 V. Opciones, de más simple a más efectiva:

1. **Sintonizar la frecuencia de resonancia** (gratis): los piezo suenan más fuerte cerca de su frecuencia de resonancia (suele estar entre **2 y 4 kHz**). Probá subir `CONFIG_BUZZER_FREQ` a 2500–3500 Hz. Si querés, armamos un sketch de barrido para encontrar el punto más fuerte.

2. **Manejar el buzzer con 5 V mediante un transistor** (recomendado). El GPIO solo controla la base/gate:
   - Transistor NPN (2N2222 / BC337) o MOSFET lógico (2N7000 / AO3400).
   - `GPIO25 → R 1kΩ → Base` (o Gate)
   - `Emisor/Source → GND`
   - `Buzzer (+) → 5 V (pin VIN del ESP32)`
   - `Buzzer (−) → Colector/Drain`
   - MOSFET: agregar `10kΩ` entre Gate y GND. Opcional: `100Ω` en serie con el buzzer.
   El código **no cambia**: sigue manejando `CONFIG_BUZZER_PIN`.

3. **Usar un buzzer activo o un módulo con driver/amplificador**: un módulo activo trae su propio oscilador y suena más; o un pequeño amplificador (ej. PAM8302) con parlante para mucho más volumen.

4. **Varios buzzers en paralelo** (mismos dos cables): suma nivel sonoro.

5. **Acoplamiento acústico**: montar el piezo en una pequeña caja/cavidad suele aumentar el volumen percibido.

> Si el buzzer es **activo** (con oscilador propio), `tone()` solo lo prende/apaga y la frecuencia no cambia el volumen; en ese caso conviene el punto 2 o 3.

## Otros sketches

- `healthcheck/`: hace parpadear un LED en GPIO2 (prueba básica de la placa).
- `test_display/`: pinta colores, texto y figuras para probar la pantalla.
