#pragma once

#include <TFT_eSPI.h>
#include "capsulas.h"

struct HudData {
  int score, lives, level;
  unsigned long levelTimeRemaining;
  unsigned long powerRemaining[POWER_COUNT];
  int laserShots;
};

void drawHudDisplay(TFT_eSPI &tft, const HudData &data);
