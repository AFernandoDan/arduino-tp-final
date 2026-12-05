#include <TFT_eSPI.h>

// TFT_eSPI toma el controlador ILI9341 y los pines definidos en build_opt.h.
TFT_eSPI tft = TFT_eSPI();

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define PADDLE_WIDTH 64
#define PADDLE_HEIGHT 6
#define PADDLE_Y (SCREEN_HEIGHT - 22)

#define BALL_SIZE ballRadius

// ======================= Configuración =======================
#define CONFIG_BALL_SPEED_BASE   2.0f   // Velocidad base de la pelota (px/frame)
#define CONFIG_PADDLE_SPEED      6      // Velocidad de la paleta / tabla deslizante
#define CONFIG_BUZZER_PIN        25     // GPIO del buzzer de impacto
#define CONFIG_BUZZER_FREQ       2700   // Frecuencia del beep (Hz) - cercana a la resonancia
#define CONFIG_BUZZER_MS         40     // Duración del beep (ms)
// =============================================================

#define BALL_SPEED   CONFIG_BALL_SPEED_BASE
#define PADDLE_SPEED CONFIG_PADDLE_SPEED

#define BRICK_ROWS 4
#define BRICK_COLUMNS 8
#define BRICK_WIDTH 34
#define BRICK_HEIGHT 14
#define BRICK_GAP 4
#define BRICK_OFFSET_X 12
#define BRICK_OFFSET_Y 34
#define HUD_HEIGHT 30
#define INITIAL_LIVES 3
#define BRICK_POINTS 10

#define BTN_LEFT 32
#define BTN_RIGHT 33
#define BTN_ACTION 26
#define BTN_PAUSE 27
#define DEBOUNCE_MS 20

const uint16_t BRICK_COLORS[BRICK_ROWS] = {
  TFT_RED, TFT_GREEN, TFT_BLUE, TFT_PURPLE
};

// Cada byte representa una fila de ocho ladrillos; agregar niveles aqui.
const uint8_t LEVELS[][BRICK_ROWS] = {
  { 0xff, 0xff, 0xff, 0xff },
  { 0x81, 0xc3, 0xe7, 0xff },
  { 0xff, 0x5a, 0xa5, 0x7e }
};
const int LEVEL_COUNT = sizeof(LEVELS) / sizeof(LEVELS[0]);
const float DIFFICULTY_SPEED[] = { 1.6f, 2.0f, 2.4f };
const int DIFFICULTY_RADIUS[] = { 7, 6, 5 };
const char *const DIFFICULTY_NAMES[] = { "Facil", "Normal", "Dificil" };
int difficulty = 1;
int difficultySelection = 1;
int ballRadius = 6;
int currentLevel = 0;
bool levelCleared = false;

float ball_x, ball_y;
float prev_ball_x, prev_ball_y;
float ball_speed_x = BALL_SPEED;
float ball_speed_y = -BALL_SPEED;

int paddle_x, paddle_y;
int prev_paddle_x;

enum BrickType { EMPTY, NORMAL, RESISTANT_2, RESISTANT_3, INDESTRUCTIBLE, EXPLOSIVE };
struct Brick {
  BrickType type;
  uint8_t hits;
};
Brick bricks[BRICK_COLUMNS][BRICK_ROWS];
int lastBrickX = -1, lastBrickY = -1;

bool game_over = false;
bool win = false;
int lives = INITIAL_LIVES;
int score = 0;
int sessionRecord = 0;
bool waitingForLaunch = true;

struct DebouncedButton {
  uint8_t pin;
  bool lastRaw;
  bool stable;
  bool pressedEvent;
  unsigned long lastChange;

  void begin(uint8_t p) {
    pin = p;
    pinMode(pin, INPUT_PULLUP);
    lastRaw = digitalRead(pin);
    stable = lastRaw;
    pressedEvent = false;
    lastChange = millis();
  }

  // Pressed when the pin is LOW (button wired to GND, INPUT_PULLUP).
  void update() {
    bool raw = digitalRead(pin);
    unsigned long now = millis();
    if (raw != lastRaw) {
      lastChange = now;
      lastRaw = raw;
    }
    pressedEvent = false;
    if (now - lastChange >= DEBOUNCE_MS) {
      pressedEvent = stable == HIGH && lastRaw == LOW;
      stable = lastRaw;
    }
  }

  bool isPressed() { return stable == LOW; }
  bool wasPressed() { return pressedEvent; }
};

