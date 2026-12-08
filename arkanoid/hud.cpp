#include "hud.h"
#include "configuracion.h"

void drawHudDisplay(TFT_eSPI &tft, const HudData &data) {
  char text[40];
  unsigned long seconds = data.levelTimeRemaining / 1000;
  snprintf(text, sizeof(text), "P:%d V:%d N:%d %lu:%02lu",
           data.score, data.lives, data.level + 1, seconds / 60, seconds % 60);
  tft.fillRect(0, 0, SCREEN_WIDTH, HUD_HEIGHT, TFT_BLACK);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  int statsFont = (tft.fontsLoaded() & 0x0004) ? 2 : 4;
  tft.drawString(text, 3, statsFont == 2 ? 6 : 2, statsFont);
  int powerStart = 3 + tft.textWidth(text, statsFont) + 5;
  const PowerType order[] = { EXPAND, SHRINK, SLOW, FAST, BALL_GROW, BALL_SHRINK, CATCH, LASER, MULTIBALL };
  const uint8_t digits[10][5] = {
    {7,5,5,5,7}, {2,6,2,2,7}, {7,1,7,4,7}, {7,1,7,1,7}, {5,5,7,1,1},
    {7,4,7,1,7}, {7,4,7,5,7}, {7,1,1,1,1}, {7,5,7,5,7}, {7,5,7,1,7}
  };
  int slot = 0;
  for (unsigned int i = 0; i < sizeof(order) / sizeof(order[0]) && powerStart + (slot + 1) * 30 <= SCREEN_WIDTH - 2; i++) {
    PowerType power = order[i];
    unsigned long remaining = data.powerRemaining[power];
    if (!remaining) continue;
    int x = powerStart + slot++ * 30;
    bool negative = power == SHRINK || power == FAST || power == BALL_SHRINK;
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
      for (int shot = 0; shot < data.laserShots; shot++)
        tft.fillRect(x + 4 + shot * 2, 23, 1, 2, TFT_YELLOW);
    }
  }
  tft.drawFastHLine(0, HUD_HEIGHT - 1, SCREEN_WIDTH, TFT_WHITE);
}
