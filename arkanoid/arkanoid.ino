#include <TFT_eSPI.h>

// TFT_eSPI toma el controlador ILI9341 y los pines definidos en build_opt.h.
TFT_eSPI tft = TFT_eSPI();

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define PADDLE_WIDTH 64
#define PADDLE_HEIGHT 6
#define PADDLE_Y (SCREEN_HEIGHT - 22)

#define BALL_SIZE 6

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
#define BRICK_HEIGHT 18
#define BRICK_GAP 4
#define BRICK_OFFSET_X 12
#define BRICK_OFFSET_Y 12

#define BTN_LEFT 32
#define BTN_RIGHT 33
#define BTN_ACTION 26
#define BTN_PAUSE 27
#define DEBOUNCE_MS 20

const uint16_t BRICK_COLORS[BRICK_ROWS] = {
  TFT_RED, TFT_ORANGE, TFT_YELLOW, TFT_GREEN
};

float ball_x, ball_y;
float prev_ball_x, prev_ball_y;
float ball_speed_x = BALL_SPEED;
float ball_speed_y = -BALL_SPEED;

int paddle_x, paddle_y;
int prev_paddle_x;

bool bricks[BRICK_COLUMNS][BRICK_ROWS];

bool game_over = false;
bool win = false;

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

enum Screen { MAIN_MENU, PLAYING, PAUSE_MENU, CONFIRM_MENU, END_MENU };
Screen screen = MAIN_MENU;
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
    if (btnAction.wasPressed()) {
      resetGame();
      screen = PLAYING;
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
      endSelection = 0;
      screen = END_MENU;
      showEndScreen();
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
  } else if (screen == END_MENU) {
    if (btnLeft.wasPressed() || btnRight.wasPressed()) {
      endSelection = 1 - endSelection;
      buzzerImpact();
      showEndScreen();
    } else if (btnAction.wasPressed()) {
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
  tft.drawCentreString("ARKANOID", SCREEN_WIDTH / 2, 60, 4);
  tft.setTextColor(TFT_YELLOW, TFT_BLACK);
  tft.drawCentreString("Jugar", SCREEN_WIDTH / 2, 125, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Accion: confirmar", SCREEN_WIDTH / 2, 200, 4);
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

  moveBall();
}

void moveBall() {
  ball_x += ball_speed_x;
  ball_y += ball_speed_y;

  if (ball_x - BALL_SIZE < 0 || ball_x + BALL_SIZE > SCREEN_WIDTH) {
    ball_speed_x = -ball_speed_x;
  }
  if (ball_y - BALL_SIZE < 0) {
    ball_speed_y = -ball_speed_y;
  }
  if (ball_y + BALL_SIZE > SCREEN_HEIGHT) {
    game_over = true;
    win = false;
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

  if (ball_grid_x >= 0 && ball_grid_x < BRICK_COLUMNS &&
      ball_grid_y >= 0 && ball_grid_y < BRICK_ROWS) {
    if (bricks[ball_grid_x][ball_grid_y]) {
      ball_speed_y = -ball_speed_y;
      bricks[ball_grid_x][ball_grid_y] = false;

      int brick_x = BRICK_OFFSET_X + ball_grid_x * (BRICK_WIDTH + BRICK_GAP);
      int brick_y = BRICK_OFFSET_Y + ball_grid_y * (BRICK_HEIGHT + BRICK_GAP);
      tft.fillRect(brick_x, brick_y, BRICK_WIDTH, BRICK_HEIGHT, TFT_BLACK);
      buzzerImpact();

      bool all_bricks_cleared = true;
      for (int i = 0; i < BRICK_COLUMNS; i++) {
        for (int j = 0; j < BRICK_ROWS; j++) {
          if (bricks[i][j]) {
            all_bricks_cleared = false;
            break;
          }
        }
        if (!all_bricks_cleared) {
          break;
        }
      }
      if (all_bricks_cleared) {
        win = true;
        game_over = true;
      }
    }
  }
}

void drawGame() {
  tft.fillCircle((int)prev_ball_x, (int)prev_ball_y, BALL_SIZE, TFT_BLACK);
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
      if (bricks[i][j]) {
        int brick_x = BRICK_OFFSET_X + i * (BRICK_WIDTH + BRICK_GAP);
        int brick_y = BRICK_OFFSET_Y + j * (BRICK_HEIGHT + BRICK_GAP);
        tft.fillRect(brick_x, brick_y, BRICK_WIDTH, BRICK_HEIGHT, BRICK_COLORS[j]);
      }
    }
  }
}

void showEndScreen() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextFont(4);
  tft.setTextSize(1);
  tft.setTextColor(win ? TFT_GREEN : TFT_RED, TFT_BLACK);
  tft.drawCentreString(win ? "Ganaste!" : "Perdiste!", SCREEN_WIDTH / 2, 30, 4);
  tft.setTextColor(endSelection == 0 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Jugar de nuevo", SCREEN_WIDTH / 2, 90, 4);
  tft.setTextColor(endSelection == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Menu principal", SCREEN_WIDTH / 2, 130, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Accion: confirmar", SCREEN_WIDTH / 2, 200, 4);
}

void resetGame() {
  game_over = false;
  win = false;
  paddle_x = (SCREEN_WIDTH - PADDLE_WIDTH) / 2;
  paddle_y = PADDLE_Y;
  ball_x = SCREEN_WIDTH / 2.0;
  ball_y = SCREEN_HEIGHT / 2.0;
  ball_speed_x = BALL_SPEED;
  ball_speed_y = -BALL_SPEED;

  prev_ball_x = ball_x;
  prev_ball_y = ball_y;
  prev_paddle_x = paddle_x;

  for (int i = 0; i < BRICK_COLUMNS; i++) {
    for (int j = 0; j < BRICK_ROWS; j++) {
      bricks[i][j] = true;
    }
  }

  tft.fillScreen(TFT_BLACK);
  drawBricks();
}