DebouncedButton btnLeft;
DebouncedButton btnRight;
DebouncedButton btnAction;
DebouncedButton btnPause;

enum Screen { MAIN_MENU, DIFFICULTY_MENU, PLAYING, PAUSE_MENU, CONFIRM_MENU, LEVEL_TRANSITION, END_MENU };
Screen screen = MAIN_MENU;
int mainSelection = 0;
int pauseSelection = 0;
int confirmSelection = 1; // No
int endSelection = 0;

void buzzerInit() {
  pinMode(CONFIG_BUZZER_PIN, OUTPUT);
  digitalWrite(CONFIG_BUZZER_PIN, LOW);
}

void buzzerImpact() {
  tone(CONFIG_BUZZER_PIN, CONFIG_BUZZER_FREQ, CONFIG_BUZZER_MS);
}

void resetGame();
void handleGameplay();
void moveBall();
void drawGame();
void drawBricks();
void showEndScreen();
void drawMainMenu();
void drawPauseMenu();
void drawConfirmation();
void restoreGameScreen();
void drawHud();
void prepareBall();
void drawDifficultyMenu();
void drawLevelTransition();
void loadLevel();
void drawBrick(int x, int y);
void hitBrick(int x, int y);
void checkLevelCleared();

void setup() {
  btnLeft.begin(BTN_LEFT);
  btnRight.begin(BTN_RIGHT);
  btnAction.begin(BTN_ACTION);
  btnPause.begin(BTN_PAUSE);
  buzzerInit();

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  drawMainMenu();
}

void loop() {
  btnLeft.update();
  btnRight.update();
  btnAction.update();
  btnPause.update();

  if (screen == MAIN_MENU) {
    if (btnLeft.wasPressed() || btnRight.wasPressed()) {
      mainSelection = 1 - mainSelection;
      buzzerImpact();
      drawMainMenu();
    } else if (btnAction.wasPressed()) {
      if (mainSelection == 0) {
        resetGame();
        screen = PLAYING;
      } else {
        difficultySelection = difficulty;
        screen = DIFFICULTY_MENU;
        drawDifficultyMenu();
      }
    }
  } else if (screen == DIFFICULTY_MENU) {
    if (btnPause.wasPressed()) {
      screen = MAIN_MENU;
      drawMainMenu();
    } else if (btnLeft.wasPressed() || btnRight.wasPressed()) {
      difficultySelection = (difficultySelection + (btnLeft.wasPressed() ? 2 : 1)) % 3;
      buzzerImpact();
      drawDifficultyMenu();
    } else if (btnAction.wasPressed()) {
      difficulty = difficultySelection;
      screen = MAIN_MENU;
      drawMainMenu();
    }
  } else if (screen == PLAYING) {
    if (btnPause.wasPressed()) {
      noTone(CONFIG_BUZZER_PIN);
      pauseSelection = 0;
      screen = PAUSE_MENU;
      drawPauseMenu();
      return;
    }
    handleGameplay();
    drawGame();
    if (game_over) {
      if (score > sessionRecord) sessionRecord = score;
      endSelection = 0;
      screen = END_MENU;
      showEndScreen();
    } else if (levelCleared) {
      screen = LEVEL_TRANSITION;
      drawLevelTransition();
    }
  } else if (screen == PAUSE_MENU) {
    if (btnLeft.wasPressed() || btnRight.wasPressed()) {
      pauseSelection = (pauseSelection + (btnLeft.wasPressed() ? 2 : 1)) % 3;
      buzzerImpact();
      drawPauseMenu();
    } else if (btnAction.wasPressed()) {
      if (pauseSelection == 0) {
        screen = PLAYING;
        restoreGameScreen();
      } else {
        confirmSelection = 1;
        screen = CONFIRM_MENU;
        drawConfirmation();
      }
    }
  } else if (screen == CONFIRM_MENU) {
    if (btnPause.wasPressed()) {
      screen = PAUSE_MENU;
      drawPauseMenu();
    } else if (btnLeft.wasPressed() || btnRight.wasPressed()) {
      confirmSelection = 1 - confirmSelection;
      buzzerImpact();
      drawConfirmation();
    } else if (btnAction.wasPressed()) {
      if (confirmSelection == 1) {
        screen = PAUSE_MENU;
        drawPauseMenu();
      } else if (pauseSelection == 1) {
        resetGame();
        screen = PLAYING;
      } else {
        screen = MAIN_MENU;
        drawMainMenu();
      }
    }
  } else if (screen == LEVEL_TRANSITION) {
    if (btnAction.wasPressed()) {
      currentLevel++;
      loadLevel();
      screen = PLAYING;
    }
  } else if (screen == END_MENU) {
    if (win && btnAction.wasPressed()) {
      screen = MAIN_MENU;
      drawMainMenu();
    } else if (!win && (btnLeft.wasPressed() || btnRight.wasPressed())) {
      endSelection = 1 - endSelection;
      buzzerImpact();
      showEndScreen();
    } else if (!win && btnAction.wasPressed()) {
      if (endSelection == 0) {
        resetGame();
        screen = PLAYING;
      } else {
        screen = MAIN_MENU;
        drawMainMenu();
      }
    }
  }
  delay(1);
}

