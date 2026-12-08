# Juegos ESP32 + TFT ILI9341

Juegos para **ESP32** con pantalla **TFT ILI9341 240x320 (SPI)**, **2 pulsadores** y **buzzer**.

- `arkanoid/`: Breakout (rompeladrillos).
- `racing/`: carreras (esquivar autos) con música de fondo.

## Organización de Arkanoid

`arkanoid/arkanoid.ino` inicializa el juego y coordina las pantallas y mecánicas.
Los módulos `.h` y `.cpp` de la misma carpeta separan botones, sonido, LED,
récord, pantallas y HUD, niveles, ladrillos, cápsulas, poderes, pelota y
proyectiles. Las constantes generales y los pines están en
`arkanoid/configuracion.h`; los pines del display permanecen en
`arkanoid/build_opt.h`.

## Hardware (común a ambos juegos)

- Placa ESP32 (NodeMCU-32S / DOIT DevKit V1)
- Display TFT ILI9341 240x320 (SPI)
- 2 pulsadores
- Buzzer piezoeléctrico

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

| Botón / Buzzer | ESP32 |
|---|---|
| Pulsador izquierdo / arriba | GPIO32 → GND |
| Pulsador derecho / abajo | GPIO33 → GND |
| Buzzer (+) | GPIO25 |
| Buzzer (−) | GND |

## Dependencias

En el **Arduino IDE**:

- Gestor de placas: instalar **esp32** (Espressif).
- Gestor de librerías: instalar **TFT_eSPI** (Bodmer).
- Driver USB: si no aparece el puerto, instalar el **CP210x VCP** (Silicon Labs).

La configuración de pines del display está versionada en el `build_opt.h` de cada juego (no hace falta editar la librería en `Arduino/libraries`).

En **terminal** con `arduino-cli`:

```bash
arduino-cli core install esp32:esp32
arduino-cli lib install "TFT_eSPI"
```

## Compilar y subir

### Arduino IDE

1. Abrir `arkanoid/arkanoid.ino` o `racing/racing.ino`.
2. Placa: **NodeMCU-32S** (o ESP32 Dev Module).
3. Puerto del ESP32 (ej. `/dev/ttyUSB0`) y subir.

### Terminal (`arduino-cli`)

#### Linux

Arkanoid:
```bash
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 --output-dir arkanoid/build --upload -p /dev/ttyUSB0 arkanoid
```

Racing:
```bash
arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1 --output-dir racing/build --upload -p /dev/ttyUSB0 racing
```

#### Windows (Git Bash)

Desde la carpeta raíz del proyecto, usando el `arduino-cli.exe` incluido en Arduino IDE:

Arkanoid:
```bash
"/c/Users/Vaqui/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" compile --fqbn esp32:esp32:esp32doit-devkit-v1 --output-dir arkanoid/build --upload -p COM3 arkanoid
```

Racing:
```bash
"/c/Users/Vaqui/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" compile --fqbn esp32:esp32:esp32doit-devkit-v1 --output-dir racing/build --upload -p COM3 racing
```

Reemplazar `COM3` por el puerto de la placa y ajustar la ruta de `arduino-cli.exe` si Arduino IDE está instalado en otra ubicación. Cada juego guarda sus archivos compilados en su propia carpeta `build`.

También están las tareas de VS Code **"Compilar Arkanoid"**, **"Compilar y subir Arkanoid"**, **"Compilar Racing"** y **"Compilar y subir Racing"**.

## Pruebas automáticas de Arkanoid

Las pruebas en `tests/arkanoid/` ejecutan el código real de `niveles.cpp` y `pelota.cpp` en la
computadora, sin pantalla ni placa. Comprueban diseños y tipos de ladrillos,
temporizador, bonificaciones y algunos comportamientos de pelota y multiball.
No sustituyen las pruebas manuales del juego en el ESP32.

Se necesitan Python 3 y un compilador C++ instalado (`g++`, `clang++` o `zig`).
Abrir una terminal que no sea Git Bash y ejecutar el comando correspondiente
desde la raíz del proyecto:

**Windows (Símbolo del sistema / CMD):**

```cmd
py tests/arkanoid/run_tests.py --compiler g++
```

**Linux (terminal con `sh`):**

```sh
python3 tests/arkanoid/run_tests.py --compiler g++
```

Para usar otro compilador, reemplazar `g++` por su nombre o ruta; también se
puede establecer la variable de entorno `CXX`. El script crea el ejecutable en
una carpeta temporal y lo elimina al terminar. El archivo de compatibilidad
`tests/arkanoid/support/Arduino.h` solo se usa en estas pruebas y no modifica el
firmware. El tamaño de `unsigned long` puede variar entre la computadora y el
ESP32; las pruebas no reemplazan la validación en la placa.

## Simular en Wokwi

1. Compilar el juego (genera `<juego>/build/<juego>.ino.bin`).
2. F1 → **Wokwi: Select Config File** → elegir `arkanoid/wokwi.toml` o `racing/wokwi.toml`.
3. **Wokwi: Start Simulator**.

## Configuración

`arkanoid/configuracion.h`:
| Parámetro | Descripción |
|---|---|
| `CONFIG_BALL_SPEED_BASE` | Velocidad base de la pelota |
| `CONFIG_PADDLE_SPEED` | Velocidad de la paleta |
| `CONFIG_BUZZER_PIN` | Pin del buzzer |

Los patrones de sonido de Arkanoid, incluida la frecuencia y duración del impacto,
se encuentran en `arkanoid/sonido.cpp` (`sndImpact`).

`racing/racing.ino`:
| Parámetro | Descripción |
|---|---|
| `CONFIG_PLAYER_SPEED` | Avance de la pista |
| `CONFIG_RIVAL_SPEED_MIN/MAX` | Velocidad de los autos rivales |
| `CONFIG_MUSIC_TEMPO_MS` | Tempo de la música de fondo |
| `CONFIG_BUZZER_PIN` | Pin del buzzer |

## Sketches de prueba

- `healthcheck/`: parpadea un LED en GPIO2 (prueba básica de la placa).
- `test_display/`: pinta colores, texto y figuras (prueba del display).
- `test_buzzer/`: barrido de frecuencias para hallar la resonancia del buzzer.

## Hacer el buzzer más fuerte

Un piezo pasivo directo del GPIO suena bajo (~3.3 V). Opciones:

1. **Frecuencia de resonancia**: ajustar la frecuencia de `sndImpact` en `arkanoid/sonido.cpp` o usar `test_buzzer` para encontrar el pico (2–4 kHz).
2. **Driver con transistor a 5 V**: `GPIO25 → R 1kΩ → Base` (NPN 2N2222/BC337) o Gate (MOSFET 2N7000/AO3400); `Emisor/Source → GND`; `Buzzer(+) → 5 V (VIN)`; `Buzzer(−) → Colector/Drain`. MOSFET: `10kΩ` Gate→GND.
3. **Buzzer activo o módulo amplificador** (ej. PAM8302 + parlante).

> Si el buzzer es activo (oscilador propio), la frecuencia no cambia el volumen; conviene la opción 2 o 3.
