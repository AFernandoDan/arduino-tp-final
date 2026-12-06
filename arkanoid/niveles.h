#pragma once

#include "configuracion.h"
#include "tipos_ladrillos.h"

namespace Niveles {
int cantidad();
void cargarLadrillos(Brick (&bricks)[BRICK_COLUMNS][BRICK_ROWS], int nivel, int dificultad);
bool actualizarTiempo(unsigned long ahora, unsigned long &reloj, unsigned long &restante);
int bonusTiempo(unsigned long restante);
int bonusDificultad(int dificultad);
}