void drawMainMenu() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("ARKANOID", SCREEN_WIDTH / 2, 8, 4);
  char recordText[32];
  snprintf(recordText, sizeof(recordText), "Record: %d", sessionRecord);
  tft.drawCentreString(recordText, SCREEN_WIDTH / 2, 45, 4);
  tft.setTextColor(mainSelection == 0 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Jugar", SCREEN_WIDTH / 2, 85, 4);
  tft.setTextColor(mainSelection == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Dificultad", SCREEN_WIDTH / 2, 120, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(DIFFICULTY_NAMES[difficulty], SCREEN_WIDTH / 2, 155, 4);
  tft.drawCentreString("Accion: confirmar", SCREEN_WIDTH / 2, 200, 4);
}

void drawDifficultyMenu() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Dificultad", SCREEN_WIDTH / 2, 20, 4);
  for (int i = 0; i < 3; i++) {
    tft.setTextColor(i == difficultySelection ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    tft.drawCentreString(DIFFICULTY_NAMES[i], SCREEN_WIDTH / 2, 65 + i * 32, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Pausa: cancelar", SCREEN_WIDTH / 2, 200, 4);
}

void drawLevelTransition() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  char text[32];
  snprintf(text, sizeof(text), "Nivel %d superado!", currentLevel + 1);
  tft.drawCentreString(text, SCREEN_WIDTH / 2, 50, 4);
  snprintf(text, sizeof(text), "Siguiente: nivel %d", currentLevel + 2);
  tft.drawCentreString(text, SCREEN_WIDTH / 2, 100, 4);
  tft.drawCentreString("Accion: continuar", SCREEN_WIDTH / 2, 175, 4);
}

void drawPauseMenu() {
  const char *options[] = { "Continuar", "Reiniciar", "Menu principal" };
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("PAUSA", SCREEN_WIDTH / 2, 30, 4);
  for (int i = 0; i < 3; i++) {
    tft.setTextColor(i == pauseSelection ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    tft.drawCentreString(options[i], SCREEN_WIDTH / 2, 80 + i * 32, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Accion: confirmar", SCREEN_WIDTH / 2, 205, 4);
}

void drawConfirmation() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(pauseSelection == 1 ? "Reiniciar?" : "Volver al menu?", SCREEN_WIDTH / 2, 40, 4);
  tft.drawCentreString("Perderas la partida", SCREEN_WIDTH / 2, 80, 4);
  tft.setTextColor(confirmSelection == 0 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Si", 110, 130, 4);
  tft.setTextColor(confirmSelection == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("No", 210, 130, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Pausa: cancelar", SCREEN_WIDTH / 2, 200, 4);
}

void restoreGameScreen() {
  tft.fillScreen(TFT_BLACK);
  drawHud();
  drawBricks();
  tft.fillRect(paddle_x, paddle_y, PADDLE_WIDTH, PADDLE_HEIGHT, TFT_WHITE);
  tft.fillCircle((int)ball_x, (int)ball_y, BALL_SIZE, TFT_WHITE);
  prev_ball_x = ball_x;
  prev_ball_y = ball_y;
  prev_paddle_x = paddle_x;
}

void handleGameplay() {
  if (btnLeft.isPressed()) {
    paddle_x -= PADDLE_SPEED;
  }
  if (btnRight.isPressed()) {
    paddle_x += PADDLE_SPEED;
  }

  if (paddle_x < 0) {
    paddle_x = 0; 
  }
  if (paddle_x > SCREEN_WIDTH - PADDLE_WIDTH) {
    paddle_x = SCREEN_WIDTH - PADDLE_WIDTH;
  }

  if (waitingForLaunch) {
    ball_x = paddle_x + PADDLE_WIDTH / 2.0f;
    ball_y = paddle_y - BALL_SIZE - 1;
    if (btnAction.wasPressed()) waitingForLaunch = false;
  } else {
    moveBall();
  }
}

void moveBall() {
  ball_x += ball_speed_x;
  ball_y += ball_speed_y;

  if (ball_x - BALL_SIZE < 0 || ball_x + BALL_SIZE > SCREEN_WIDTH) {
    ball_speed_x = -ball_speed_x;
  }
  if (ball_y - BALL_SIZE < HUD_HEIGHT) {
    ball_y = HUD_HEIGHT + BALL_SIZE;
    ball_speed_y = -ball_speed_y;
  }
  if (ball_y + BALL_SIZE > SCREEN_HEIGHT) {
    lives--;
    tone(CONFIG_BUZZER_PIN, 500, 250);
    drawHud();
    if (lives == 0) {
      game_over = true;
      win = false;
    } else {
      prepareBall();
    }
    return;
  }

  if (ball_x + BALL_SIZE >= paddle_x &&
      ball_x - BALL_SIZE <= paddle_x + PADDLE_WIDTH &&
      ball_y + BALL_SIZE >= paddle_y &&
      ball_y - BALL_SIZE <= paddle_y + PADDLE_HEIGHT) {
    float relativeIntersectX = (paddle_x + PADDLE_WIDTH / 2.0) - ball_x;
    float angle = (PI / 4.0) * (relativeIntersectX / (PADDLE_WIDTH / 2.0));
    ball_y = paddle_y - BALL_SIZE;
    float magnitude = sqrt(ball_speed_x * ball_speed_x + ball_speed_y * ball_speed_y);
    ball_speed_x = sin(angle) * magnitude;
    ball_speed_y = -cos(angle) * magnitude;
    buzzerImpact();
  }

  int ball_grid_x = (int)((ball_x - BRICK_OFFSET_X) / (float)(BRICK_WIDTH + BRICK_GAP));
  int ball_grid_y = (int)((ball_y - BRICK_OFFSET_Y) / (float)(BRICK_HEIGHT + BRICK_GAP));

  if (ball_x < BRICK_OFFSET_X || ball_y < BRICK_OFFSET_Y ||
      ball_grid_x < 0 || ball_grid_x >= BRICK_COLUMNS ||
      ball_grid_y < 0 || ball_grid_y >= BRICK_ROWS ||
      bricks[ball_grid_x][ball_grid_y].type == EMPTY) {
    lastBrickX = -1;
    lastBrickY = -1;
  } else if (ball_grid_x != lastBrickX || ball_grid_y != lastBrickY) {
    lastBrickX = ball_grid_x;
    lastBrickY = ball_grid_y;
    ball_speed_y = -ball_speed_y;
    BrickType type = bricks[ball_grid_x][ball_grid_y].type;
    if (type == EXPLOSIVE) tone(CONFIG_BUZZER_PIN, 700, 180);
    else if (type == INDESTRUCTIBLE) tone(CONFIG_BUZZER_PIN, 1100, 80);
    else if (type == RESISTANT_2) tone(CONFIG_BUZZER_PIN, 1800, 70);
    else if (type == RESISTANT_3) tone(CONFIG_BUZZER_PIN, 1400, 70);
    else buzzerImpact();
    hitBrick(ball_grid_x, ball_grid_y);
    drawHud();
    checkLevelCleared();
  }
}

void drawGame() {
  tft.fillCircle((int)prev_ball_x, (int)prev_ball_y, BALL_SIZE, TFT_BLACK);
  // Restaurar los ladrillos que quedaron debajo de la pelota anterior.
  for (int x = 0; x < BRICK_COLUMNS; x++) {
    for (int y = 0; y < BRICK_ROWS; y++) {
      int bx = BRICK_OFFSET_X + x * (BRICK_WIDTH + BRICK_GAP);
      int by = BRICK_OFFSET_Y + y * (BRICK_HEIGHT + BRICK_GAP);
      if (bricks[x][y].type != EMPTY &&
          prev_ball_x + BALL_SIZE >= bx && prev_ball_x - BALL_SIZE < bx + BRICK_WIDTH &&
          prev_ball_y + BALL_SIZE >= by && prev_ball_y - BALL_SIZE < by + BRICK_HEIGHT) {
        drawBrick(x, y);
      }
    }
  }
  tft.fillRect(prev_paddle_x, paddle_y, PADDLE_WIDTH, PADDLE_HEIGHT, TFT_BLACK);

  tft.fillRect(paddle_x, paddle_y, PADDLE_WIDTH, PADDLE_HEIGHT, TFT_WHITE);
  tft.fillCircle((int)ball_x, (int)ball_y, BALL_SIZE, TFT_WHITE);

  prev_ball_x = ball_x;
  prev_ball_y = ball_y;
  prev_paddle_x = paddle_x;

  delay(10);
}

void drawBricks() {
  for (int i = 0; i < BRICK_COLUMNS; i++) {
    for (int j = 0; j < BRICK_ROWS; j++) {
      drawBrick(i, j);
    }
  }
}

void drawBrick(int x, int y) {
  Brick &brick = bricks[x][y];
  int bx = BRICK_OFFSET_X + x * (BRICK_WIDTH + BRICK_GAP);
  int by = BRICK_OFFSET_Y + y * (BRICK_HEIGHT + BRICK_GAP);
  uint16_t color = TFT_BLACK;
  if (brick.type == NORMAL) color = BRICK_COLORS[y];
  else if (brick.type == INDESTRUCTIBLE) color = tft.color565(75, 75, 75);
  else if (brick.type == EXPLOSIVE) color = TFT_ORANGE;
  else if (brick.type != EMPTY) {
    color = brick.hits == 3 ? tft.color565(100, 120, 145) :
            brick.hits == 2 ? tft.color565(190, 105, 40) : tft.color565(110, 55, 20);
  }
  tft.fillRect(bx, by, BRICK_WIDTH, BRICK_HEIGHT, color);
  if (brick.type == INDESTRUCTIBLE) {
    tft.drawLine(bx + 4, by + 3, bx + BRICK_WIDTH - 5, by + BRICK_HEIGHT - 4, TFT_WHITE);
    tft.drawLine(bx + 4, by + BRICK_HEIGHT - 4, bx + BRICK_WIDTH - 5, by + 3, TFT_WHITE);
  } else if (brick.type == EXPLOSIVE) {
    tft.drawLine(bx + BRICK_WIDTH / 2, by + 2, bx + BRICK_WIDTH / 2, by + BRICK_HEIGHT - 3, TFT_BLACK);
    tft.drawLine(bx + BRICK_WIDTH / 2 - 5, by + BRICK_HEIGHT / 2,
                 bx + BRICK_WIDTH / 2 + 5, by + BRICK_HEIGHT / 2, TFT_BLACK);
  } else if (brick.type == RESISTANT_2 || brick.type == RESISTANT_3) {
    if (brick.hits >= 2) {
      tft.fillCircle(bx + 4, by + 4, 2, TFT_WHITE);
      tft.fillCircle(bx + BRICK_WIDTH - 5, by + BRICK_HEIGHT - 5, 2, TFT_WHITE);
    }
    if (brick.hits == 3) {
      tft.fillCircle(bx + BRICK_WIDTH - 5, by + 4, 2, TFT_WHITE);
      tft.fillCircle(bx + 4, by + BRICK_HEIGHT - 5, 2, TFT_WHITE);
    }
    if (brick.hits == 1) {
      tft.fillRect(bx + BRICK_WIDTH / 2 - 3, by + BRICK_HEIGHT / 2 - 1, 7, 3, TFT_WHITE);
    }
  }
}

void hitBrick(int x, int y) {
  if (x < 0 || x >= BRICK_COLUMNS || y < 0 || y >= BRICK_ROWS) return;
  Brick &brick = bricks[x][y];
  BrickType type = brick.type;
  if (type == EMPTY || type == INDESTRUCTIBLE) return;
  if (--brick.hits > 0) {
    drawBrick(x, y);
    return;
  }
  brick.type = EMPTY; // Marcar antes de propagar evita ciclos y puntos duplicados.
  score += type == NORMAL ? 10 : type == RESISTANT_3 ? 30 : 20;
  drawBrick(x, y);
  if (type == EXPLOSIVE) {
    for (int dx = -1; dx <= 1; dx++) {
      for (int dy = -1; dy <= 1; dy++) {
        if (dx != 0 || dy != 0) hitBrick(x + dx, y + dy);
      }
    }
  }
}

void checkLevelCleared() {
  for (int x = 0; x < BRICK_COLUMNS; x++) {
    for (int y = 0; y < BRICK_ROWS; y++) {
      BrickType type = bricks[x][y].type;
      if (type != EMPTY && type != INDESTRUCTIBLE) return;
    }
  }
  if (currentLevel + 1 == LEVEL_COUNT) {
    win = true;
    game_over = true;
  } else {
    levelCleared = true;
  }
}

void drawHud() {
  char text[40];
  snprintf(text, sizeof(text), "P:%d  V:%d  N:%d", score, lives, currentLevel + 1);
  tft.fillRect(0, 0, SCREEN_WIDTH, HUD_HEIGHT, TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(text, SCREEN_WIDTH / 2, 2, 4);
}

void prepareBall() {
  lastBrickX = -1;
  lastBrickY = -1;
  paddle_x = (SCREEN_WIDTH - PADDLE_WIDTH) / 2;
  paddle_y = PADDLE_Y;
  ball_x = paddle_x + PADDLE_WIDTH / 2.0f;
  ball_y = paddle_y - BALL_SIZE - 1;
  float speed = DIFFICULTY_SPEED[difficulty] * (1.0f + 0.1f * currentLevel);
  ball_speed_x = speed;
  ball_speed_y = -speed;
  waitingForLaunch = true;
}

void showEndScreen() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextSize(1);
  tft.setTextColor(win ? TFT_GREEN : TFT_RED, TFT_BLACK);
  tft.drawCentreString(win ? "Ganaste!" : "Perdiste!", SCREEN_WIDTH / 2, 5, 4);
  char resultText[40];
  snprintf(resultText, sizeof(resultText), "Puntos: %d", score);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(resultText, SCREEN_WIDTH / 2, 38, 4);
  snprintf(resultText, sizeof(resultText), "Record: %d", sessionRecord);
  tft.drawCentreString(resultText, SCREEN_WIDTH / 2, 68, 4);
  if (!win) {
    tft.setTextColor(endSelection == 0 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    tft.drawCentreString("Jugar de nuevo", SCREEN_WIDTH / 2, 110, 4);
    tft.setTextColor(endSelection == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    tft.drawCentreString("Menu principal", SCREEN_WIDTH / 2, 145, 4);
  } else {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawCentreString("Volver al menu", SCREEN_WIDTH / 2, 145, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Accion: confirmar", SCREEN_WIDTH / 2, 200, 4);
}

void resetGame() {
  game_over = false;
  win = false;
  lives = INITIAL_LIVES;
  score = 0;
  currentLevel = 0;
  ballRadius = DIFFICULTY_RADIUS[difficulty];
  loadLevel();
}

void loadLevel() {
  levelCleared = false;
  prepareBall();

  prev_ball_x = ball_x;
  prev_ball_y = ball_y;
  prev_paddle_x = paddle_x;

  for (int i = 0; i < BRICK_COLUMNS; i++) {
    for (int j = 0; j < BRICK_ROWS; j++) {
      Brick &brick = bricks[i][j];
      brick.type = (LEVELS[currentLevel][j] & (1u << i)) ? NORMAL : EMPTY;
      brick.hits = brick.type == EMPTY ? 0 : 1;
      if (brick.type == EMPTY) continue;

      // Las posiciones base resistentes se reducen en Facil y aumentan en Dificil.
      bool baseResistant = (i + j * 2) % 5 == 1;
      bool extraResistant = (i + j * 3) % 5 == 2;
      if ((baseResistant && (difficulty != 0 || (i + j) % 2 == 0)) ||
          (difficulty == 2 && extraResistant)) {
        brick.type = RESISTANT_2;
        brick.hits = 2;
      }
      // Especiales fijos: los indestructibles quedan en los extremos superiores.
      if (currentLevel >= 1 && j == 0 && (i == 0 || i == 7)) {
        brick.type = INDESTRUCTIBLE;
        brick.hits = 0;
      } else if (currentLevel >= 1 && j == 2 && (i == 0 || i == 7)) {
        brick.type = RESISTANT_3;
        brick.hits = 3;
      } else if (currentLevel == 2 && j == 0 && (i == 3 || i == 4)) {
        brick.type = EXPLOSIVE;
        brick.hits = 1;
      }
    }
  }

  tft.fillScreen(TFT_BLACK);
  drawHud();
  drawBricks();
  tft.fillRect(paddle_x, paddle_y, PADDLE_WIDTH, PADDLE_HEIGHT, TFT_WHITE);
  tft.fillCircle((int)ball_x, (int)ball_y, BALL_SIZE, TFT_WHITE);
}
