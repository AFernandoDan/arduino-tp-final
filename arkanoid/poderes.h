#pragma once

#include "capsulas.h"
#include "pelota.h"

struct TimedPower {
  uint8_t stacks;
  unsigned long remaining;
};

// Referencias al estado compartido durante la migracion gradual del juego.
struct PowerContext {
  TimedPower (&timedPowers)[4];
  unsigned long &powerClock, &catchRemaining, &laserRemaining, &laserHudClock, &multiballRemaining;
  int &laserShots, &paddle_x, &paddleWidth, &lives;
  float &ball_speed_x, &ball_speed_y;
  bool &ballCaught;
  ExtraBall (&extraBalls)[2];
  void (*addExtraBall)();
  void (*clearExtraBalls)();
  void (*drawHud)();
  void (*lifeGainSound)();

  void applyPowerChanges(int previousSpeedStacks);
  void activatePower(PowerType power);
  void updatePowerTimers();
  void clearPowers();
};
