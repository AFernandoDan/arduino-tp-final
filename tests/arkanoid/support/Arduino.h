#pragma once

// Solo los tipos que necesitan los modulos probados en la computadora.
#include <stdint.h>
#include <cmath>

#ifndef PI
#define PI 3.14159265358979323846
#endif

template <typename T>
T constrain(T value, T minimum, T maximum) {
  return value < minimum ? minimum : value > maximum ? maximum : value;
}

template <typename T>
T max(T a, T b) { return a > b ? a : b; }

unsigned long millis();
