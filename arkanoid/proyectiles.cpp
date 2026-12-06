#include "proyectiles.h"

namespace Proyectiles {
bool disparar(Projectile (&proyectiles)[MAX_PROJECTILES], int paddleX, int paddleY, int paddleWidth) {
  for (int i = 0; i < MAX_PROJECTILES; i++) {
    if (!proyectiles[i].active) {
      proyectiles[i] = { true, paddleX + paddleWidth / 2 - PROJECTILE_WIDTH / 2,
                         paddleY - PROJECTILE_HEIGHT };
      return true;
    }
  }
  return false;
}

void dibujar(TFT_eSPI &tft, const Projectile (&proyectiles)[MAX_PROJECTILES]) {
  for (int i = 0; i < MAX_PROJECTILES; i++) {
    if (proyectiles[i].active) {
      tft.fillRect(proyectiles[i].x, proyectiles[i].y, PROJECTILE_WIDTH, PROJECTILE_HEIGHT, TFT_CYAN);
    }
  }
}

void limpiar(Projectile (&proyectiles)[MAX_PROJECTILES], void (*restaurar)(int, int)) {
  for (int i = 0; i < MAX_PROJECTILES; i++) {
    if (proyectiles[i].active) {
      restaurar(proyectiles[i].x, proyectiles[i].y);
      proyectiles[i].active = false;
    }
  }
}

void actualizar(Projectile (&proyectiles)[MAX_PROJECTILES],
                const Brick (&ladrillos)[BRICK_COLUMNS][BRICK_ROWS],
                const bool &finPartida, const bool &nivelSuperado,
                void (*restaurar)(int, int), void (*impactar)(int, int)) {
  for (int i = 0; i < MAX_PROJECTILES; i++) {
    Projectile &shot = proyectiles[i];
    if (!shot.active) continue;
    restaurar(shot.x, shot.y);
    int previousY = shot.y;
    shot.y -= PROJECTILE_SPEED;
    if (shot.y < HUD_HEIGHT) {
      shot.active = false;
      continue;
    }
    bool hit = false;
    for (int y = BRICK_ROWS - 1; y >= 0 && !hit; y--) {
      for (int x = 0; x < BRICK_COLUMNS && !hit; x++) {
        if (ladrillos[x][y].type == EMPTY) continue;
        int bx = BRICK_OFFSET_X + x * (BRICK_WIDTH + BRICK_GAP);
        int by = BRICK_OFFSET_Y + y * (BRICK_HEIGHT + BRICK_GAP);
        if (shot.x < bx + BRICK_WIDTH && shot.x + PROJECTILE_WIDTH > bx &&
            shot.y < by + BRICK_HEIGHT && previousY + PROJECTILE_HEIGHT > by) {
          shot.active = false;
          impactar(x, y);
          hit = true;
        }
      }
    }
    if (finPartida || nivelSuperado) return;
  }
}
}
