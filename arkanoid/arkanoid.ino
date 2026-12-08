#include <TFT_eSPI.h>
#include "botones.h"
#include "capsulas.h"
#include "configuracion.h"
#include "hud.h"
#include "ladrillos.h"
#include "led.h"
#include "niveles.h"
#include "pantallas.h"
#include "pelota.h"
#include "poderes.h"
#include "proyectiles.h"
#include "record.h"
#include "sonido.h"
#include "volante.h"

// TFT_eSPI toma el controlador ILI9341 y los pines definidos en build_opt.h.
TFT_eSPI tft = TFT_eSPI();

const float DIFFICULTY_SPEED[] = { 1.6f, 2.0f, 2.4f };
const int WHEEL_BONUS = 500;
const int DIFFICULTY_RADIUS[] = { 7, 6, 5 };
const char *const DIFFICULTY_NAMES[] = { "Facil", "Normal", "Dificil" };
int difficulty = 1;
int difficultySelection = 1;
int currentLevel = 0;
bool levelCleared = false;

BallState ball = { 0, 0, 0, 0, BALL_SPEED, -BALL_SPEED, 6 };
int baseBallRadius = 6;
int previousBallRadius = 6;
PaddleState paddle = { 0, 0, 0, BASE_PADDLE_WIDTH, BASE_PADDLE_WIDTH };

Brick bricks[BRICK_COLUMNS][BRICK_ROWS];
int lastBrickX = -1, lastBrickY = -1;

TimedPower timedPowers[TIMED_POWER_COUNT] = {};
unsigned long powerClock = 0;
unsigned long catchRemaining = 0, laserRemaining = 0;
int laserShots = 0;
unsigned long laserHudClock = 0;
bool ballCaught = false;
float caughtOffset = 0;
ExtraBall extraBalls[MAX_EXTRA_BALLS] = {};
unsigned long multiballRemaining = 0;
Projectile projectiles[MAX_PROJECTILES] = {};
Capsule capsules[MAX_CAPSULES] = {};

bool game_over = false;
bool win = false;
int lives = INITIAL_LIVES;
int score = 0;
int sessionRecord = 0;
unsigned long levelTimeRemaining = LEVEL_TIME_MS;
unsigned long levelClock = 0;
int lastTimeBonus = 0;
int finalDifficultyBonus = 0;
bool waitingForLaunch = true;

DebouncedButton btnLeft;
DebouncedButton btnRight;
DebouncedButton btnAction;
DebouncedButton btnPause;

enum ControlMode { CONTROL_BUTTONS, CONTROL_WHEEL };
ControlMode controlMode = CONTROL_BUTTONS;
int controlSelection = CONTROL_BUTTONS;

enum Screen { MAIN_MENU, DIFFICULTY_MENU, CONTROL_MENU, PLAYING, PAUSE_MENU, CONFIRM_MENU, LEVEL_TRANSITION, END_MENU };
Screen screen = MAIN_MENU;
Screen controlMenuReturn = MAIN_MENU;
int mainSelection = 0;
int pauseSelection = 0;
int confirmSelection = 1; // No
int endSelection = 0;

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
bool moveBall(BallMotion &motion, bool isExtraBall);
bool moveExtraBall(BallMotion &motion);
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
void drawControlMenu();
void openControlMenu(Screen returnScreen);
void drawLevelTransition();
void loadLevel();
void updateLevelTimer();
void drawPaddle();
void drawBall(float x, float y);
void drawBrick(int x, int y);
void hitBrick(int x, int y);
void processBrickHit(int x, int y);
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
void fireLaser();
void updateProjectiles();
void clearProjectiles();
void drawProjectiles();
void updateExtraBalls();
void drawExtraBalls();
void clearExtraBalls();
void addExtraBall();

void lifeGainSound() { playSound(SOUND_LIFE_GAIN); }

PowerContext powers = {
  timedPowers, powerClock, catchRemaining, laserRemaining, laserHudClock, multiballRemaining,
  laserShots, paddle.x, paddle.width, lives, ball.radius, baseBallRadius,
  ball.vx, ball.vy, ballCaught, extraBalls,
  addExtraBall, clearExtraBalls, drawHud, lifeGainSound
};

ExtraBallContext extraBallContext = {
  extraBalls, paddle.x, paddle.y, paddle.width, ball.radius, game_over, levelCleared,
  moveExtraBall, restoreBallArea
};

