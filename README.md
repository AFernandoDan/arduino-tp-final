# Breakout ESP32 + ILI9341

Juego estilo Breakout (rompeladrillos) para **ESP32** con pantalla **TFT ILI9341 240x320 por SPI** y dos botones para mover la paleta.

## Hardware

- Placa ESP32 (NodeMCU-32S / DOIT DevKit V1)
- Display TFT ILI9341 240x320 (SPI)
- 2 pulsadores

### Conexiones

| ILI9341 | ESP32 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| LED | 3V3 |
| CS | GPIO5 |
| RESET | GPIO4 |
| DC | GPIO27 |
| MOSI | GPIO23 |
| SCK | GPIO18 |
| MISO | GPIO19 (opcional) |

| Botón | ESP32 |
|---|---|
| Izquierda | GPIO32 → GND |
| Derecha | GPIO33 → GND |

## Dependencias

En el **Arduino IDE**:

- Gestor de placas: instalar **esp32** (Espressif).
- Gestor de librerías: instalar **Adafruit ILI9341** (arrastra **Adafruit GFX Library** y **Adafruit BusIO**).

En **terminal** con `arduino-cli`:

```bash
arduino-cli core install esp32:esp32
arduino-cli lib install "Adafruit ILI9341" "Adafruit GFX Library" "Adafruit BusIO"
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

## Probar el display

```bash
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 --upload -p /dev/ttyUSB0 test_display
arduino-cli monitor -p /dev/ttyUSB0 -c baudrate=115200
```

Debe mostrar pantallas roja, verde y azul, y luego "TFT OK" con un círculo amarillo. En el Arduino IDE: abrir `test_display/test_display.ino`, elegir la placa y subir.

## Otros sketches

- `healthcheck/`: hace parpadear un LED en GPIO2 (prueba básica de la placa).
- `test_display/`: pinta colores, texto y figuras para probar la pantalla.
