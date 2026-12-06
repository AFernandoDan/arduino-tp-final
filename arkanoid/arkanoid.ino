#include <TFT_eSPI.h>
#include <Preferences.h>

// TFT_eSPI toma el controlador ILI9341 y los pines definidos en build_opt.h.
TFT_eSPI tft = TFT_eSPI();

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

#define BASE_PADDLE_WIDTH 64
#define PADDLE_WIDTH paddleWidth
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

#define BRICK_ROWS 5
#define BRICK_COLUMNS 8
#define BRICK_WIDTH 34
#define BRICK_HEIGHT 14
#define BRICK_GAP 4
#define BRICK_OFFSET_X 12
#define BRICK_OFFSET_Y 34
#define HUD_HEIGHT 30
#define FIELD_EDGE 2
#define INITIAL_LIVES 3
#define MAX_LIVES 5
#define BRICK_POINTS 10
#define LEVEL_TIME_MS 300000UL

#define BTN_LEFT 32
#define BTN_RIGHT 33
#define BTN_ACTION 26
#define BTN_PAUSE 27
#define LED_RED_PIN 13
#define LED_GREEN_PIN 16
#define LED_BLUE_PIN 17
#define DEBOUNCE_MS 20

const uint16_t BRICK_COLORS[BRICK_ROWS] = {
  TFT_RED, TFT_GREEN, TFT_BLUE, TFT_PURPLE, TFT_MAGENTA
};

