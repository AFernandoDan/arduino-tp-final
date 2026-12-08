#include <climits>
#include <iostream>

#include "niveles.h"

namespace {
int failures = 0;

void check(bool condition, const char *message) {
  if (!condition) {
    std::cerr << "FALLO: " << message << '\n';
    ++failures;
  }
}

void testLevelLayouts() {
  const uint8_t layouts[5][BRICK_ROWS] = {
    { 0xff, 0xff, 0xff, 0xff, 0x00 },
    { 0x81, 0xc3, 0xe7, 0xff, 0x00 },
    { 0xff, 0x5a, 0xa5, 0x7e, 0x00 },
    { 0x18, 0x3c, 0x7e, 0x3c, 0x18 },
    { 0x18, 0x3c, 0x7e, 0xff, 0xff }
  };
  check(Niveles::cantidad() == 5, "hay cinco niveles");
  for (int level = 0; level < 5; ++level) {
    for (int difficulty = 0; difficulty < 3; ++difficulty) {
      Brick bricks[BRICK_COLUMNS][BRICK_ROWS];
      Niveles::cargarLadrillos(bricks, level, difficulty);
      int rewards = 0;
      for (int x = 0; x < BRICK_COLUMNS; ++x) {
        for (int y = 0; y < BRICK_ROWS; ++y) {
          const Brick &brick = bricks[x][y];
          bool occupied = (layouts[level][y] & (1u << x)) != 0;
          check((brick.type != EMPTY) == occupied, "ocupacion coincide con el diseno");
          switch (brick.type) {
            case EMPTY:
            case INDESTRUCTIBLE: check(brick.hits == 0, "vacio o indestructible sin golpes"); break;
            case NORMAL:
            case EXPLOSIVE:
            case REWARD: check(brick.hits == 1, "ladrillo de un golpe"); break;
            case RESISTANT_2: check(brick.hits == 2, "ladrillo de dos golpes"); break;
            case RESISTANT_3: check(brick.hits == 3, "ladrillo de tres golpes"); break;
            default: check(false, "tipo de ladrillo valido");
          }
          if (brick.type == REWARD) ++rewards;
        }
      }
      check(rewards == level + 4, "cantidad de recompensas por nivel");
      if (level == 2) {
        check(bricks[3][0].type == EXPLOSIVE && bricks[4][0].type == EXPLOSIVE,
              "explosivos del tercer nivel");
        check(bricks[3][1].type == REWARD && bricks[4][1].type == REWARD,
              "recompensas junto a los explosivos");
      }
      if (level == 4) {
        check(bricks[3][4].type == EXPLOSIVE && bricks[4][4].type == EXPLOSIVE,
              "explosivos del ultimo nivel");
      }
    }
  }
}

void testTimer() {
  unsigned long clock = 1000;
  unsigned long remaining = 5000;
  check(Niveles::actualizarTiempo(1001, clock, remaining), "cambio de segundo");
  check(clock == 1001 && remaining == 4999, "descuenta tiempo transcurrido");
  check(!Niveles::actualizarTiempo(1500, clock, remaining), "sin cambio de segundo");
  check(clock == 1500 && remaining == 4500, "acumula tiempo transcurrido");
  check(Niveles::actualizarTiempo(6000, clock, remaining), "llegar a cero cambia el segundo");
  check(remaining == 0 && clock == 6000, "tiempo no baja de cero");
  check(!Niveles::actualizarTiempo(7000, clock, remaining), "cero permanece en cero");
  clock = ULONG_MAX - 4;
  remaining = 3000;
  check(Niveles::actualizarTiempo(5, clock, remaining), "desborde del reloj cambia segundo");
  check(remaining == 2990 && clock == 5, "desborde del reloj conserva el tiempo transcurrido");
}

void testBonuses() {
  check(Niveles::bonusTiempo(0) == 0, "bonus de tiempo en cero");
  check(Niveles::bonusTiempo(1999) == 1, "bonus de tiempo trunca milisegundos");
  check(Niveles::bonusTiempo(300000) == 300, "bonus de tiempo inicial");
  check(Niveles::bonusDificultad(0) == 500, "bonus dificultad facil");
  check(Niveles::bonusDificultad(1) == 1000, "bonus dificultad normal");
  check(Niveles::bonusDificultad(2) == 1500, "bonus dificultad dificil");
}
}

int main() {
  testLevelLayouts();
  testTimer();
  testBonuses();
  if (failures) {
    std::cerr << failures << " comprobaciones fallaron\n";
    return 1;
  }
  std::cout << "Pruebas de niveles, tiempo y bonificaciones: OK\n";
  return 0;
}
