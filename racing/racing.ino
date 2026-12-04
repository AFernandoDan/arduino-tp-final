#include <TFT_eSPI.h>

// Juego de carreras: autos que avanzan de izquierda a derecha (la pista se desplaza)
// con musica de fondo por el buzzer.

TFT_eSPI tft = TFT_eSPI();

// ======================= Configuracion =======================
#define CONFIG_PLAYER_SPEED      4      // avance de la pista (px/frame)
#define CONFIG_RIVAL_SPEED_MIN   2      // velocidad minima de los rivales
#define CONFIG_RIVAL_SPEED_MAX   4      // velocidad maxima de los rivales
#define CONFIG_MUSIC_TEMPO_MS    200    // duracion de cada nota (ms)
#define CONFIG_BUZZER_PIN        25     // GPIO del buzzer
// =============================================================

#define BTN_LEFT   32
#define BTN_RIGHT  33
#define DEBOUNCE_MS 20

#define SCREEN_WIDTH  320
#define SCREEN_HEIGHT 240

#define LANES 3
const int LANE_Y[LANES] = {40, 100, 160};
#define CAR_W 22
#define CAR_H 40
#define PLAYER_X 28

#define MAX_RIVALS 4
struct Rival {
  float x;
  int lane;
  float speed;
  bool active;
};
Rival rivals[MAX_RIVALS];

int playerLane = 1;
int prevPlayerLane = 1;
unsigned long score = 0;
bool game_over = false;

// Melodia de fondo (frecuencias en Hz)
const int MELODY[] = {262, 330, 392, 523, 392, 330, 294, 392};
const int MELODY_LEN = 8;
int noteIndex = 0;
unsigned long nextNoteAt = 0;

struct DebouncedButton {
  uint8_t pin;
  bool lastRaw;
  bool stable;
  unsigned long lastChange;

  void begin(uint8_t p) {
    pin = p;
    pinMode(pin, INPUT_PULLUP);
    lastRaw = digitalRead(pin);
    stable = lastRaw;
    lastChange = millis();
  }

  bool isPressed() {
    bool raw = digitalRead(pin);
    unsigned long now = millis();
    if (raw != lastRaw) {
      lastChange = now;
      lastRaw = raw;
    }
    if (now - lastChange >= DEBOUNCE_MS) {
      stable = lastRaw;
    }
    return stable == LOW;
  }
};

DebouncedButton btnLeft;
DebouncedButton btnRight;

void resetGame();
void handleInput();
void drawFrame();
void updateMusic();
void showEndScreen();
void spawnRival(int i, bool anywhere);

void setup() {
  btnLeft.begin(BTN_LEFT);
  btnRight.begin(BTN_RIGHT);

  pinMode(CONFIG_BUZZER_PIN, OUTPUT);
  digitalWrite(CONFIG_BUZZER_PIN, LOW);

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  resetGame();
}

void loop() {
  if (!game_over) {
    handleInput();
    drawFrame();
    updateMusic();
  } else {
    showEndScreen();
    delay(2000);
    resetGame();
  }
}

void handleInput() {
  if (btnLeft.isPressed() && playerLane > 0) {
    playerLane--;
  }
  if (btnRight.isPressed() && playerLane < LANES - 1) {
    playerLane++;
  }
}

