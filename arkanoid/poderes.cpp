#include "poderes.h"
#include "configuracion.h"

namespace {
const unsigned long POSITIVE_POWER_DURATION_MS = 15000;
const unsigned long NEGATIVE_POWER_DURATION_MS = 10000;
}

void PowerContext::applyPowerChanges(int previousSpeedStacks) {
  int widthStacks = (int)timedPowers[EXPAND].stacks - (int)timedPowers[SHRINK].stacks;
  int newWidth = (int)roundf(BASE_PADDLE_WIDTH * (1.0f + 0.1f * widthStacks));
  if (newWidth != paddleWidth) {
    paddle_x += (paddleWidth - newWidth) / 2;
    paddleWidth = newWidth;
    paddle_x = constrain(paddle_x, FIELD_EDGE, SCREEN_WIDTH - FIELD_EDGE - paddleWidth);
  }
  int radiusStacks = (int)timedPowers[BALL_GROW].stacks - (int)timedPowers[BALL_SHRINK].stacks;
  ballRadius = max(1, baseBallRadius + radiusStacks * 2);

  int speedStacks = (int)timedPowers[FAST].stacks - (int)timedPowers[SLOW].stacks;
  float previousFactor = 1.0f + 0.1f * previousSpeedStacks;
  float newFactor = 1.0f + 0.1f * speedStacks;
  ball_speed_x *= newFactor / previousFactor;
  ball_speed_y *= newFactor / previousFactor;
  for (int i = 0; i < MAX_EXTRA_BALLS; i++) {
    if (extraBalls[i].active) {
      extraBalls[i].vx *= newFactor / previousFactor;
      extraBalls[i].vy *= newFactor / previousFactor;
    }
  }
}

void PowerContext::activatePower(PowerType power) {
  if (power == MULTIBALL) {
    multiballRemaining = POSITIVE_POWER_DURATION_MS;
    addExtraBall();
    drawHud();
    return;
  }
  if (power == CATCH) {
    catchRemaining = POSITIVE_POWER_DURATION_MS;
    drawHud();
    return;
  }
  if (power == LASER) {
    laserRemaining = POSITIVE_POWER_DURATION_MS;
    laserShots = 10;
    drawHud();
    return;
  }
  if (power == EXTRA_LIFE) {
    if (lives < MAX_LIVES) {
      lives++;
      drawHud();
      lifeGainSound();
    }
    return;
  }
  if (power < EXPAND || power > BALL_SHRINK) return;
  int previousSpeedStacks = (int)timedPowers[FAST].stacks - (int)timedPowers[SLOW].stacks;
  TimedPower &effect = timedPowers[power];
  if (effect.stacks < 2) effect.stacks++;
  effect.remaining = power == SHRINK || power == FAST || power == BALL_SHRINK
                       ? NEGATIVE_POWER_DURATION_MS : POSITIVE_POWER_DURATION_MS;
  applyPowerChanges(previousSpeedStacks);
  drawHud();
}

void PowerContext::updatePowerTimers() {
  unsigned long now = millis();
  unsigned long elapsed = now - powerClock;
  powerClock = now;
  bool hadPowers = catchRemaining || laserRemaining || multiballRemaining;
  for (int i = 0; i < TIMED_POWER_COUNT; i++) hadPowers = hadPowers || timedPowers[i].remaining;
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
      for (int i = 0; i < MAX_EXTRA_BALLS; i++) extraBalls[i].caught = false;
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
  for (int i = 0; i < TIMED_POWER_COUNT; i++) {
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
  for (int i = 0; i < TIMED_POWER_COUNT; i++) hasPowers = hasPowers || timedPowers[i].remaining;
  if (hadPowers && (now - laserHudClock >= 200 || !hasPowers || changed)) {
    laserHudClock = now;
    drawHud();
  }
}

void PowerContext::clearPowers() {
  clearExtraBalls();
  multiballRemaining = 0;
  catchRemaining = 0;
  laserRemaining = 0;
  laserShots = 0;
  ballCaught = false;
  int previousSpeedStacks = (int)timedPowers[FAST].stacks - (int)timedPowers[SLOW].stacks;
  for (int i = 0; i < TIMED_POWER_COUNT; i++) {
    timedPowers[i].stacks = 0;
    timedPowers[i].remaining = 0;
  }
  applyPowerChanges(previousSpeedStacks);
}
