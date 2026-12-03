#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

#define TFT_CS   5
#define TFT_DC   27
#define TFT_RST  4

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define PADDLE_WIDTH 64
#define PADDLE_HEIGHT 6
#define PADDLE_SPEED 8
#define PADDLE_Y (SCREEN_HEIGHT - 22)

#define BALL_SIZE 4
#define BALL_SPEED 3.0

#define BRICK_ROWS 4
#define BRICK_COLUMNS 8
#define BRICK_WIDTH 34
#define BRICK_HEIGHT 18
#define BRICK_GAP 4
#define BRICK_OFFSET_X 12
#define BRICK_OFFSET_Y 12

#define BTN_LEFT 32
#define BTN_RIGHT 33
#define DEBOUNCE_MS 20

const uint16_t BRICK_COLORS[BRICK_ROWS] = {
  ILI9341_RED, ILI9341_ORANGE, ILI9341_YELLOW, ILI9341_GREEN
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
void drawBricks();
void showEndScreen();

void setup() {
  btnLeft.begin(BTN_LEFT);
  btnRight.begin(BTN_RIGHT);

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(ILI9341_BLACK);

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
      tft.fillRect(brick_x, brick_y, BRICK_WIDTH, BRICK_HEIGHT, ILI9341_BLACK);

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
  tft.fillCircle((int)prev_ball_x, (int)prev_ball_y, BALL_SIZE, ILI9341_BLACK);
  tft.fillRect(prev_paddle_x, paddle_y, PADDLE_WIDTH, PADDLE_HEIGHT, ILI9341_BLACK);

  tft.fillRect(paddle_x, paddle_y, PADDLE_WIDTH, PADDLE_HEIGHT, ILI9341_WHITE);
  tft.fillCircle((int)ball_x, (int)ball_y, BALL_SIZE, ILI9341_WHITE);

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
  tft.fillScreen(ILI9341_BLACK);
  tft.setTextSize(3);
  tft.setTextColor(win ? ILI9341_GREEN : ILI9341_RED);

  const char *msg = win ? "You win!" : "You lose!";
  int16_t x1, y1;
  uint16_t w, h;
  tft.getTextBounds(msg, 0, 0, &x1, &y1, &w, &h);
  tft.setCursor((SCREEN_WIDTH - w) / 2 - x1, (SCREEN_HEIGHT - h) / 2 - y1);
  tft.print(msg);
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

  tft.fillScreen(ILI9341_BLACK);
  drawBricks();
}
