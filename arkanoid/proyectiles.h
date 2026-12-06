#pragma once

#include <TFT_eSPI.h>
#include "configuracion.h"
#include "tipos_ladrillos.h"

const int MAX_PROJECTILES = 10;
const int PROJECTILE_WIDTH = 3;
const int PROJECTILE_HEIGHT = 8;
const int PROJECTILE_SPEED = 5;

struct Projectile {
  bool active;
  int x, y;
};

namespace Proyectiles {
bool disparar(Projectile (&proyectiles)[MAX_PROJECTILES], int paddleX, int paddleY, int paddleWidth);
void dibujar(TFT_eSPI &tft, const Projectile (&proyectiles)[MAX_PROJECTILES]);
void limpiar(Projectile (&proyectiles)[MAX_PROJECTILES], void (*restaurar)(int, int));
void actualizar(Projectile (&proyectiles)[MAX_PROJECTILES],
                const Brick (&ladrillos)[BRICK_COLUMNS][BRICK_ROWS],
                const bool &finPartida, const bool &nivelSuperado,
                void (*restaurar)(int, int), void (*impactar)(int, int));
}
