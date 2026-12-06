#pragma once

#include <Arduino.h>

enum BrickType { EMPTY, NORMAL, RESISTANT_2, RESISTANT_3, INDESTRUCTIBLE, EXPLOSIVE, REWARD };
struct Brick {
  BrickType type;
  uint8_t hits;
};
