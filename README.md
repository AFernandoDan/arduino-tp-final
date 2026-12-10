# Juegos ESP32 + TFT ILI9341

El proyecto consiste en el desarrollo de dos videojuegos interactivos sobre una plataforma basada en microcontroladores ESP32: una implementación de Arkanoid y un juego de carreras. Ambos utilizan una pantalla TFT para la representación gráfica y controles físicos para la interacción con el usuario, incorporando además efectos sonoros mediante un buzzer. El desarrollo integra programación en C++, electrónica digital, manejo de periféricos y diseño de interfaces, complementados con esquemas de conexión, simulación y pruebas automatizadas.

Juegos para **ESP32** con pantalla **TFT ILI9341 240x320 (SPI)**, pulsadores y buzzer. Arkanoid también incorpora un potenciómetro y un LED RGB.

- `arkanoid/`: Breakout (rompeladrillos).
- `racing/`: carreras (esquivar autos) con música de fondo.

## Organización de Arkanoid

`arkanoid/arkanoid.ino` inicializa el juego y coordina las pantallas y mecánicas.
Los módulos `.h` y `.cpp` de la misma carpeta separan botones, volante, sonido, LED,
récord, pantallas y HUD, niveles, ladrillos, cápsulas, poderes, pelota y
proyectiles. Las constantes generales y los pines están en
`arkanoid/configuracion.h`; los pines del display permanecen en
`arkanoid/build_opt.h`.

## Hardware

- Placa ESP32 (NodeMCU-32S / DOIT DevKit V1)
- Display TFT ILI9341 240x320 (SPI)
- 2 pulsadores
- Buzzer piezoeléctrico
- Cable USB Micro para alimentación y programación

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
| Pulsador izquierdo / abajo | GPIO32 → GND |
| Pulsador derecho / arriba | GPIO33 → GND |
| Buzzer (+) | GPIO25 |
| Buzzer (−) | GND |

### Hardware adicional de Arkanoid

Arkanoid utiliza además dos pulsadores para acción y pausa, un LED RGB y un
potenciómetro de 10 kΩ como control «Volante». La compensación predeterminada
está ajustada inicialmente para un A10K; un potenciómetro lineal puede requerir
otro valor de curva.

| Componente | ESP32 |
|---|---|
| Pulsador de acción | GPIO26 → GND |
| Pulsador de pausa | GPIO27 → GND |
| Potenciómetro, un extremo | 3V3 |
| Potenciómetro, otro extremo | GND |
| Potenciómetro, terminal central (cursor) | GPIO34 |
| LED RGB, cátodo común | GND |
| LED RGB, rojo / verde / azul | GPIO13 / GPIO16 / GPIO17, cada uno con una resistencia de 220 Ω |

Conectar el potenciómetro a **3,3 V, no a 5 V**, para no superar la tensión
admitida por la entrada del ESP32. GPIO34 es una entrada analógica ADC1. Si el sentido de giro resulta
contrario al deseado, se pueden intercambiar los dos cables de los extremos,
manteniendo el cursor en GPIO34.

### Controles de Arkanoid

Antes de iniciar, reiniciar o volver a jugar una partida, aparece la pantalla
de selección de control. Usá izquierda/derecha para elegir, acción para
confirmar y pausa para cancelar y volver a la pantalla anterior.

- **Botones:** izquierda y derecha mueven la paleta mientras se mantienen pulsados.
- **Volante:** girar el potenciómetro posiciona la paleta en el campo.

En ambos modos, los botones siguen disponibles para navegar por los menús,
lanzar o liberar la pelota, disparar el láser y pausar. El modo elegido se
mantiene hasta elegir otro, pero no se guarda al apagar o reiniciar el ESP32:
al encenderlo se vuelve a proponer Botones.

Para calibrar el volante en la placa, los extremos de lectura se pueden ajustar
mediante `VOLANTE_ADC_MIN` y `VOLANTE_ADC_MAX` en `arkanoid/configuracion.h`.
`VOLANTE_CURVA` permite compensar la respuesta no lineal de un potenciómetro
A10K: el valor inicial es 2.5; 1.0 desactiva la compensación. Un valor mayor
desplaza la paleta más a la izquierda para una misma lectura intermedia.

## Armado y esquemático

### Esquemático

![Esquemático de conexiones](assets/esquematico.png)

### Armado

![Armado 1](assets/armado_1.png)

![Armado 2](assets/armado_2.png)

![Armado 3](assets/armado_3.png)

## Dependencias

En el **Arduino IDE**:

- Gestor de placas: instalar **esp32** (Espressif).
- Gestor de librerías: instalar **TFT_eSPI** (Bodmer).
- Driver USB: si no aparece el puerto, instalar el **CP210x VCP** (Silicon Labs).

La configuración de pines del display está versionada en el `build_opt.h` de cada juego.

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
"/c/Users/TU_USUARIO/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" compile --fqbn esp32:esp32:esp32doit-devkit-v1 --output-dir arkanoid/build --upload -p COM3 arkanoid
```

Racing:
```bash
"/c/Users/TU_USUARIO/AppData/Local/Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe" compile --fqbn esp32:esp32:esp32doit-devkit-v1 --output-dir racing/build --upload -p COM3 racing
```

Reemplazar `COM3` por el puerto de la placa y ajustar la ruta de `arduino-cli.exe` si Arduino IDE está instalado en otra ubicación.

Se configuraron tareas de VS Code **"Compilar y subir"** ambos juegos.

## Pruebas automáticas de Arkanoid

Las pruebas en `tests/arkanoid/` ejecutan el código real de `niveles.cpp`, `pelota.cpp` y `poderes.cpp` en la
computadora, sin pantalla ni placa. Comprueban diseños y tipos de ladrillos,
temporizador, bonificaciones y algunos comportamientos de pelota y multiball.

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
`tests/arkanoid/support/Arduino.h` solo se usa en estas pruebas. El tamaño de `unsigned long` puede variar entre la computadora y el
ESP32.

## Simular en Wokwi

1. Compilar el juego (genera `<juego>/build/<juego>.ino.bin`).
2. F1 → **Wokwi: Select Config File** → elegir `arkanoid/wokwi.toml` o `racing/wokwi.toml`.
3. **Wokwi: Start Simulator**.

## Configuración

`arkanoid/configuracion.h`:
| Parámetro | Descripción |
|---|---|
| `CONFIG_BALL_SPEED_BASE` | Valor inicial de velocidad de la pelota; al comenzar una partida se reemplaza según la dificultad y el nivel |
| `CONFIG_PADDLE_SPEED` | Velocidad de la paleta |
| `CONFIG_BUZZER_PIN` | Pin del buzzer |

Los patrones de sonido de Arkanoid, incluida la frecuencia y duración del impacto,
se encuentran en `arkanoid/sonido.cpp` (`sndImpact`).
Las velocidades por dificultad están en `DIFFICULTY_SPEED`, en
`arkanoid/arkanoid.ino`; `prepareBall()` también las ajusta según el nivel.

`racing/racing.ino`:
| Parámetro | Descripción |
|---|---|
| `CONFIG_PLAYER_SPEED` | Constante definida para el avance de la pista, pero actualmente sin uso en la lógica |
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