// Cada byte representa una fila de ocho ladrillos; agregar niveles aqui.
const uint8_t LEVELS[][BRICK_ROWS] = {
  { 0xff, 0xff, 0xff, 0xff, 0x00 },
  { 0x81, 0xc3, 0xe7, 0xff, 0x00 },
  { 0xff, 0x5a, 0xa5, 0x7e, 0x00 },
  { 0x18, 0x3c, 0x7e, 0x3c, 0x18 },
  { 0x18, 0x3c, 0x7e, 0xff, 0xff }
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
int paddleWidth = BASE_PADDLE_WIDTH;
int prevPaddleWidth = BASE_PADDLE_WIDTH;

enum BrickType { EMPTY, NORMAL, RESISTANT_2, RESISTANT_3, INDESTRUCTIBLE, EXPLOSIVE, REWARD };
struct Brick {
  BrickType type;
  uint8_t hits;
};
Brick bricks[BRICK_COLUMNS][BRICK_ROWS];
int lastBrickX = -1, lastBrickY = -1;

enum PowerType { EXPAND, SHRINK, SLOW, FAST, EXTRA_LIFE, CATCH, LASER, MULTIBALL, POWER_COUNT };
const unsigned long POWER_DURATION_MS = 10000;
struct TimedPower {
  uint8_t stacks;
  unsigned long remaining;
};
TimedPower timedPowers[4] = {};
unsigned long powerClock = 0;
unsigned long catchRemaining = 0, laserRemaining = 0;
int laserShots = 0;
unsigned long laserHudClock = 0;
bool ballCaught = false;
float caughtOffset = 0;
struct ExtraBall {
  bool active, caught;
  float x, y, vx, vy, previousX, previousY, offset;
  int lastX, lastY;
};
ExtraBall extraBalls[2] = {};
unsigned long multiballRemaining = 0;
bool processingExtraBall = false;
bool extraBallLost = false;
const int MAX_PROJECTILES = 10;
const int PROJECTILE_WIDTH = 3, PROJECTILE_HEIGHT = 8, PROJECTILE_SPEED = 5;
struct Projectile {
  bool active;
  int x, y;
};
Projectile projectiles[MAX_PROJECTILES] = {};
const int MAX_CAPSULES = BRICK_COLUMNS * BRICK_ROWS;
const int CAPSULE_WIDTH = 18;
const int CAPSULE_HEIGHT = 14;
struct Capsule {
  bool active;
  float x, y;
  PowerType power;
};
Capsule capsules[MAX_CAPSULES] = {};

bool game_over = false;
bool win = false;
int lives = INITIAL_LIVES;
int score = 0;
int sessionRecord = 0;
Preferences recordStorage;
unsigned long levelTimeRemaining = LEVEL_TIME_MS;
unsigned long levelClock = 0;
int lastTimeBonus = 0;
int finalDifficultyBonus = 0;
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

enum LedColor { LED_OFF, LED_WHITE, LED_RED, LED_GREEN, LED_BLUE, LED_PURPLE, LED_YELLOW };
LedColor ledEventColor = LED_OFF;
unsigned long ledEventStarted = 0;
bool ledEventActive = false;

void setLedColor(LedColor color) {
  bool red = color == LED_RED || color == LED_PURPLE || color == LED_YELLOW || color == LED_WHITE;
  bool green = color == LED_GREEN || color == LED_YELLOW || color == LED_WHITE;
  bool blue = color == LED_BLUE || color == LED_PURPLE || color == LED_WHITE;
  // Anodo comun: LOW enciende el canal.
  digitalWrite(LED_RED_PIN, red ? LOW : HIGH);
  digitalWrite(LED_GREEN_PIN, green ? LOW : HIGH);
  digitalWrite(LED_BLUE_PIN, blue ? LOW : HIGH);
}

void showLedEvent(LedColor color) {
  ledEventColor = color;
  ledEventStarted = millis();
  ledEventActive = true;
  setLedColor(color);
}

void updateLed() {
  if (screen == PAUSE_MENU || screen == CONFIRM_MENU) {
    setLedColor(LED_YELLOW);
  } else if (screen != PLAYING) {
    ledEventActive = false;
    setLedColor(LED_OFF);
  } else {
    if (ledEventActive && millis() - ledEventStarted >= 2000) ledEventActive = false;
    setLedColor(ledEventActive ? ledEventColor : LED_WHITE);
  }
}

void buzzerInit() {
  pinMode(CONFIG_BUZZER_PIN, OUTPUT);
  digitalWrite(CONFIG_BUZZER_PIN, LOW);
}

struct SoundNote { uint16_t frequency, duration; };
struct SoundPattern { const SoundNote *notes; uint8_t count, priority; };
enum SoundEvent {
  SOUND_NAV, SOUND_CONFIRM, SOUND_BACK, SOUND_PAUSE, SOUND_RESUME,
  SOUND_IMPACT, SOUND_RESIST2, SOUND_RESIST3, SOUND_INDESTRUCTIBLE,
  SOUND_REWARD, SOUND_EXPLOSION, SOUND_POSITIVE, SOUND_NEGATIVE,
  SOUND_CATCH, SOUND_RELEASE, SOUND_LASER, SOUND_LIFE_GAIN, SOUND_LIFE_LOSS,
  SOUND_START, SOUND_LEVEL, SOUND_WIN, SOUND_LOSE
};
const SoundNote sndNav[] = {{1800, 35}};
const SoundNote sndConfirm[] = {{1900, 45}, {2400, 55}};
const SoundNote sndBack[] = {{1700, 45}, {1200, 55}};
const SoundNote sndPause[] = {{1400, 65}, {950, 80}};
const SoundNote sndResume[] = {{950, 65}, {1500, 80}};
const SoundNote sndImpact[] = {{2700, 40}};
const SoundNote sndResist2[] = {{1800, 70}};
const SoundNote sndResist3[] = {{1400, 70}};
const SoundNote sndIndestructible[] = {{1000, 45}, {1200, 45}};
const SoundNote sndReward[] = {{2200, 45}, {2700, 45}};
const SoundNote sndExplosion[] = {{700, 80}, {450, 100}};
const SoundNote sndPositive[] = {{1700, 55}, {2400, 70}};
const SoundNote sndNegative[] = {{2000, 55}, {1100, 70}};
const SoundNote sndCatch[] = {{1500, 45}, {1100, 60}};
const SoundNote sndRelease[] = {{1300, 40}, {2000, 50}};
const SoundNote sndLaser[] = {{3000, 35}};
const SoundNote sndLifeGain[] = {{1800, 70}, {2400, 70}, {3000, 100}};
const SoundNote sndLifeLoss[] = {{900, 90}, {650, 120}, {450, 150}};
const SoundNote sndStart[] = {{1300, 80}, {1700, 80}, {2200, 110}};
const SoundNote sndLevel[] = {{1600, 70}, {2100, 70}, {2600, 100}};
const SoundNote sndWin[] = {{1600, 100}, {2000, 100}, {2500, 100}, {3200, 180}};
const SoundNote sndLose[] = {{1600, 120}, {1200, 120}, {800, 120}, {500, 180}};
#define SOUND_PATTERN(name, priority) { name, (uint8_t)(sizeof(name) / sizeof(name[0])), priority }
const SoundPattern SOUND_PATTERNS[] = {
  SOUND_PATTERN(sndNav, 1), SOUND_PATTERN(sndConfirm, 1), SOUND_PATTERN(sndBack, 1),
  SOUND_PATTERN(sndPause, 2), SOUND_PATTERN(sndResume, 2), SOUND_PATTERN(sndImpact, 1),
  SOUND_PATTERN(sndResist2, 1), SOUND_PATTERN(sndResist3, 1), SOUND_PATTERN(sndIndestructible, 1),
  SOUND_PATTERN(sndReward, 1), SOUND_PATTERN(sndExplosion, 3), SOUND_PATTERN(sndPositive, 2),
  SOUND_PATTERN(sndNegative, 2), SOUND_PATTERN(sndCatch, 2), SOUND_PATTERN(sndRelease, 2),
  SOUND_PATTERN(sndLaser, 2), SOUND_PATTERN(sndLifeGain, 4), SOUND_PATTERN(sndLifeLoss, 4),
  SOUND_PATTERN(sndStart, 2), SOUND_PATTERN(sndLevel, 3), SOUND_PATTERN(sndWin, 5), SOUND_PATTERN(sndLose, 5)
};
const SoundPattern *activeSound = nullptr;
uint8_t soundNoteIndex = 0;
unsigned long soundNoteStarted = 0;

void playSound(uint8_t event) {
  const SoundPattern &pattern = SOUND_PATTERNS[event];
  if (activeSound && pattern.priority < activeSound->priority) return;
  activeSound = &pattern;
  soundNoteIndex = 0;
  soundNoteStarted = millis();
  tone(CONFIG_BUZZER_PIN, pattern.notes[0].frequency);
}

void updateSound() {
  if (!activeSound || millis() - soundNoteStarted < activeSound->notes[soundNoteIndex].duration) return;
  soundNoteIndex++;
  if (soundNoteIndex >= activeSound->count) {
    noTone(CONFIG_BUZZER_PIN);
    activeSound = nullptr;
  } else {
    soundNoteStarted = millis();
    tone(CONFIG_BUZZER_PIN, activeSound->notes[soundNoteIndex].frequency);
  }
}

void buzzerImpact() { playSound(SOUND_IMPACT); }

void soundBrick(BrickType type) {
  if (type == EXPLOSIVE) playSound(SOUND_EXPLOSION);
  else if (type == REWARD) playSound(SOUND_REWARD);
  else if (type == INDESTRUCTIBLE) playSound(SOUND_INDESTRUCTIBLE);
  else if (type == RESISTANT_2) playSound(SOUND_RESIST2);
  else if (type == RESISTANT_3) playSound(SOUND_RESIST3);
  else buzzerImpact();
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
void drawMenuBorder();
void drawOptionBox(int centerX, int y, int width, bool selected);
void drawMenuHelp(const char *first, const char *second);
void updateLevelTimer();
void drawPaddle();
void drawBall(float x, float y);
void drawBrick(int x, int y);
void hitBrick(int x, int y);
void checkLevelCleared();
void clearCapsules();
void spawnCapsule(int x, int y);
void updateCapsules();
void drawCapsule(const Capsule &capsule);
void restoreCapsuleArea(int x, int y);
void restoreBallArea(int x, int y);
void restoreArea(int x, int y, int width, int height);
void updatePowerTimers();
void activatePower(PowerType power);
void clearPowers();
void applyPowerChanges(int previousSpeedStacks);
void fireLaser();
void updateProjectiles();
void clearProjectiles();
void drawProjectiles();
void updateExtraBalls();
void drawExtraBalls();
void clearExtraBalls();
void addExtraBall();

void setup() {
  digitalWrite(LED_RED_PIN, HIGH);
  digitalWrite(LED_GREEN_PIN, HIGH);
  digitalWrite(LED_BLUE_PIN, HIGH);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_BLUE_PIN, OUTPUT);
  btnLeft.begin(BTN_LEFT);
  btnRight.begin(BTN_RIGHT);
  btnAction.begin(BTN_ACTION);
  btnPause.begin(BTN_PAUSE);
  buzzerInit();
  randomSeed(esp_random());

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  if (recordStorage.begin("arkanoid", true)) {
    sessionRecord = recordStorage.getInt("record", 0);
    recordStorage.end();
    if (sessionRecord < 0) sessionRecord = 0;
  }
  drawMainMenu();
}

void loop() {
  updateSound();
  btnLeft.update();
  btnRight.update();
  btnAction.update();
  btnPause.update();

  if (screen != PLAYING && btnAction.wasPressed()) playSound(SOUND_CONFIRM);
  if ((screen == DIFFICULTY_MENU || screen == CONFIRM_MENU) && btnPause.wasPressed()) playSound(SOUND_BACK);

  if (screen == MAIN_MENU) {
    if (btnLeft.wasPressed() || btnRight.wasPressed()) {
      mainSelection = 1 - mainSelection;
      playSound(SOUND_NAV);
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
      playSound(SOUND_NAV);
      drawDifficultyMenu();
    } else if (btnAction.wasPressed()) {
      difficulty = difficultySelection;
      screen = MAIN_MENU;
      drawMainMenu();
    }
  } else if (screen == PLAYING) {
    updatePowerTimers();
    updateLevelTimer();
    if (btnPause.wasPressed()) {
      noTone(CONFIG_BUZZER_PIN);
      activeSound = nullptr;
      playSound(SOUND_PAUSE);
      pauseSelection = 0;
      screen = PAUSE_MENU;
      updateLed();
      drawPauseMenu();
      return;
    }
    handleGameplay();
    if (!game_over && !levelCleared) updateExtraBalls();
    if (!game_over && !levelCleared) updateCapsules();
    if (!game_over && !levelCleared) updateProjectiles();
    drawGame();
    if (game_over) {
      clearCapsules();
      clearProjectiles();
      if (score > sessionRecord) {
        sessionRecord = score;
        if (recordStorage.begin("arkanoid", false)) {
          recordStorage.putInt("record", sessionRecord);
          recordStorage.end();
        }
      }
      endSelection = 0;
      screen = END_MENU;
      playSound(win ? SOUND_WIN : SOUND_LOSE);
      showEndScreen();
    } else if (levelCleared) {
      clearCapsules();
      clearProjectiles();
      screen = LEVEL_TRANSITION;
      playSound(SOUND_LEVEL);
      drawLevelTransition();
    }
  } else if (screen == PAUSE_MENU) {
    if (btnLeft.wasPressed() || btnRight.wasPressed()) {
      pauseSelection = (pauseSelection + (btnLeft.wasPressed() ? 2 : 1)) % 3;
      playSound(SOUND_NAV);
      drawPauseMenu();
    } else if (btnAction.wasPressed()) {
      if (pauseSelection == 0) {
        screen = PLAYING;
        playSound(SOUND_RESUME);
        restoreGameScreen();
        powerClock = millis();
        levelClock = millis();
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
      playSound(SOUND_NAV);
      drawConfirmation();
    } else if (btnAction.wasPressed()) {
      if (confirmSelection == 1) {
        screen = PAUSE_MENU;
        drawPauseMenu();
      } else if (pauseSelection == 1) {
        resetGame();
        screen = PLAYING;
      } else {
        clearCapsules();
        clearProjectiles();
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
      playSound(SOUND_NAV);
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
  updateLed();
  delay(1);
}

void drawMainMenu() {
  tft.fillScreen(TFT_BLACK);
  drawMenuBorder();
  tft.setTextFont(4);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("ARKANOID", SCREEN_WIDTH / 2, 8, 4);
  char recordText[32];
  snprintf(recordText, sizeof(recordText), "Record: %d", sessionRecord);
  tft.drawCentreString(recordText, SCREEN_WIDTH / 2, 45, 4);
  tft.setTextColor(mainSelection == 0 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  drawOptionBox(SCREEN_WIDTH / 2, 82, 210, mainSelection == 0);
  tft.drawCentreString("Jugar", SCREEN_WIDTH / 2, 85, 4);
  tft.setTextColor(mainSelection == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  drawOptionBox(SCREEN_WIDTH / 2, 117, 210, mainSelection == 1);
  tft.drawCentreString("Dificultad", SCREEN_WIDTH / 2, 120, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(DIFFICULTY_NAMES[difficulty], SCREEN_WIDTH / 2, 155, 4);
  drawMenuHelp("Izq/Der: elegir", "Accion: confirmar");
}

void drawDifficultyMenu() {
  tft.fillScreen(TFT_BLACK);
  drawMenuBorder();
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("Dificultad", SCREEN_WIDTH / 2, 20, 4);
  for (int i = 0; i < 3; i++) {
    tft.setTextColor(i == difficultySelection ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    drawOptionBox(SCREEN_WIDTH / 2, 62 + i * 32, 210, i == difficultySelection);
    tft.drawCentreString(DIFFICULTY_NAMES[i], SCREEN_WIDTH / 2, 65 + i * 32, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  drawMenuHelp("Izq/Der: elegir  Accion: confirmar", "Pausa: cancelar");
}

void drawLevelTransition() {
  tft.fillScreen(TFT_BLACK);
  drawMenuBorder();
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  char text[32];
  snprintf(text, sizeof(text), "Nivel %d superado!", currentLevel + 1);
  tft.drawCentreString(text, SCREEN_WIDTH / 2, 30, 4);
  snprintf(text, sizeof(text), "Tiempo: +%d", lastTimeBonus);
  tft.drawCentreString(text, SCREEN_WIDTH / 2, 70, 4);
  snprintf(text, sizeof(text), "Siguiente: nivel %d", currentLevel + 2);
  tft.drawCentreString(text, SCREEN_WIDTH / 2, 110, 4);
  tft.drawCentreString("Accion: continuar", SCREEN_WIDTH / 2, 175, 4);
}

void drawPauseMenu() {
  const char *options[] = { "Continuar", "Reiniciar", "Menu principal" };
  tft.fillScreen(TFT_BLACK);
  drawMenuBorder();
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("PAUSA", SCREEN_WIDTH / 2, 30, 4);
  for (int i = 0; i < 3; i++) {
    tft.setTextColor(i == pauseSelection ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    drawOptionBox(SCREEN_WIDTH / 2, 77 + i * 32, 230, i == pauseSelection);
    tft.drawCentreString(options[i], SCREEN_WIDTH / 2, 80 + i * 32, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  drawMenuHelp("Izq/Der: elegir", "Accion: confirmar");
}

void drawConfirmation() {
  tft.fillScreen(TFT_BLACK);
  drawMenuBorder();
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(pauseSelection == 1 ? "Reiniciar?" : "Volver al menu?", SCREEN_WIDTH / 2, 40, 4);
  tft.drawCentreString("Perderas la partida", SCREEN_WIDTH / 2, 80, 4);
  tft.setTextColor(confirmSelection == 0 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  drawOptionBox(110, 127, 75, confirmSelection == 0);
  tft.drawCentreString("Si", 110, 130, 4);
  tft.setTextColor(confirmSelection == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  drawOptionBox(210, 127, 75, confirmSelection == 1);
  tft.drawCentreString("No", 210, 130, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  drawMenuHelp("Izq/Der: elegir  Accion: confirmar", "Pausa: cancelar");
}

void drawMenuBorder() {
  tft.drawRect(2, 2, SCREEN_WIDTH - 4, SCREEN_HEIGHT - 4, TFT_WHITE);
}

void drawOptionBox(int centerX, int y, int width, bool selected) {
  if (selected) tft.drawRect(centerX - width / 2, y, width, 30, TFT_YELLOW);
}

void drawMenuHelp(const char *first, const char *second) {
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  if (tft.fontsLoaded() & 0x0004) {
    tft.drawCentreString(first, SCREEN_WIDTH / 2, 198, 2);
    tft.drawCentreString(second, SCREEN_WIDTH / 2, 216, 2);
  } else {
    tft.drawCentreString(second, SCREEN_WIDTH / 2, 200, 4);
  }
}

void restoreGameScreen() {
  tft.fillScreen(TFT_BLACK);
  drawHud();
  tft.drawFastVLine(0, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  tft.drawFastVLine(SCREEN_WIDTH - 1, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  drawBricks();
  drawPaddle();
  drawBall(ball_x, ball_y);
  drawExtraBalls();
  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (capsules[i].active) drawCapsule(capsules[i]);
  }
  drawProjectiles();
  prev_ball_x = ball_x;
  prev_ball_y = ball_y;
  prev_paddle_x = paddle_x;
  prevPaddleWidth = paddleWidth;
}

void handleGameplay() {
  if (btnLeft.isPressed()) {
    paddle_x -= PADDLE_SPEED;
  }
  if (btnRight.isPressed()) {
    paddle_x += PADDLE_SPEED;
  }

  if (paddle_x < FIELD_EDGE) {
    paddle_x = FIELD_EDGE;
  }
  if (paddle_x > SCREEN_WIDTH - FIELD_EDGE - PADDLE_WIDTH) {
    paddle_x = SCREEN_WIDTH - FIELD_EDGE - PADDLE_WIDTH;
  }

  if (btnAction.wasPressed()) {
    if (ballCaught) playSound(SOUND_RELEASE);
    if (waitingForLaunch || ballCaught) {
      waitingForLaunch = false;
      ballCaught = false;
    }
    for (int i = 0; i < 2; i++) extraBalls[i].caught = false;
    fireLaser();
  }
  if (waitingForLaunch || ballCaught) {
    float offset = ballCaught ? constrain(caughtOffset, 0.0f, (float)PADDLE_WIDTH) : PADDLE_WIDTH / 2.0f;
    ball_x = paddle_x + offset;
    ball_y = paddle_y - BALL_SIZE - 1;
  } else {
    moveBall();
  }
}

void moveBall() {
  ball_x += ball_speed_x;
  ball_y += ball_speed_y;

  if (ball_x - BALL_SIZE < FIELD_EDGE || ball_x + BALL_SIZE >= SCREEN_WIDTH - FIELD_EDGE) {
    ball_x = constrain(ball_x, (float)(FIELD_EDGE + BALL_SIZE),
                       (float)(SCREEN_WIDTH - FIELD_EDGE - BALL_SIZE - 1));
    ball_speed_x = -ball_speed_x;
  }
  if (ball_y - BALL_SIZE < HUD_HEIGHT) {
    ball_y = HUD_HEIGHT + BALL_SIZE;
    ball_speed_y = -ball_speed_y;
  }
  if (ball_y + BALL_SIZE > SCREEN_HEIGHT) {
    if (processingExtraBall) {
      extraBallLost = true;
      return;
    }
    for (int i = 0; i < 2; i++) {
      if (extraBalls[i].active) {
        ExtraBall &other = extraBalls[i];
        restoreBallArea((int)other.previousX, (int)other.previousY);
        ball_x = other.x;
        ball_y = other.y;
        ball_speed_x = other.vx;
        ball_speed_y = other.vy;
        ballCaught = other.caught;
        caughtOffset = other.offset;
        lastBrickX = other.lastX;
        lastBrickY = other.lastY;
        other.active = false;
        return;
      }
    }
    clearCapsules();
    clearProjectiles();
    clearPowers();
    lives--;
    showLedEvent(LED_RED);
    playSound(SOUND_LIFE_LOSS);
    drawHud();
    if (lives == 0) {
      game_over = true;
      win = false;
    } else {
      prepareBall();
    }
    return;
  }

  if (ball_speed_y > 0 && ball_x + BALL_SIZE >= paddle_x &&
      ball_x - BALL_SIZE <= paddle_x + PADDLE_WIDTH &&
      ball_y + BALL_SIZE >= paddle_y &&
      ball_y - BALL_SIZE <= paddle_y + PADDLE_HEIGHT) {
    float relativeIntersectX = ball_x - (paddle_x + PADDLE_WIDTH / 2.0);
    relativeIntersectX = constrain(relativeIntersectX, -PADDLE_WIDTH / 2.0f, PADDLE_WIDTH / 2.0f);
    float angle = (PI / 4.0) * (relativeIntersectX / (PADDLE_WIDTH / 2.0));
    ball_y = paddle_y - BALL_SIZE;
    float magnitude = sqrt(ball_speed_x * ball_speed_x + ball_speed_y * ball_speed_y);
    ball_speed_x = sin(angle) * magnitude;
    ball_speed_y = -cos(angle) * magnitude;
    if (catchRemaining > 0) {
      ballCaught = true;
      playSound(SOUND_CATCH);
      caughtOffset = constrain(ball_x - paddle_x, 0.0f, (float)PADDLE_WIDTH);
      ball_y = paddle_y - BALL_SIZE - 1;
    }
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
    soundBrick(type);
    hitBrick(ball_grid_x, ball_grid_y);
    drawHud();
    checkLevelCleared();
  }
}

void drawGame() {
  tft.fillCircle((int)prev_ball_x, (int)prev_ball_y, BALL_SIZE, TFT_BLACK);
  for (int i = 0; i < 2; i++) {
    if (extraBalls[i].active) {
      restoreBallArea((int)extraBalls[i].previousX, (int)extraBalls[i].previousY);
    }
  }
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
  tft.fillRect(prev_paddle_x, paddle_y, prevPaddleWidth, PADDLE_HEIGHT, TFT_BLACK);

  drawPaddle();
  drawBall(ball_x, ball_y);
  drawExtraBalls();
  tft.drawFastVLine(0, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  tft.drawFastVLine(SCREEN_WIDTH - 1, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);

  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (capsules[i].active) drawCapsule(capsules[i]);
  }
  drawProjectiles();

  prev_ball_x = ball_x;
  prev_ball_y = ball_y;
  prev_paddle_x = paddle_x;
  prevPaddleWidth = paddleWidth;
  for (int i = 0; i < 2; i++) {
    if (extraBalls[i].active) {
      extraBalls[i].previousX = extraBalls[i].x;
      extraBalls[i].previousY = extraBalls[i].y;
    }
  }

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
  else if (brick.type == REWARD) color = tft.color565(0, 135, 155);
  else if (brick.type != EMPTY) {
    color = brick.hits == 3 ? tft.color565(100, 120, 145) :
            brick.hits == 2 ? tft.color565(190, 105, 40) : tft.color565(110, 55, 20);
  }
  tft.fillRect(bx, by, BRICK_WIDTH, BRICK_HEIGHT, color);
  if (brick.type != EMPTY) {
    tft.drawFastHLine(bx + 1, by + 1, BRICK_WIDTH - 2, TFT_WHITE);
    tft.drawFastHLine(bx + 1, by + BRICK_HEIGHT - 2, BRICK_WIDTH - 2, TFT_DARKGREY);
  }
  if (brick.type == INDESTRUCTIBLE) {
    tft.drawLine(bx + 4, by + 3, bx + BRICK_WIDTH - 5, by + BRICK_HEIGHT - 4, TFT_WHITE);
    tft.drawLine(bx + 4, by + BRICK_HEIGHT - 4, bx + BRICK_WIDTH - 5, by + 3, TFT_WHITE);
  } else if (brick.type == EXPLOSIVE) {
    tft.drawLine(bx + BRICK_WIDTH / 2, by + 2, bx + BRICK_WIDTH / 2, by + BRICK_HEIGHT - 3, TFT_BLACK);
    tft.drawLine(bx + BRICK_WIDTH / 2 - 5, by + BRICK_HEIGHT / 2,
                 bx + BRICK_WIDTH / 2 + 5, by + BRICK_HEIGHT / 2, TFT_BLACK);
  } else if (brick.type == REWARD) {
    int cx = bx + BRICK_WIDTH / 2;
    tft.drawLine(cx - 3, by + 3, cx + 3, by + 3, TFT_WHITE);
    tft.drawLine(cx + 3, by + 3, cx + 3, by + 5, TFT_WHITE);
    tft.drawLine(cx, by + 6, cx + 3, by + 5, TFT_WHITE);
    tft.drawPixel(cx, by + 8, TFT_WHITE);
    tft.fillRect(cx, by + 10, 2, 2, TFT_WHITE);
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
  score += (type == NORMAL || type == REWARD) ? 10 : type == RESISTANT_3 ? 30 : 20;
  drawBrick(x, y);
  if (type == REWARD || (type == NORMAL && random(100) < 35)) spawnCapsule(x, y);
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
  updateLevelTimer();
  lastTimeBonus = levelTimeRemaining / 1000;
  score += lastTimeBonus;
  if (currentLevel + 1 == LEVEL_COUNT) {
    const int difficultyBonuses[] = { 500, 1000, 1500 };
    finalDifficultyBonus = difficultyBonuses[difficulty];
    score += finalDifficultyBonus;
    win = true;
    game_over = true;
  } else {
    levelCleared = true;
  }
}

void updateLevelTimer() {
  unsigned long now = millis();
  unsigned long elapsed = now - levelClock;
  levelClock = now;
  unsigned long previousSeconds = levelTimeRemaining / 1000;
  levelTimeRemaining = elapsed >= levelTimeRemaining ? 0 : levelTimeRemaining - elapsed;
  if (previousSeconds != levelTimeRemaining / 1000) drawHud();
}

// Letras de 3x5 pixeles: E, R, L, V, +, C, D, M.
const uint8_t POWER_GLYPHS[POWER_COUNT][5] = {
  {7, 4, 6, 4, 7}, {6, 5, 6, 5, 5}, {4, 4, 4, 4, 7},
  {5, 5, 5, 5, 2}, {0, 2, 7, 2, 0}, {3, 4, 4, 4, 3},
  {6, 5, 5, 5, 6}, {5, 7, 7, 5, 5}
};

void drawCapsule(const Capsule &capsule) {
  int x = (int)capsule.x;
  int y = (int)capsule.y;
  bool negative = capsule.power == SHRINK || capsule.power == FAST;
  uint16_t color = negative ? tft.color565(220, 55, 55) : tft.color565(35, 185, 70);
  tft.fillRoundRect(x, y, CAPSULE_WIDTH, CAPSULE_HEIGHT, 4, color);
  tft.drawRoundRect(x, y, CAPSULE_WIDTH, CAPSULE_HEIGHT, 4, TFT_WHITE);
  for (int row = 0; row < 5; row++) {
    for (int col = 0; col < 3; col++) {
      if (POWER_GLYPHS[capsule.power][row] & (1 << (2 - col))) {
        tft.fillRect(x + 6 + col * 2, y + 2 + row * 2, 2, 2, TFT_BLACK);
      }
    }
  }
}

void restoreCapsuleArea(int x, int y) {
  restoreArea(x, y, CAPSULE_WIDTH, CAPSULE_HEIGHT);
}

void restoreBallArea(int x, int y) {
  restoreArea(x - BALL_SIZE, y - BALL_SIZE, 2 * BALL_SIZE + 1, 2 * BALL_SIZE + 1);
}

void restoreArea(int x, int y, int width, int height) {
  tft.fillRect(x, y, width, height, TFT_BLACK);
  for (int bx = 0; bx < BRICK_COLUMNS; bx++) {
    for (int by = 0; by < BRICK_ROWS; by++) {
      int left = BRICK_OFFSET_X + bx * (BRICK_WIDTH + BRICK_GAP);
      int top = BRICK_OFFSET_Y + by * (BRICK_HEIGHT + BRICK_GAP);
      if (bricks[bx][by].type != EMPTY && x < left + BRICK_WIDTH &&
          x + width > left && y < top + BRICK_HEIGHT && y + height > top) {
        drawBrick(bx, by);
      }
    }
  }
}

void clearCapsules() {
  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (capsules[i].active) {
      restoreCapsuleArea((int)capsules[i].x, (int)capsules[i].y);
      capsules[i].active = false;
    }
  }
}

void spawnCapsule(int x, int y) {
  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (!capsules[i].active) {
      capsules[i].active = true;
      capsules[i].x = BRICK_OFFSET_X + x * (BRICK_WIDTH + BRICK_GAP) + (BRICK_WIDTH - CAPSULE_WIDTH) / 2;
      capsules[i].y = BRICK_OFFSET_Y + y * (BRICK_HEIGHT + BRICK_GAP);
      // La categoria positiva tiene un 60 % y la negativa un 40 %.
      const PowerType positive[] = { EXPAND, SLOW, EXTRA_LIFE, CATCH, LASER, MULTIBALL };
      const PowerType negative[] = { SHRINK, FAST };
      if (random(100) < 60) {
        capsules[i].power = positive[random(sizeof(positive) / sizeof(positive[0]))];
      } else {
        capsules[i].power = negative[random(sizeof(negative) / sizeof(negative[0]))];
      }
      return;
    }
  }
}

void updateCapsules() {
  for (int i = 0; i < MAX_CAPSULES; i++) {
    Capsule &capsule = capsules[i];
    if (!capsule.active) continue;
    restoreCapsuleArea((int)capsule.x, (int)capsule.y);
    capsule.y += 1.0f;
    bool caught = capsule.x < paddle_x + PADDLE_WIDTH &&
                  capsule.x + CAPSULE_WIDTH > paddle_x &&
                  capsule.y < paddle_y + PADDLE_HEIGHT &&
                  capsule.y + CAPSULE_HEIGHT >= paddle_y;
    if (caught || capsule.y >= SCREEN_HEIGHT) {
      capsule.active = false;
      if (caught) {
        playSound(capsule.power == SHRINK || capsule.power == FAST ? SOUND_NEGATIVE : SOUND_POSITIVE);
        if (capsule.power == EXTRA_LIFE && lives < MAX_LIVES) showLedEvent(LED_GREEN);
        else if (capsule.power == SHRINK || capsule.power == FAST) showLedEvent(LED_PURPLE);
        else showLedEvent(LED_BLUE);
        activatePower(capsule.power);
      }
    }
  }
}

void applyPowerChanges(int previousSpeedStacks) {
  int widthStacks = (int)timedPowers[EXPAND].stacks - (int)timedPowers[SHRINK].stacks;
  int newWidth = (int)roundf(BASE_PADDLE_WIDTH * (1.0f + 0.1f * widthStacks));
  if (newWidth != paddleWidth) {
    paddle_x += (paddleWidth - newWidth) / 2;
    paddleWidth = newWidth;
    paddle_x = constrain(paddle_x, FIELD_EDGE, SCREEN_WIDTH - FIELD_EDGE - paddleWidth);
  }

  int speedStacks = (int)timedPowers[FAST].stacks - (int)timedPowers[SLOW].stacks;
  float previousFactor = 1.0f + 0.1f * previousSpeedStacks;
  float newFactor = 1.0f + 0.1f * speedStacks;
  ball_speed_x *= newFactor / previousFactor;
  ball_speed_y *= newFactor / previousFactor;
  for (int i = 0; i < 2; i++) {
    if (extraBalls[i].active) {
      extraBalls[i].vx *= newFactor / previousFactor;
      extraBalls[i].vy *= newFactor / previousFactor;
    }
  }
}

void activatePower(PowerType power) {
  if (power == MULTIBALL) {
    multiballRemaining = POWER_DURATION_MS;
    addExtraBall();
    drawHud();
    return;
  }
  if (power == CATCH) {
    catchRemaining = POWER_DURATION_MS;
    drawHud();
    return;
  }
  if (power == LASER) {
    laserRemaining = POWER_DURATION_MS;
    laserShots = 10;
    drawHud();
    return;
  }
  if (power == EXTRA_LIFE) {
    if (lives < MAX_LIVES) {
      lives++;
      drawHud();
      playSound(SOUND_LIFE_GAIN);
    }
    return;
  }
  if (power != EXPAND && power != SHRINK && power != SLOW && power != FAST) return;
  int previousSpeedStacks = (int)timedPowers[FAST].stacks - (int)timedPowers[SLOW].stacks;
  TimedPower &effect = timedPowers[power];
  if (effect.stacks < 2) effect.stacks++;
  effect.remaining = POWER_DURATION_MS;
  applyPowerChanges(previousSpeedStacks);
  drawHud();
}

void updatePowerTimers() {
  unsigned long now = millis();
  unsigned long elapsed = now - powerClock;
  powerClock = now;
  bool hadPowers = catchRemaining || laserRemaining || multiballRemaining;
  for (int i = 0; i < 4; i++) hadPowers = hadPowers || timedPowers[i].remaining;
  if (multiballRemaining > 0) {
    if (elapsed >= multiballRemaining) {
      multiballRemaining = 0;
      clearExtraBalls();
    } else multiballRemaining -= elapsed;
  }
  if (catchRemaining > 0) {
    if (elapsed >= catchRemaining) {
      catchRemaining = 0;
      ballCaught = false;
      for (int i = 0; i < 2; i++) extraBalls[i].caught = false;
    } else catchRemaining -= elapsed;
  }
  if (laserRemaining > 0) {
    if (elapsed >= laserRemaining) {
      laserRemaining = 0;
      laserShots = 0;
      drawHud();
    } else laserRemaining -= elapsed;
  }
  int previousSpeedStacks = (int)timedPowers[FAST].stacks - (int)timedPowers[SLOW].stacks;
  bool changed = false;
  for (int i = 0; i < 4; i++) {
    TimedPower &effect = timedPowers[i];
    if (!effect.stacks) continue;
    if (elapsed >= effect.remaining) {
      effect.stacks = 0;
      effect.remaining = 0;
      changed = true;
    } else {
      effect.remaining -= elapsed;
    }
  }
  if (changed) applyPowerChanges(previousSpeedStacks);
  bool hasPowers = catchRemaining || laserRemaining || multiballRemaining;
  for (int i = 0; i < 4; i++) hasPowers = hasPowers || timedPowers[i].remaining;
  if (hadPowers && (now - laserHudClock >= 200 || !hasPowers || changed)) {
    laserHudClock = now;
    drawHud();
  }
}

void clearPowers() {
  clearExtraBalls();
  multiballRemaining = 0;
  catchRemaining = 0;
  laserRemaining = 0;
  laserShots = 0;
  ballCaught = false;
  int previousSpeedStacks = (int)timedPowers[FAST].stacks - (int)timedPowers[SLOW].stacks;
  for (int i = 0; i < 4; i++) {
    timedPowers[i].stacks = 0;
    timedPowers[i].remaining = 0;
  }
  applyPowerChanges(previousSpeedStacks);
}

void addExtraBall() {
  for (int i = 0; i < 2; i++) {
    if (!extraBalls[i].active) {
      ExtraBall &ball = extraBalls[i];
      ball.active = true;
      ball.caught = ballCaught || waitingForLaunch;
      ball.offset = ball_x - paddle_x;
      ball.x = ball.previousX = ball_x;
      ball.y = ball.previousY = ball_y;
      ball.vx = -ball_speed_x;
      ball.vy = ball_speed_y;
      if (fabsf(ball.vx) < 0.1f) {
        ball.vx = (i == 0 ? 1.0f : -1.0f) * fabsf(ball.vy) * 0.5f;
      }
      ball.lastX = lastBrickX;
      ball.lastY = lastBrickY;
      return;
    }
  }
}

void clearExtraBalls() {
  for (int i = 0; i < 2; i++) {
    if (extraBalls[i].active) {
      restoreBallArea((int)extraBalls[i].previousX, (int)extraBalls[i].previousY);
      extraBalls[i].active = false;
    }
  }
}

void drawExtraBalls() {
  for (int i = 0; i < 2; i++) {
    if (extraBalls[i].active) {
      drawBall(extraBalls[i].x, extraBalls[i].y);
    }
  }
}

void updateExtraBalls() {
  float mainX = ball_x, mainY = ball_y, mainVx = ball_speed_x, mainVy = ball_speed_y;
  float mainOffset = caughtOffset;
  bool mainCaught = ballCaught;
  int mainLastX = lastBrickX, mainLastY = lastBrickY;
  processingExtraBall = true;
  for (int i = 0; i < 2; i++) {
    ExtraBall &ball = extraBalls[i];
    if (!ball.active) continue;
    ball_x = ball.x; ball_y = ball.y;
    ball_speed_x = ball.vx; ball_speed_y = ball.vy;
    ballCaught = ball.caught; caughtOffset = ball.offset;
    lastBrickX = ball.lastX; lastBrickY = ball.lastY;
    extraBallLost = false;
    if (ballCaught) {
      caughtOffset = constrain(caughtOffset, 0.0f, (float)PADDLE_WIDTH);
      ball_x = paddle_x + caughtOffset;
      ball_y = paddle_y - BALL_SIZE - 1;
    } else {
      moveBall();
    }
    if (extraBallLost) {
      restoreBallArea((int)ball.previousX, (int)ball.previousY);
      ball.active = false;
    } else {
      ball.x = ball_x; ball.y = ball_y;
      ball.vx = ball_speed_x; ball.vy = ball_speed_y;
      ball.caught = ballCaught; ball.offset = caughtOffset;
      ball.lastX = lastBrickX; ball.lastY = lastBrickY;
    }
    if (game_over || levelCleared) break;
  }
  processingExtraBall = false;
  ball_x = mainX; ball_y = mainY;
  ball_speed_x = mainVx; ball_speed_y = mainVy;
  ballCaught = mainCaught; caughtOffset = mainOffset;
  lastBrickX = mainLastX; lastBrickY = mainLastY;
}

void fireLaser() {
  if (laserRemaining == 0 || laserShots == 0) return;
  for (int i = 0; i < MAX_PROJECTILES; i++) {
    if (!projectiles[i].active) {
      projectiles[i] = { true, paddle_x + PADDLE_WIDTH / 2 - PROJECTILE_WIDTH / 2,
                         paddle_y - PROJECTILE_HEIGHT };
      playSound(SOUND_LASER);
      laserShots--;
      if (laserShots == 0) laserRemaining = 0;
      drawHud();
      return;
    }
  }
}

void drawProjectiles() {
  for (int i = 0; i < MAX_PROJECTILES; i++) {
    if (projectiles[i].active) {
      tft.fillRect(projectiles[i].x, projectiles[i].y, PROJECTILE_WIDTH, PROJECTILE_HEIGHT, TFT_CYAN);
    }
  }
}

void clearProjectiles() {
  for (int i = 0; i < MAX_PROJECTILES; i++) {
    if (projectiles[i].active) {
      restoreCapsuleArea(projectiles[i].x, projectiles[i].y);
      projectiles[i].active = false;
    }
  }
}

void updateProjectiles() {
  for (int i = 0; i < MAX_PROJECTILES; i++) {
    Projectile &shot = projectiles[i];
    if (!shot.active) continue;
    restoreCapsuleArea(shot.x, shot.y);
    int previousY = shot.y;
    shot.y -= PROJECTILE_SPEED;
    if (shot.y < HUD_HEIGHT) {
      shot.active = false;
      continue;
    }
    bool hit = false;
    for (int y = BRICK_ROWS - 1; y >= 0 && !hit; y--) {
      for (int x = 0; x < BRICK_COLUMNS && !hit; x++) {
        if (bricks[x][y].type == EMPTY) continue;
        int bx = BRICK_OFFSET_X + x * (BRICK_WIDTH + BRICK_GAP);
        int by = BRICK_OFFSET_Y + y * (BRICK_HEIGHT + BRICK_GAP);
        if (shot.x < bx + BRICK_WIDTH && shot.x + PROJECTILE_WIDTH > bx &&
            shot.y < by + BRICK_HEIGHT && previousY + PROJECTILE_HEIGHT > by) {
          BrickType type = bricks[x][y].type;
          soundBrick(type);
          shot.active = false;
          hitBrick(x, y);
          drawHud();
          checkLevelCleared();
          hit = true;
        }
      }
    }
    if (game_over || levelCleared) return;
  }
}

void drawPaddle() {
  tft.fillRect(paddle_x, paddle_y, PADDLE_WIDTH, PADDLE_HEIGHT, TFT_WHITE);
  tft.drawFastHLine(paddle_x + 2, paddle_y + PADDLE_HEIGHT - 2, PADDLE_WIDTH - 4, TFT_CYAN);
}

void drawBall(float x, float y) {
  tft.fillCircle((int)x, (int)y, BALL_SIZE, TFT_WHITE);
  tft.fillCircle((int)x - BALL_SIZE / 3, (int)y - BALL_SIZE / 3, 1, TFT_CYAN);
}

void drawHud() {
  char text[40];
  unsigned long seconds = levelTimeRemaining / 1000;
  snprintf(text, sizeof(text), "P:%d V:%d N:%d %lu:%02lu",
           score, lives, currentLevel + 1, seconds / 60, seconds % 60);
  tft.fillRect(0, 0, SCREEN_WIDTH, HUD_HEIGHT, TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  int statsFont = (tft.fontsLoaded() & 0x0004) ? 2 : 4;
  tft.drawString(text, 3, statsFont == 2 ? 6 : 2, statsFont);
  int powerStart = 3 + tft.textWidth(text, statsFont) + 5;
  const PowerType order[] = { EXPAND, SHRINK, SLOW, FAST, CATCH, LASER, MULTIBALL };
  const uint8_t digits[10][5] = {
    {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7}, {5,5,7,1,1},
    {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,1,1}, {7,5,7,5,7}, {7,5,7,1,7}
  };
  int slot = 0;
  for (int i = 0; i < 7 && powerStart + (slot + 1) * 30 <= SCREEN_WIDTH - 2; i++) {
    PowerType power = order[i];
    unsigned long remaining = power <= FAST ? timedPowers[power].remaining :
                              power == CATCH ? catchRemaining :
                              power == LASER ? laserRemaining : multiballRemaining;
    if (!remaining) continue;
    int x = powerStart + slot++ * 30;
    bool negative = power == SHRINK || power == FAST;
    uint16_t color = negative ? TFT_RED : TFT_GREEN;
    tft.drawRect(x, 3, 29, 24, color);
    if (power == LASER) {
      tft.fillTriangle(x + 8, 5, x + 3, 13, x + 7, 13, TFT_CYAN);
      tft.fillTriangle(x + 7, 11, x + 11, 11, x + 4, 20, TFT_CYAN);
    } else {
      for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 3; col++) {
          if (POWER_GLYPHS[power][row] & (1 << (2 - col)))
            tft.fillRect(x + 2 + col * 2, 8 + row * 2, 2, 2, color);
        }
      }
    }
    int seconds = (remaining + 999) / 1000;
    if (tft.fontsLoaded() & 0x0004) {
      snprintf(text, sizeof(text), "%d", seconds);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString(text, x + 10, 5, 2);
    } else {
      int first = seconds >= 10 ? 1 : seconds;
      int count = seconds >= 10 ? 2 : 1;
      for (int digit = 0; digit < count; digit++) {
        int value = digit == 0 ? first : seconds % 10;
        for (int row = 0; row < 5; row++)
          for (int col = 0; col < 3; col++)
            if (digits[value][row] & (1 << (2 - col)))
              tft.fillRect(x + 10 + digit * 8 + col * 2, 8 + row * 2, 2, 2, TFT_WHITE);
      }
    }
    if (power == LASER) {
      for (int shot = 0; shot < laserShots; shot++)
        tft.fillRect(x + 4 + shot * 2, 23, 1, 2, TFT_YELLOW);
    }
  }
  tft.drawFastHLine(0, HUD_HEIGHT - 1, SCREEN_WIDTH, TFT_WHITE);
}

void prepareBall() {
  lastBrickX = -1;
  lastBrickY = -1;
  paddle_x = (SCREEN_WIDTH - PADDLE_WIDTH) / 2;
  paddle_y = PADDLE_Y;
  ball_x = paddle_x + PADDLE_WIDTH / 2.0f;
  ball_y = paddle_y - BALL_SIZE - 1;
  int speedLevel = min(currentLevel, 2);
  float speed = DIFFICULTY_SPEED[difficulty] * (1.0f + 0.1f * speedLevel);
  ball_speed_x = speed;
  ball_speed_y = -speed;
  waitingForLaunch = true;
}

void showEndScreen() {
  tft.fillScreen(TFT_BLACK);
  drawMenuBorder();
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
    drawOptionBox(SCREEN_WIDTH / 2, 107, 240, endSelection == 0);
    tft.drawCentreString("Jugar de nuevo", SCREEN_WIDTH / 2, 110, 4);
    tft.setTextColor(endSelection == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    drawOptionBox(SCREEN_WIDTH / 2, 142, 240, endSelection == 1);
    tft.drawCentreString("Menu principal", SCREEN_WIDTH / 2, 145, 4);
  } else {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    char bonusText[48];
    snprintf(bonusText, sizeof(bonusText), "Tiempo +%d  Dificultad +%d", lastTimeBonus, finalDifficultyBonus);
    if (tft.fontsLoaded() & 0x0004) {
      tft.drawCentreString(bonusText, SCREEN_WIDTH / 2, 110, 2);
    } else {
      snprintf(bonusText, sizeof(bonusText), "Bonus: +%d", lastTimeBonus + finalDifficultyBonus);
      tft.drawCentreString(bonusText, SCREEN_WIDTH / 2, 110, 4);
    }
    tft.drawCentreString("Volver al menu", SCREEN_WIDTH / 2, 145, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  drawMenuHelp(win ? "" : "Izq/Der: elegir", "Accion: confirmar");
}

void resetGame() {
  playSound(SOUND_START);
  game_over = false;
  win = false;
  lives = INITIAL_LIVES;
  score = 0;
  lastTimeBonus = 0;
  finalDifficultyBonus = 0;
  currentLevel = 0;
  ballRadius = DIFFICULTY_RADIUS[difficulty];
  loadLevel();
}

void loadLevel() {
  ledEventActive = false;
  levelTimeRemaining = LEVEL_TIME_MS;
  clearCapsules();
  clearProjectiles();
  clearPowers();
  levelCleared = false;
  prepareBall();

  prev_ball_x = ball_x;
  prev_ball_y = ball_y;
  prev_paddle_x = paddle_x;
  prevPaddleWidth = paddleWidth;

  for (int i = 0; i < BRICK_COLUMNS; i++) {
    for (int j = 0; j < BRICK_ROWS; j++) {
      Brick &brick = bricks[i][j];
      brick.type = (LEVELS[currentLevel][j] & (1u << i)) ? NORMAL : EMPTY;
      brick.hits = brick.type == EMPTY ? 0 : 1;
      if (brick.type == EMPTY) continue;

      // Las posiciones base resistentes se reducen en Facil y aumentan en Dificil.
      bool baseResistant = (i + j * 2) % 5 == 1 ||
                           (currentLevel >= 3 && (i + j * 3) % 6 == 0);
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
      if (currentLevel == 3) {
        if (j == 2 && (i == 1 || i == 6)) {
          brick.type = INDESTRUCTIBLE;
          brick.hits = 0;
        } else if (j == 1 && (i == 2 || i == 5)) {
          brick.type = RESISTANT_3;
          brick.hits = 3;
        }
      } else if (currentLevel == 4) {
        if ((j == 2 && (i == 1 || i == 6)) ||
            (j == 3 && (i == 0 || i == 7))) {
          brick.type = INDESTRUCTIBLE;
          brick.hits = 0;
        } else if (j == 3 && (i == 2 || i == 5)) {
          brick.type = RESISTANT_3;
          brick.hits = 3;
        } else if (j == 4 && (i == 3 || i == 4)) {
          brick.type = EXPLOSIVE;
          brick.hits = 1;
        }
      }
    }
  }

  // Reemplazar solo ladrillos normales, sin tocar especiales fijos.
  int rewardsRemaining = currentLevel + 4;
  if (currentLevel == 2) {
    // Adyacentes a los dos explosivos para poder probar su interaccion.
    for (int i = 3; i <= 4; i++) {
      bricks[i][1].type = REWARD;
      bricks[i][1].hits = 1;
      rewardsRemaining--;
    }
  }
  for (int j = BRICK_ROWS - 1; j >= 0 && rewardsRemaining > 0; j--) {
    for (int i = 0; i < BRICK_COLUMNS && rewardsRemaining > 0; i++) {
      if (bricks[i][j].type == NORMAL && (i + j) % 2 == 0) {
        bricks[i][j].type = REWARD;
        bricks[i][j].hits = 1;
        rewardsRemaining--;
      }
    }
  }
  for (int j = BRICK_ROWS - 1; j >= 0 && rewardsRemaining > 0; j--) {
    for (int i = 0; i < BRICK_COLUMNS && rewardsRemaining > 0; i++) {
      if (bricks[i][j].type == NORMAL) {
        bricks[i][j].type = REWARD;
        bricks[i][j].hits = 1;
        rewardsRemaining--;
      }
    }
  }
  // Garantizar las recompensas de los niveles nuevos incluso en dificultad alta.
  for (int j = BRICK_ROWS - 1; currentLevel >= 3 && j >= 0 && rewardsRemaining > 0; j--) {
    for (int i = 0; i < BRICK_COLUMNS && rewardsRemaining > 0; i++) {
      if (bricks[i][j].type == RESISTANT_2) {
        bricks[i][j].type = REWARD;
        bricks[i][j].hits = 1;
        rewardsRemaining--;
      }
    }
  }

  tft.fillScreen(TFT_BLACK);
  drawHud();
  tft.drawFastVLine(0, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  tft.drawFastVLine(SCREEN_WIDTH - 1, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  drawBricks();
  drawPaddle();
  drawBall(ball_x, ball_y);
  powerClock = millis();
  levelClock = powerClock;
  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (capsules[i].active) drawCapsule(capsules[i]);
  }
}
