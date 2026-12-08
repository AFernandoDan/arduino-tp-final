#pragma once

#include <Arduino.h>

const int MAX_EXTRA_BALLS = 2;

struct BallState {
  float x, y;
  float previousX, previousY;
  float vx, vy;
  int radius;
};

struct PaddleState {
  int x, y;
  int previousX;
  int width, previousWidth;
};

struct ExtraBall {
  bool active, caught;
  float x, y, vx, vy, previousX, previousY, offset;
  int lastX, lastY;
};

struct ExtraBallContext {
  ExtraBall (&pelotas)[MAX_EXTRA_BALLS];
  float &x, &y, &vx, &vy, &offset;
  bool &atrapada, &procesando, &perdida;
  int &ultimoX, &ultimoY;
  const int &paletaX, &paletaY, &ancho, &radio;
  const bool &finPartida, &nivelSuperado;
  void (*mover)();
  void (*restaurar)(int, int);
};

namespace Pelota {
void avanzar(float &x, float &y, float &vx, float &vy, int radio);
bool rebotarPaleta(float &x, float &y, float &vx, float &vy, int radio,
                   int paletaX, int paletaY, int ancho);
void agregarExtra(ExtraBall (&pelotas)[MAX_EXTRA_BALLS], float x, float y, float vx, float vy,
                  bool atrapada, bool esperando, int paletaX, int ultimoX, int ultimoY);
void limpiarExtras(ExtraBall (&pelotas)[MAX_EXTRA_BALLS], void (*restaurar)(int, int));
void dibujarExtras(const ExtraBall (&pelotas)[MAX_EXTRA_BALLS], void (*dibujar)(float, float));
void actualizarExtras(ExtraBallContext &contexto);
}
