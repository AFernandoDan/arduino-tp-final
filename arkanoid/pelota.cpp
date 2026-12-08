#include "pelota.h"
#include "configuracion.h"

namespace Pelota {
void avanzar(float &x, float &y, float &vx, float &vy, int radio) {
  x += vx;
  y += vy;
  if (x - radio < FIELD_EDGE || x + radio >= SCREEN_WIDTH - FIELD_EDGE) {
    x = constrain(x, (float)(FIELD_EDGE + radio),
                  (float)(SCREEN_WIDTH - FIELD_EDGE - radio - 1));
    vx = -vx;
  }
  if (y - radio < HUD_HEIGHT) {
    y = HUD_HEIGHT + radio;
    vy = -vy;
  }
}

bool rebotarPaleta(float &x, float &y, float &vx, float &vy, int radio,
                   int paletaX, int paletaY, int ancho) {
  if (vy > 0 && x + radio >= paletaX && x - radio <= paletaX + ancho &&
      y + radio >= paletaY && y - radio <= paletaY + PADDLE_HEIGHT) {
    float relativeIntersectX = x - (paletaX + ancho / 2.0);
    relativeIntersectX = constrain(relativeIntersectX, -ancho / 2.0f, ancho / 2.0f);
    float angle = (PI / 4.0) * (relativeIntersectX / (ancho / 2.0));
    y = paletaY - radio;
    float magnitude = sqrt(vx * vx + vy * vy);
    vx = sin(angle) * magnitude;
    vy = -cos(angle) * magnitude;
    return true;
  }
  return false;
}

void agregarExtra(ExtraBall (&pelotas)[MAX_EXTRA_BALLS], float x, float y, float vx, float vy,
                  bool atrapada, bool esperando, int paletaX, int ultimoX, int ultimoY) {
  for (int i = 0; i < MAX_EXTRA_BALLS; i++) {
    if (!pelotas[i].active) {
      ExtraBall &ball = pelotas[i];
      ball.active = true;
      ball.caught = atrapada || esperando;
      ball.offset = x - paletaX;
      ball.x = ball.previousX = x;
      ball.y = ball.previousY = y;
      ball.vx = -vx;
      ball.vy = vy;
      if (fabsf(ball.vx) < 0.1f) {
        ball.vx = (i == 0 ? 1.0f : -1.0f) * fabsf(ball.vy) * 0.5f;
      }
      ball.lastX = ultimoX;
      ball.lastY = ultimoY;
      return;
    }
  }
}

void limpiarExtras(ExtraBall (&pelotas)[MAX_EXTRA_BALLS], void (*restaurar)(int, int)) {
  for (int i = 0; i < MAX_EXTRA_BALLS; i++) {
    if (pelotas[i].active) {
      restaurar((int)pelotas[i].previousX, (int)pelotas[i].previousY);
      pelotas[i].active = false;
    }
  }
}

void dibujarExtras(const ExtraBall (&pelotas)[MAX_EXTRA_BALLS], void (*dibujar)(float, float)) {
  for (int i = 0; i < MAX_EXTRA_BALLS; i++) {
    if (pelotas[i].active) dibujar(pelotas[i].x, pelotas[i].y);
  }
}

void actualizarExtras(ExtraBallContext &c) {
  float mainX = c.x, mainY = c.y, mainVx = c.vx, mainVy = c.vy;
  float mainOffset = c.offset;
  bool mainCaught = c.atrapada;
  int mainLastX = c.ultimoX, mainLastY = c.ultimoY;
  c.procesando = true;
  for (int i = 0; i < MAX_EXTRA_BALLS; i++) {
    ExtraBall &ball = c.pelotas[i];
    if (!ball.active) continue;
    c.x = ball.x; c.y = ball.y;
    c.vx = ball.vx; c.vy = ball.vy;
    c.atrapada = ball.caught; c.offset = ball.offset;
    c.ultimoX = ball.lastX; c.ultimoY = ball.lastY;
    c.perdida = false;
    if (c.atrapada) {
      c.offset = constrain(c.offset, 0.0f, (float)c.ancho);
      c.x = c.paletaX + c.offset;
      c.y = c.paletaY - c.radio - 1;
    } else {
      c.mover();
    }
    if (c.perdida) {
      c.restaurar((int)ball.previousX, (int)ball.previousY);
      ball.active = false;
    } else {
      ball.x = c.x; ball.y = c.y;
      ball.vx = c.vx; ball.vy = c.vy;
      ball.caught = c.atrapada; ball.offset = c.offset;
      ball.lastX = c.ultimoX; ball.lastY = c.ultimoY;
    }
    if (c.finPartida || c.nivelSuperado) break;
  }
  c.procesando = false;
  c.x = mainX; c.y = mainY;
  c.vx = mainVx; c.vy = mainVy;
  c.atrapada = mainCaught; c.offset = mainOffset;
  c.ultimoX = mainLastX; c.ultimoY = mainLastY;
}
}
