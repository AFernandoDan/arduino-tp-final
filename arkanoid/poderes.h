#pragma once

#include "capsulas.h"
#include "pelota.h"

// Los poderes temporales acumulables ocupan los primeros indices de PowerType.
const int TIMED_POWER_COUNT = BALL_SHRINK + 1;

struct TimedPower {
  uint8_t stacks;
  unsigned long remaining;
};

// Referencias al estado compartido durante la migracion gradual del juego.
struct PowerContext {
  TimedPower (&timedPowers)[TIMED_POWER_COUNT];
  unsigned long &powerClock, &catchRemaining, &laserRemaining, &laserHudClock, &multiballRemaining;
  int &laserShots, &paddle_x, &paddleWidth, &lives;
  int &ballRadius, &baseBallRadius;
  float &ball_speed_x, &ball_speed_y;
  bool &ballCaught;
  ExtraBall (&extraBalls)[MAX_EXTRA_BALLS];
  void (*addExtraBall)();
  void (*clearExtraBalls)();
  void (*drawHud)();
  void (*lifeGainSound)();

  void applyPowerChanges(int previousSpeedStacks);
  void activatePower(PowerType power);
  void updatePowerTimers();
  void clearPowers();
};