void setup() {
  ledInit();
  btnLeft.begin(BTN_LEFT);
  btnRight.begin(BTN_RIGHT);
  btnAction.begin(BTN_ACTION);
  btnPause.begin(BTN_PAUSE);
  buzzerInit();
  randomSeed(esp_random());

  tft.begin();
  tft.setRotation(1);
  tft.fillScreen(TFT_BLACK);

  sessionRecord = loadRecord();
  drawMainMenu();
}

bool updateScreens();
void updateMainMenu();
void updateDifficultyMenu();
void updateControlMenu();
bool updatePlayingScreen();
void updatePauseMenu();
void updateConfirmMenu();
void updateLevelTransition();
void updateEndMenu();

void loop() {
  updateSound();
  btnLeft.update();
  btnRight.update();
  btnAction.update();
  btnPause.update();

  if (!updateScreens()) return;
  updateLed(screen == PLAYING, screen == PAUSE_MENU || screen == CONFIRM_MENU);
  delay(1);
}

bool updateScreens() {
  if (screen != PLAYING && btnAction.wasPressed()) playSound(SOUND_CONFIRM);
  if ((screen == DIFFICULTY_MENU || screen == CONTROL_MENU || screen == CONFIRM_MENU) && btnPause.wasPressed()) playSound(SOUND_BACK);

  switch (screen) {
    case MAIN_MENU: updateMainMenu(); break;
    case DIFFICULTY_MENU: updateDifficultyMenu(); break;
    case CONTROL_MENU: updateControlMenu(); break;
    case PLAYING: return updatePlayingScreen();
    case PAUSE_MENU: updatePauseMenu(); break;
    case CONFIRM_MENU: updateConfirmMenu(); break;
    case LEVEL_TRANSITION: updateLevelTransition(); break;
    case END_MENU: updateEndMenu(); break;
  }
  return true;
}

void updateMainMenu() {
  if (btnLeft.wasPressed() || btnRight.wasPressed()) {
    mainSelection = 1 - mainSelection;
    playSound(SOUND_NAV);
    drawMainMenu();
  } else if (btnAction.wasPressed()) {
    if (mainSelection == 0) {
      openControlMenu(MAIN_MENU);
    } else {
      difficultySelection = difficulty;
      screen = DIFFICULTY_MENU;
      drawDifficultyMenu();
    }
  }
}

void openControlMenu(Screen returnScreen) {
  controlMenuReturn = returnScreen;
  controlSelection = controlMode;
  screen = CONTROL_MENU;
  drawControlMenu();
}

void updateControlMenu() {
  if (btnPause.wasPressed()) {
    screen = controlMenuReturn;
    if (screen == MAIN_MENU) drawMainMenu();
    else if (screen == CONFIRM_MENU) drawConfirmation();
    else showEndScreen();
  } else if (btnLeft.wasPressed() || btnRight.wasPressed()) {
    controlSelection = 1 - controlSelection;
    playSound(SOUND_NAV);
    drawControlMenu();
  } else if (btnAction.wasPressed()) {
    controlMode = static_cast<ControlMode>(controlSelection);
    if (controlMode == CONTROL_WHEEL) Volante::iniciar();
    resetGame();
    screen = PLAYING;
  }
}

void updateDifficultyMenu() {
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
}

bool updatePlayingScreen() {
  updatePowerTimers();
  updateLevelTimer();
  if (btnPause.wasPressed()) {
    stopSound();
    playSound(SOUND_PAUSE);
    pauseSelection = 0;
    screen = PAUSE_MENU;
    updateLed(screen == PLAYING, screen == PAUSE_MENU || screen == CONFIRM_MENU);
    drawPauseMenu();
    return false;
  }
  handleGameplay();
  if (!game_over && !levelCleared) updateExtraBalls();
  if (!game_over && !levelCleared) updateCapsules();
  if (!game_over && !levelCleared) updateProjectiles();
  drawGame();
  if (game_over) {
    clearCapsules();
    clearProjectiles();
    if (controlMode == CONTROL_WHEEL) score += WHEEL_BONUS;
    if (score > sessionRecord) {
      sessionRecord = score;
      saveRecord(sessionRecord);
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
  return true;
}

void updatePauseMenu() {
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
}

void updateConfirmMenu() {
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
      openControlMenu(CONFIRM_MENU);
    } else {
      clearCapsules();
      clearProjectiles();
      screen = MAIN_MENU;
      drawMainMenu();
    }
  }
}

void updateLevelTransition() {
  if (btnAction.wasPressed()) {
    currentLevel++;
    loadLevel();
    screen = PLAYING;
  }
}

