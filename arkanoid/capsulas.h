#pragma once

#include <TFT_eSPI.h>
#include "configuracion.h"

enum PowerType { EXPAND, SHRINK, SLOW, FAST, BALL_GROW, BALL_SHRINK,
                 EXTRA_LIFE, CATCH, LASER, MULTIBALL, POWER_COUNT };
const int MAX_CAPSULES = BRICK_COLUMNS * BRICK_ROWS;
const int CAPSULE_WIDTH = 18;
const int CAPSULE_HEIGHT = 14;
struct Capsule {
  bool active;
  float x, y;
  PowerType power;
};
extern const uint8_t POWER_GLYPHS[POWER_COUNT][5];

namespace Capsulas {
void dibujar(TFT_eSPI &tft, const Capsule &capsule);
void limpiar(Capsule (&capsules)[MAX_CAPSULES], void (*restaurar)(int, int));
void generar(Capsule (&capsules)[MAX_CAPSULES], int x, int y);
void actualizar(Capsule (&capsules)[MAX_CAPSULES], const int &paddleX, const int &paddleY, const int &paddleWidth,
                void (*restaurar)(int, int), void (*recoger)(PowerType));
}
