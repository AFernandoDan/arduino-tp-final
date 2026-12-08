#include "capsulas.h"

// Letras de 3x5 pixeles: E, R, L, V, G, P, +, C, D, M.
const uint8_t POWER_GLYPHS[POWER_COUNT][5] = {
  {7, 4, 6, 4, 7}, {6, 5, 6, 5, 5}, {4, 4, 4, 4, 7},
  {5, 5, 5, 5, 2}, {3, 4, 5, 5, 3}, {6, 5, 6, 4, 4},
  {0, 2, 7, 2, 0}, {3, 4, 4, 4, 3},
  {6, 5, 5, 5, 6}, {5, 7, 7, 5, 5}
};

namespace Capsulas {
void dibujar(TFT_eSPI &tft, const Capsule &capsule) {
  int x = (int)capsule.x;
  int y = (int)capsule.y;
  bool negative = capsule.power == SHRINK || capsule.power == FAST || capsule.power == BALL_SHRINK;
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

void limpiar(Capsule (&capsules)[MAX_CAPSULES], void (*restaurar)(int, int)) {
  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (capsules[i].active) {
      restaurar((int)capsules[i].x, (int)capsules[i].y);
      capsules[i].active = false;
    }
  }
}

void generar(Capsule (&capsules)[MAX_CAPSULES], int x, int y) {
  for (int i = 0; i < MAX_CAPSULES; i++) {
    if (!capsules[i].active) {
      capsules[i].active = true;
      capsules[i].x = BRICK_OFFSET_X + x * (BRICK_WIDTH + BRICK_GAP) + (BRICK_WIDTH - CAPSULE_WIDTH) / 2;
      capsules[i].y = BRICK_OFFSET_Y + y * (BRICK_HEIGHT + BRICK_GAP);
      const PowerType positive[] = { EXPAND, SLOW, BALL_GROW, EXTRA_LIFE, CATCH, LASER, MULTIBALL };
      const PowerType negative[] = { SHRINK, FAST, BALL_SHRINK };
      if (random(100) < 60) {
        capsules[i].power = positive[random(sizeof(positive) / sizeof(positive[0]))];
      } else {
        capsules[i].power = negative[random(sizeof(negative) / sizeof(negative[0]))];
      }
      return;
    }
  }
}

void actualizar(Capsule (&capsules)[MAX_CAPSULES], const int &paddleX, const int &paddleY, const int &paddleWidth,
                void (*restaurar)(int, int), void (*recoger)(PowerType)) {
  for (int i = 0; i < MAX_CAPSULES; i++) {
    Capsule &capsule = capsules[i];
    if (!capsule.active) continue;
    restaurar((int)capsule.x, (int)capsule.y);
    capsule.y += 1.0f;
    bool caught = capsule.x < paddleX + paddleWidth &&
                  capsule.x + CAPSULE_WIDTH > paddleX &&
                  capsule.y < paddleY + PADDLE_HEIGHT &&
                  capsule.y + CAPSULE_HEIGHT >= paddleY;
    if (caught || capsule.y >= SCREEN_HEIGHT) {
      capsule.active = false;
      if (caught) recoger(capsule.power);
    }
  }
}
}
