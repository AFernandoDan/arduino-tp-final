#include <cmath>
#include <iostream>

#include "pelota.h"
#include "configuracion.h"

namespace {
int failures = 0;
int restored = 0;
int restoredX = 0, restoredY = 0;
bool loseBall = false;
bool finishLevel = false;
bool levelCleared = false;
float x = 100, y = 150, vx = 2, vy = -2, offset = 3;
bool caught = false, gameOver = false;
int lastX = 4, lastY = 2;
int paddleX = 50, paddleY = 218, width = 64, radius = 6;
ExtraBall extras[MAX_EXTRA_BALLS] = {};

void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FALLO: " << message << '\n';
    ++failures;
  }
}

bool moveExtra(BallMotion &motion) {
  motion.x += motion.vx;
  motion.y += motion.vy;
  motion.lastX = 7;
  motion.lastY = 3;
  if (finishLevel) levelCleared = true;
  return loseBall;
}

void restore(int previousX, int previousY) {
  ++restored;
  restoredX = previousX;
  restoredY = previousY;
}

ExtraBallContext context = {
  extras, paddleX, paddleY, width, radius, gameOver, levelCleared, moveExtra, restore
};

void checkMainUnchanged() {
  check(x == 100 && y == 150 && vx == 2 && vy == -2, "se conserva movimiento principal");
  check(offset == 3 && !caught && lastX == 4 && lastY == 2, "se conserva estado principal");
}

void testExtraBalls() {
  Pelota::agregarExtra(extras, x, y, vx, vy, false, false, paddleX, lastX, lastY);
  check(extras[0].active && extras[0].vx == -2 && extras[0].vy == -2, "crea pelota extra");
  Pelota::actualizarExtras(context);
  check(extras[0].x == 98 && extras[0].y == 148, "actualiza pelota extra");
  check(extras[0].lastX == 7 && extras[0].lastY == 3, "conserva ultima colision de extra");
  checkMainUnchanged();

  extras[0].caught = true;
  extras[0].offset = width + 10;
  Pelota::actualizarExtras(context);
  check(extras[0].x == paddleX + width && extras[0].y == paddleY - radius - 1,
        "pelota atrapada sigue la paleta y limita el desplazamiento");
  checkMainUnchanged();

  extras[0].caught = false;
  extras[0].previousX = 31;
  extras[0].previousY = 42;
  loseBall = true;
  Pelota::actualizarExtras(context);
  check(!extras[0].active && restored == 1 && restoredX == 31 && restoredY == 42,
        "perder extra restaura el area y la desactiva");
  checkMainUnchanged();

  loseBall = false;
  Pelota::agregarExtra(extras, x, y, vx, vy, false, false, paddleX, lastX, lastY);
  Pelota::agregarExtra(extras, x, y, vx, vy, false, false, paddleX, lastX, lastY);
  finishLevel = true;
  float secondX = extras[1].x;
  Pelota::actualizarExtras(context);
  check(levelCleared && extras[1].x == secondX, "fin de nivel detiene las siguientes pelotas");
  checkMainUnchanged();
}

void testPhysics() {
  float px = FIELD_EDGE + radius, py = HUD_HEIGHT + radius, speedX = -2, speedY = -2;
  Pelota::avanzar(px, py, speedX, speedY, radius);
  check(speedX == 2 && speedY == 2, "rebote en pared y techo");
  px = 82; py = 212; speedX = 0; speedY = 2;
  check(Pelota::rebotarPaleta(px, py, speedX, speedY, radius, paddleX, paddleY, width),
        "detecta rebote en paleta");
  check(std::fabs(speedX) < 0.001f && speedY < 0, "rebote central va hacia arriba");
}
}

int main() {
  testExtraBalls();
  testPhysics();
  if (failures) return 1;
  std::cout << "Pruebas de pelota y multiball: OK\n";
  return 0;
}