void updateEndMenu() {
  if (win && btnAction.wasPressed()) {
    screen = MAIN_MENU;
    drawMainMenu();
  } else if (!win && (btnLeft.wasPressed() || btnRight.wasPressed())) {
    endSelection = 1 - endSelection;
    playSound(SOUND_NAV);
    showEndScreen();
  } else if (!win && btnAction.wasPressed()) {
    if (endSelection == 0) {
      openControlMenu(END_MENU);
    } else {
      screen = MAIN_MENU;
      drawMainMenu();
    }
  }
}

void drawMainMenu() {
  Pantallas::menuPrincipal(tft, mainSelection, sessionRecord, DIFFICULTY_NAMES[difficulty]);
}

void drawDifficultyMenu() {
  Pantallas::dificultad(tft, difficultySelection, DIFFICULTY_NAMES);
}

void drawControlMenu() {
  Pantallas::controles(tft, controlSelection);
}

void drawLevelTransition() {
  Pantallas::transicionNivel(tft, currentLevel, lastTimeBonus);
}

void drawPauseMenu() {
  Pantallas::pausa(tft, pauseSelection);
}

void drawConfirmation() {
  Pantallas::confirmacion(tft, pauseSelection, confirmSelection);
}

void restoreGameScreen() {
  tft.fillScreen(TFT_BLACK);
  drawHud();
  tft.drawFastVLine(0, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  tft.drawFastVLine(SCREEN_WIDTH - 1, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  drawBricks();
  drawPaddle();
  drawBall(ball.x, ball.y);
  drawExtraBalls();
  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (capsules[i].active) drawCapsule(capsules[i]);
  }
  drawProjectiles();
  ball.previousX = ball.x;
  ball.previousY = ball.y;
  paddle.previousX = paddle.x;
  paddle.previousWidth = paddle.width;
}

void handleGameplay() {
  if (controlMode == CONTROL_WHEEL) {
    paddle.x = Volante::posicion(FIELD_EDGE, SCREEN_WIDTH - FIELD_EDGE - paddle.width);
  } else {
    if (btnLeft.isPressed()) {
      paddle.x -= PADDLE_SPEED;
    }
    if (btnRight.isPressed()) {
      paddle.x += PADDLE_SPEED;
    }
  }

  if (paddle.x < FIELD_EDGE) {
    paddle.x = FIELD_EDGE;
  }
  if (paddle.x > SCREEN_WIDTH - FIELD_EDGE - paddle.width) {
    paddle.x = SCREEN_WIDTH - FIELD_EDGE - paddle.width;
  }

  if (btnAction.wasPressed()) {
    if (ballCaught) playSound(SOUND_RELEASE);
    if (waitingForLaunch || ballCaught) {
      waitingForLaunch = false;
      ballCaught = false;
    }
    for (int i = 0; i < MAX_EXTRA_BALLS; i++) extraBalls[i].caught = false;
    fireLaser();
  }
  if (waitingForLaunch || ballCaught) {
    float offset = ballCaught ? constrain(caughtOffset, 0.0f, (float)paddle.width) : paddle.width / 2.0f;
    ball.x = paddle.x + offset;
    ball.y = paddle.y - ball.radius - 1;
  } else {
    BallMotion motion = {
      ball.x, ball.y, ball.vx, ball.vy, caughtOffset, ballCaught, lastBrickX, lastBrickY
    };
    moveBall(motion, false);
  }
}

bool moveExtraBall(BallMotion &motion) {
  return moveBall(motion, true);
}

// Devuelve true solo cuando se pierde una pelota extra.
bool moveBall(BallMotion &motion, bool isExtraBall) {
  Pelota::avanzar(motion.x, motion.y, motion.vx, motion.vy, ball.radius);
  if (motion.y + ball.radius > SCREEN_HEIGHT) {
    if (isExtraBall) return true;
    for (int i = 0; i < MAX_EXTRA_BALLS; i++) {
      if (extraBalls[i].active) {
        ExtraBall &other = extraBalls[i];
        restoreBallArea((int)other.previousX, (int)other.previousY);
        ball.x = other.x;
        ball.y = other.y;
        ball.vx = other.vx;
        ball.vy = other.vy;
        ballCaught = other.caught;
        caughtOffset = other.offset;
        lastBrickX = other.lastX;
        lastBrickY = other.lastY;
        other.active = false;
        return false;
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
    return false;
  }

  if (Pelota::rebotarPaleta(motion.x, motion.y, motion.vx, motion.vy, ball.radius,
                            paddle.x, paddle.y, paddle.width)) {
    if (catchRemaining > 0) {
      motion.caught = true;
      playSound(SOUND_CATCH);
      motion.offset = constrain(motion.x - paddle.x, 0.0f, (float)paddle.width);
      motion.y = paddle.y - ball.radius - 1;
    }
    buzzerImpact();
  }

  int ball_grid_x = (int)((motion.x - BRICK_OFFSET_X) / (float)(BRICK_WIDTH + BRICK_GAP));
  int ball_grid_y = (int)((motion.y - BRICK_OFFSET_Y) / (float)(BRICK_HEIGHT + BRICK_GAP));

  if (motion.x < BRICK_OFFSET_X || motion.y < BRICK_OFFSET_Y ||
      ball_grid_x < 0 || ball_grid_x >= BRICK_COLUMNS ||
      ball_grid_y < 0 || ball_grid_y >= BRICK_ROWS ||
      bricks[ball_grid_x][ball_grid_y].type == EMPTY) {
    motion.lastX = -1;
    motion.lastY = -1;
  } else if (ball_grid_x != motion.lastX || ball_grid_y != motion.lastY) {
    motion.lastX = ball_grid_x;
    motion.lastY = ball_grid_y;
    motion.vy = -motion.vy;
    processBrickHit(ball_grid_x, ball_grid_y);
  }
  return false;
}

void drawGame() {
  tft.fillCircle((int)ball.previousX, (int)ball.previousY, previousBallRadius, TFT_BLACK);
  for (int i = 0; i < MAX_EXTRA_BALLS; i++) {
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
          ball.previousX + previousBallRadius >= bx && ball.previousX - previousBallRadius < bx + BRICK_WIDTH &&
          ball.previousY + previousBallRadius >= by && ball.previousY - previousBallRadius < by + BRICK_HEIGHT) {
        drawBrick(x, y);
      }
    }
  }
  tft.fillRect(paddle.previousX, paddle.y, paddle.previousWidth, PADDLE_HEIGHT, TFT_BLACK);

  drawPaddle();
  drawBall(ball.x, ball.y);
  drawExtraBalls();
  tft.drawFastVLine(0, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  tft.drawFastVLine(SCREEN_WIDTH - 1, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);

  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (capsules[i].active) drawCapsule(capsules[i]);
  }
  drawProjectiles();

  ball.previousX = ball.x;
  ball.previousY = ball.y;
  previousBallRadius = ball.radius;
  paddle.previousX = paddle.x;
  paddle.previousWidth = paddle.width;
  for (int i = 0; i < MAX_EXTRA_BALLS; i++) {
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
  Ladrillos::dibujar(tft, bricks[x][y], x, y);
}

void hitBrick(int x, int y) {
  Ladrillos::golpear(bricks, x, y, score, drawBrick, spawnCapsule);
}

void checkLevelCleared() {
  if (Ladrillos::quedanDestructibles(bricks)) return;
  updateLevelTimer();
  lastTimeBonus = Niveles::bonusTiempo(levelTimeRemaining);
  score += lastTimeBonus;
  if (currentLevel + 1 == Niveles::cantidad()) {
    finalDifficultyBonus = Niveles::bonusDificultad(difficulty);
    score += finalDifficultyBonus;
    win = true;
    game_over = true;
  } else {
    levelCleared = true;
  }
}

void updateLevelTimer() {
  if (Niveles::actualizarTiempo(millis(), levelClock, levelTimeRemaining)) drawHud();
}

void drawCapsule(const Capsule &capsule) {
  Capsulas::dibujar(tft, capsule);
}

void restoreCapsuleArea(int x, int y) {
  restoreArea(x, y, CAPSULE_WIDTH, CAPSULE_HEIGHT);
}

void restoreBallArea(int x, int y) {
  restoreArea(x - previousBallRadius, y - previousBallRadius,
              2 * previousBallRadius + 1, 2 * previousBallRadius + 1);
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
  Capsulas::limpiar(capsules, restoreCapsuleArea);
}

void spawnCapsule(int x, int y) {
  Capsulas::generar(capsules, x, y);
}

void collectCapsule(PowerType power) {
  playSound(power == SHRINK || power == FAST || power == BALL_SHRINK ? SOUND_NEGATIVE : SOUND_POSITIVE);
  if (power == EXTRA_LIFE && lives < MAX_LIVES) showLedEvent(LED_GREEN);
  else if (power == SHRINK || power == FAST || power == BALL_SHRINK) showLedEvent(LED_PURPLE);
  else showLedEvent(LED_BLUE);
  activatePower(power);
}

void updateCapsules() {
  Capsulas::actualizar(capsules, paddle.x, paddle.y, paddle.width, restoreCapsuleArea, collectCapsule);
}

void activatePower(PowerType power) {
  powers.activatePower(power);
}

void updatePowerTimers() {
  powers.updatePowerTimers();
}

void clearPowers() {
  powers.clearPowers();
}

void addExtraBall() {
  Pelota::agregarExtra(extraBalls, ball.x, ball.y, ball.vx, ball.vy,
                       ballCaught, waitingForLaunch, paddle.x, lastBrickX, lastBrickY);
}

void clearExtraBalls() {
  Pelota::limpiarExtras(extraBalls, restoreBallArea);
}

void drawExtraBalls() {
  Pelota::dibujarExtras(extraBalls, drawBall);
}

void updateExtraBalls() {
  Pelota::actualizarExtras(extraBallContext);
}

void fireLaser() {
  if (laserRemaining == 0 || laserShots == 0) return;
  if (Proyectiles::disparar(projectiles, paddle.x, paddle.y, paddle.width)) {
    playSound(SOUND_LASER);
    laserShots--;
    if (laserShots == 0) laserRemaining = 0;
    drawHud();
  }
}

void drawProjectiles() {
  Proyectiles::dibujar(tft, projectiles);
}

void clearProjectiles() {
  Proyectiles::limpiar(projectiles, restoreCapsuleArea);
}

void processBrickHit(int x, int y) {
  soundBrick(bricks[x][y].type);
  hitBrick(x, y);
  drawHud();
  checkLevelCleared();
}

void updateProjectiles() {
  Proyectiles::actualizar(projectiles, bricks, game_over, levelCleared, restoreCapsuleArea, processBrickHit);
}

void drawPaddle() {
  tft.fillRect(paddle.x, paddle.y, paddle.width, PADDLE_HEIGHT, TFT_WHITE);
  tft.drawFastHLine(paddle.x + 2, paddle.y + PADDLE_HEIGHT - 2, paddle.width - 4, TFT_CYAN);
}

void drawBall(float x, float y) {
  tft.fillCircle((int)x, (int)y, ball.radius, TFT_WHITE);
  tft.fillCircle((int)x - ball.radius / 3, (int)y - ball.radius / 3, 1, TFT_CYAN);
}

void drawHud() {
  HudData data = {};
  data.score = score;
  data.lives = lives;
  data.level = currentLevel;
  data.levelTimeRemaining = levelTimeRemaining;
  for (int i = 0; i < TIMED_POWER_COUNT; i++) data.powerRemaining[i] = timedPowers[i].remaining;
  data.powerRemaining[CATCH] = catchRemaining;
  data.powerRemaining[LASER] = laserRemaining;
  data.powerRemaining[MULTIBALL] = multiballRemaining;
  data.laserShots = laserShots;
  drawHudDisplay(tft, data);
}

void prepareBall() {
  lastBrickX = -1;
  lastBrickY = -1;
  paddle.x = (SCREEN_WIDTH - paddle.width) / 2;
  paddle.y = PADDLE_Y;
  ball.x = paddle.x + paddle.width / 2.0f;
  ball.y = paddle.y - ball.radius - 1;
  int speedLevel = min(currentLevel, 2);
  float speed = DIFFICULTY_SPEED[difficulty] * (1.0f + 0.1f * speedLevel);
  ball.vx = speed;
  ball.vy = -speed;
  waitingForLaunch = true;
}

void showEndScreen() {
  Pantallas::final(tft, win, score, sessionRecord, endSelection, lastTimeBonus,
                   finalDifficultyBonus, controlMode == CONTROL_WHEEL ? WHEEL_BONUS : 0);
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
  baseBallRadius = DIFFICULTY_RADIUS[difficulty];
  loadLevel();
}

void loadLevel() {
  clearLedEvent();
  levelTimeRemaining = LEVEL_TIME_MS;
  clearCapsules();
  clearProjectiles();
  clearPowers();
  levelCleared = false;
  prepareBall();

  ball.previousX = ball.x;
  ball.previousY = ball.y;
  previousBallRadius = ball.radius;
  paddle.previousX = paddle.x;
  paddle.previousWidth = paddle.width;

  Niveles::cargarLadrillos(bricks, currentLevel, difficulty);

  tft.fillScreen(TFT_BLACK);
  drawHud();
  tft.drawFastVLine(0, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  tft.drawFastVLine(SCREEN_WIDTH - 1, HUD_HEIGHT, SCREEN_HEIGHT - HUD_HEIGHT, TFT_WHITE);
  drawBricks();
  drawPaddle();
  drawBall(ball.x, ball.y);
  powerClock = millis();
  levelClock = powerClock;
  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (capsules[i].active) drawCapsule(capsules[i]);
  }
}
