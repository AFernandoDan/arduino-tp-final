#include "ladrillos.h"

namespace {
const uint16_t BRICK_COLORS[BRICK_ROWS] = {
  TFT_RED, TFT_GREEN, TFT_BLUE, TFT_PURPLE, TFT_MAGENTA
};
}

namespace Ladrillos {
void dibujar(TFT_eSPI &tft, const Brick &brick, int x, int y) {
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

void golpear(Brick (&bricks)[BRICK_COLUMNS][BRICK_ROWS], int x, int y, int &score,
             void (*dibujar)(int, int), void (*generarCapsula)(int, int)) {
  if (x < 0 || x >= BRICK_COLUMNS || y < 0 || y >= BRICK_ROWS) return;
  Brick &brick = bricks[x][y];
  BrickType type = brick.type;
  if (type == EMPTY || type == INDESTRUCTIBLE) return;
  if (--brick.hits > 0) {
    dibujar(x, y);
    return;
  }
  brick.type = EMPTY;
  score += (type == NORMAL || type == REWARD) ? 10 : type == RESISTANT_3 ? 30 : 20;
  dibujar(x, y);
  if (type == REWARD || (type == NORMAL && random(100) < 35)) generarCapsula(x, y);
  if (type == EXPLOSIVE) {
    for (int dx = -1; dx <= 1; dx++) {
      for (int dy = -1; dy <= 1; dy++) {
        if (dx != 0 || dy != 0) golpear(bricks, x + dx, y + dy, score, dibujar, generarCapsula);
      }
    }
  }
}

bool quedanDestructibles(const Brick (&bricks)[BRICK_COLUMNS][BRICK_ROWS]) {
  for (int x = 0; x < BRICK_COLUMNS; x++) {
    for (int y = 0; y < BRICK_ROWS; y++) {
      BrickType type = bricks[x][y].type;
      if (type != EMPTY && type != INDESTRUCTIBLE) return true;
    }
  }
  return false;
}
}
