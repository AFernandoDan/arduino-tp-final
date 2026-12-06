#pragma once

#include <Arduino.h>

struct ExtraBall {
  bool active, caught;
  float x, y, vx, vy, previousX, previousY, offset;
  int lastX, lastY;
};

struct ExtraBallContext {
  ExtraBall (&pelotas)[2];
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
void agregarExtra(ExtraBall (&pelotas)[2], float x, float y, float vx, float vy,
                  bool atrapada, bool esperando, int paletaX, int ultimoX, int ultimoY);
void limpiarExtras(ExtraBall (&pelotas)[2], void (*restaurar)(int, int));
void dibujarExtras(const ExtraBall (&pelotas)[2], void (*dibujar)(float, float));
void actualizarExtras(ExtraBallContext &contexto);
}
