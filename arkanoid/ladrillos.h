#pragma once

#include <TFT_eSPI.h>
#include "configuracion.h"
#include "tipos_ladrillos.h"

namespace Ladrillos {
void dibujar(TFT_eSPI &tft, const Brick &brick, int x, int y);
void golpear(Brick (&bricks)[BRICK_COLUMNS][BRICK_ROWS], int x, int y, int &score,
             void (*dibujar)(int, int), void (*generarCapsula)(int, int));
bool quedanDestructibles(const Brick (&bricks)[BRICK_COLUMNS][BRICK_ROWS]);
}
