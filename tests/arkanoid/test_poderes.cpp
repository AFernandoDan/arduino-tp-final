#include <cassert>
#include <iostream>
#include "poderes.h"

unsigned long now = 0;
unsigned long millis() { return now; }
void noop() {}

int main() {
  TimedPower effects[TIMED_POWER_COUNT] = {};
  unsigned long clock = 0, catchTime = 0, laserTime = 0, hudClock = 0, multiTime = 0;
  int shots = 0, x = 100, width = 64, lives = 3, radius = 6, baseRadius = 6;
  float vx = 2, vy = -2;
  bool caught = false;
  ExtraBall extras[MAX_EXTRA_BALLS] = {};
  PowerContext powers = { effects, clock, catchTime, laserTime, hudClock, multiTime,
                          shots, x, width, lives, radius, baseRadius, vx, vy, caught,
                          extras, noop, noop, noop, noop };

  powers.activatePower(BALL_GROW);
  assert(radius == 8 && effects[BALL_GROW].remaining == 15000);
  powers.activatePower(BALL_GROW);
  powers.activatePower(BALL_GROW);
  assert(radius == 10 && effects[BALL_GROW].stacks == 2);
  powers.activatePower(BALL_SHRINK);
  assert(radius == 8 && effects[BALL_SHRINK].remaining == 10000);
  now = 10000;
  powers.updatePowerTimers();
  assert(radius == 10 && effects[BALL_SHRINK].stacks == 0);
  now = 15000;
  powers.updatePowerTimers();
  assert(radius == 6 && effects[BALL_GROW].stacks == 0);
  baseRadius = 5;
  powers.activatePower(BALL_SHRINK);
  powers.activatePower(BALL_SHRINK);
  assert(radius == 1);
  powers.clearPowers();
  assert(radius == 5);
  std::cout << "Pruebas de poderes de tamano: OK\n";
}