void drawFrame() {
  char buf[24];

  // Borrar auto del jugador en su carril previo
  tft.fillRect(PLAYER_X, LANE_Y[prevPlayerLane], CAR_W, CAR_H, TFT_BLACK);

  // Borrar rivales en su posicion actual
  for (int i = 0; i < MAX_RIVALS; i++) {
    if (rivals[i].active) {
      tft.fillRect((int)rivals[i].x, LANE_Y[rivals[i].lane], CAR_W, CAR_H, TFT_BLACK);
    }
  }

  // Mover rivales (de derecha a izquierda: sensacion de avance hacia la derecha)
  for (int i = 0; i < MAX_RIVALS; i++) {
    if (!rivals[i].active) continue;
    rivals[i].x -= rivals[i].speed;
    if (rivals[i].x < -CAR_W) {
      spawnRival(i, false);
    }
  }

  // Lineas de carril
  tft.drawFastHLine(0, 90, SCREEN_WIDTH, TFT_DARKGREY);
  tft.drawFastHLine(0, 150, SCREEN_WIDTH, TFT_DARKGREY);

  // HUD
  tft.fillRect(0, 0, SCREEN_WIDTH, 24, TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextFont(2);
  tft.setCursor(4, 4);
  snprintf(buf, sizeof(buf), "SCORE %lu", score);
  tft.print(buf);

  // Auto del jugador
  tft.fillRect(PLAYER_X, LANE_Y[playerLane], CAR_W, CAR_H, TFT_CYAN);
  tft.fillRect(PLAYER_X + 4, LANE_Y[playerLane] + 8, CAR_W - 8, 8, TFT_BLACK);

  // Rivales
  for (int i = 0; i < MAX_RIVALS; i++) {
    if (rivals[i].active) {
      tft.fillRect((int)rivals[i].x, LANE_Y[rivals[i].lane], CAR_W, CAR_H, TFT_RED);
      tft.fillRect((int)rivals[i].x + 4, LANE_Y[rivals[i].lane] + 8, CAR_W - 8, 8, TFT_BLACK);
    }
  }

  // Colision: rival en el mismo carril tocando al jugador
  for (int i = 0; i < MAX_RIVALS; i++) {
    if (!rivals[i].active) continue;
    if (rivals[i].lane == playerLane &&
        rivals[i].x < PLAYER_X + CAR_W &&
        rivals[i].x + CAR_W > PLAYER_X) {
      game_over = true;
      break;
    }
  }

  prevPlayerLane = playerLane;
  score++;
  delay(16);
}

void updateMusic() {
  unsigned long now = millis();
  if (now >= nextNoteAt) {
    tone(CONFIG_BUZZER_PIN, MELODY[noteIndex], CONFIG_MUSIC_TEMPO_MS - 30);
    noteIndex = (noteIndex + 1) % MELODY_LEN;
    nextNoteAt = now + CONFIG_MUSIC_TEMPO_MS;
  }
}

void spawnRival(int i, bool anywhere) {
  rivals[i].lane = random(0, LANES);
  rivals[i].speed = random(CONFIG_RIVAL_SPEED_MIN, CONFIG_RIVAL_SPEED_MAX + 1);
  if (anywhere) {
    rivals[i].x = random(PLAYER_X + 80, SCREEN_WIDTH);
  } else {
    rivals[i].x = SCREEN_WIDTH + random(0, 120);
  }
  rivals[i].active = true;
}

void showEndScreen() {
  noTone(CONFIG_BUZZER_PIN);
  tone(CONFIG_BUZZER_PIN, 150, 400);

  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_RED, TFT_BLACK);
  tft.setTextFont(4);
  tft.setCursor(40, 80);
  tft.print("GAME OVER");

  tft.setTextFont(2);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setCursor(40, 140);
  char buf[24];
  snprintf(buf, sizeof(buf), "SCORE %lu", score);
  tft.print(buf);
}

void resetGame() {
  game_over = false;
  playerLane = 1;
  prevPlayerLane = 1;
  score = 0;
  noteIndex = 0;
  nextNoteAt = millis();

  tft.fillScreen(TFT_BLACK);
  tft.drawFastHLine(0, 90, SCREEN_WIDTH, TFT_DARKGREY);
  tft.drawFastHLine(0, 150, SCREEN_WIDTH, TFT_DARKGREY);

  for (int i = 0; i < MAX_RIVALS; i++) {
    spawnRival(i, true);
  }

  tft.fillRect(PLAYER_X, LANE_Y[playerLane], CAR_W, CAR_H, TFT_CYAN);
}
