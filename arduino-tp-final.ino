#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define PADDLE_WIDTH 16
#define PADDLE_HEIGHT 1
#define PADDLE_SPEED 3

#define BALL_SIZE 1
#define BALL_SPEED 1.0

#define BRICK_ROWS 4
#define BRICK_COLUMNS 8
#define BRICK_WIDTH 14
#define BRICK_HEIGHT 6
#define BRICK_GAP 2

#define BTN_LEFT 2
#define BTN_RIGHT 3
#define DEBOUNCE_MS 20

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);

float ball_x, ball_y;
float ball_speed_x = BALL_SPEED;
float ball_speed_y = -BALL_SPEED;

int paddle_x, paddle_y;

bool bricks[BRICK_COLUMNS][BRICK_ROWS];

bool game_over = false;
bool win = false;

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

  // Pressed when the pin is LOW (button wired to GND, INPUT_PULLUP).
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
void handleGameplay();
void moveBall();
void drawGame();
void showEndScreen();

void setup() {
  btnLeft.begin(BTN_LEFT);
  btnRight.begin(BTN_RIGHT);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.display();

  resetGame();
}

void loop() {
  if (!game_over) {
    handleGameplay();
    drawGame();
  } else {
    showEndScreen();
    delay(2000);
    resetGame();
  }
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

  if (ball_x < 0 || ball_x > SCREEN_WIDTH - BALL_SIZE) {
    ball_speed_x = -ball_speed_x;
  }
  if (ball_y < 0) {
    ball_speed_y = -ball_speed_y;
  }
  if (ball_y > SCREEN_HEIGHT - BALL_SIZE) {
    game_over = true;
    win = false;
    return;
  }

  if (ball_x + BALL_SIZE >= paddle_x &&
      ball_x <= paddle_x + PADDLE_WIDTH &&
      ball_y + BALL_SIZE >= paddle_y) {
    float relativeIntersectX = (paddle_x + PADDLE_WIDTH / 2.0) - ball_x;
    float angle = (PI / 4.0) * (relativeIntersectX / (PADDLE_WIDTH / 2.0));
    ball_y = paddle_y - BALL_SIZE;
    float magnitude = sqrt(ball_speed_x * ball_speed_x + ball_speed_y * ball_speed_y);
    ball_speed_x = sin(angle) * magnitude;
    ball_speed_y = -cos(angle) * magnitude;
  }

  int ball_grid_x = (int)(ball_x / (BRICK_WIDTH + BRICK_GAP));
  int ball_grid_y = (int)(ball_y / (BRICK_HEIGHT + BRICK_GAP));

  if (ball_grid_x >= 0 && ball_grid_x < BRICK_COLUMNS &&
      ball_grid_y >= 0 && ball_grid_y < BRICK_ROWS) {
    if (bricks[ball_grid_x][ball_grid_y]) {
      ball_speed_y = -ball_speed_y;
      bricks[ball_grid_x][ball_grid_y] = false;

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
  display.clearDisplay();

  for (int i = 0; i < BRICK_COLUMNS; i++) {
    for (int j = 0; j < BRICK_ROWS; j++) {
      if (bricks[i][j]) {
        int brick_x = i * (BRICK_WIDTH + BRICK_GAP);
        int brick_y = j * (BRICK_HEIGHT + BRICK_GAP);
        display.fillRect(brick_x, brick_y, BRICK_WIDTH, BRICK_HEIGHT, WHITE);
      }
    }
  }

  display.fillRect(paddle_x, paddle_y, PADDLE_WIDTH, PADDLE_HEIGHT, WHITE);
  display.fillCircle((int)ball_x, (int)ball_y, BALL_SIZE, WHITE);

  display.display();
  delay(10);
}

void showEndScreen() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);
  display.setCursor(16, 24);
  if (win) {
    display.print("You win!");
  } else {
    display.print("You lose!");
  }
  display.display();
}

void resetGame() {
  game_over = false;
  win = false;
  paddle_x = (SCREEN_WIDTH - PADDLE_WIDTH) / 2;
  paddle_y = 60;
  ball_x = 64.0;
  ball_y = 32.0;
  ball_speed_x = BALL_SPEED;
  ball_speed_y = -BALL_SPEED;

  for (int i = 0; i < BRICK_COLUMNS; i++) {
    for (int j = 0; j < BRICK_ROWS; j++) {
      bricks[i][j] = true;
    }
  }
}
