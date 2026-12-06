#include "niveles.h"

namespace {
// Cada byte representa una fila de ocho ladrillos.
const uint8_t LEVELS[][BRICK_ROWS] = {
  { 0xff, 0xff, 0xff, 0xff, 0x00 },
  { 0x81, 0xc3, 0xe7, 0xff, 0x00 },
  { 0xff, 0x5a, 0xa5, 0x7e, 0x00 },
  { 0x18, 0x3c, 0x7e, 0x3c, 0x18 },
  { 0x18, 0x3c, 0x7e, 0xff, 0xff }
};
}

namespace Niveles {
int cantidad() { return sizeof(LEVELS) / sizeof(LEVELS[0]); }

void cargarLadrillos(Brick (&bricks)[BRICK_COLUMNS][BRICK_ROWS], int currentLevel, int difficulty) {
  for (int i = 0; i < BRICK_COLUMNS; i++) {
    for (int j = 0; j < BRICK_ROWS; j++) {
      Brick &brick = bricks[i][j];
      brick.type = (LEVELS[currentLevel][j] & (1u << i)) ? NORMAL : EMPTY;
      brick.hits = brick.type == EMPTY ? 0 : 1;
      if (brick.type == EMPTY) continue;

      // Las posiciones base resistentes se reducen en Facil y aumentan en Dificil.
      bool baseResistant = (i + j * 2) % 5 == 1 ||
                           (currentLevel >= 3 && (i + j * 3) % 6 == 0);
      bool extraResistant = (i + j * 3) % 5 == 2;
      if ((baseResistant && (difficulty != 0 || (i + j) % 2 == 0)) ||
          (difficulty == 2 && extraResistant)) {
        brick.type = RESISTANT_2;
        brick.hits = 2;
      }
      // Especiales fijos: los indestructibles quedan en los extremos superiores.
      if (currentLevel >= 1 && j == 0 && (i == 0 || i == 7)) {
        brick.type = INDESTRUCTIBLE;
        brick.hits = 0;
      } else if (currentLevel >= 1 && j == 2 && (i == 0 || i == 7)) {
        brick.type = RESISTANT_3;
        brick.hits = 3;
      } else if (currentLevel == 2 && j == 0 && (i == 3 || i == 4)) {
        brick.type = EXPLOSIVE;
        brick.hits = 1;
      }
      if (currentLevel == 3) {
        if (j == 2 && (i == 1 || i == 6)) {
          brick.type = INDESTRUCTIBLE;
          brick.hits = 0;
        } else if (j == 1 && (i == 2 || i == 5)) {
          brick.type = RESISTANT_3;
          brick.hits = 3;
        }
      } else if (currentLevel == 4) {
        if ((j == 2 && (i == 1 || i == 6)) ||
            (j == 3 && (i == 0 || i == 7))) {
          brick.type = INDESTRUCTIBLE;
          brick.hits = 0;
        } else if (j == 3 && (i == 2 || i == 5)) {
          brick.type = RESISTANT_3;
          brick.hits = 3;
        } else if (j == 4 && (i == 3 || i == 4)) {
          brick.type = EXPLOSIVE;
          brick.hits = 1;
        }
      }
    }
  }

  // Reemplazar solo ladrillos normales, sin tocar especiales fijos.
  int rewardsRemaining = currentLevel + 4;
  if (currentLevel == 2) {
    // Adyacentes a los dos explosivos para poder probar su interaccion.
    for (int i = 3; i <= 4; i++) {
      bricks[i][1].type = REWARD;
      bricks[i][1].hits = 1;
      rewardsRemaining--;
    }
  }
  for (int j = BRICK_ROWS - 1; j >= 0 && rewardsRemaining > 0; j--) {
    for (int i = 0; i < BRICK_COLUMNS && rewardsRemaining > 0; i++) {
      if (bricks[i][j].type == NORMAL && (i + j) % 2 == 0) {
        bricks[i][j].type = REWARD;
        bricks[i][j].hits = 1;
        rewardsRemaining--;
      }
    }
  }
  for (int j = BRICK_ROWS - 1; j >= 0 && rewardsRemaining > 0; j--) {
    for (int i = 0; i < BRICK_COLUMNS && rewardsRemaining > 0; i++) {
      if (bricks[i][j].type == NORMAL) {
        bricks[i][j].type = REWARD;
        bricks[i][j].hits = 1;
        rewardsRemaining--;
      }
    }
  }
  // Garantizar las recompensas de los niveles nuevos incluso en dificultad alta.
  for (int j = BRICK_ROWS - 1; currentLevel >= 3 && j >= 0 && rewardsRemaining > 0; j--) {
    for (int i = 0; i < BRICK_COLUMNS && rewardsRemaining > 0; i++) {
      if (bricks[i][j].type == RESISTANT_2) {
        bricks[i][j].type = REWARD;
        bricks[i][j].hits = 1;
        rewardsRemaining--;
      }
    }
  }
}

bool actualizarTiempo(unsigned long ahora, unsigned long &reloj, unsigned long &restante) {
  unsigned long elapsed = ahora - reloj;
  reloj = ahora;
  unsigned long previousSeconds = restante / 1000;
  restante = elapsed >= restante ? 0 : restante - elapsed;
  return previousSeconds != restante / 1000;
}

int bonusTiempo(unsigned long restante) { return restante / 1000; }

int bonusDificultad(int dificultad) {
  const int bonuses[] = { 500, 1000, 1500 };
  return bonuses[dificultad];
}
}
