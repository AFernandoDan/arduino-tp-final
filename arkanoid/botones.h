#pragma once

#include <Arduino.h>

struct DebouncedButton {
  uint8_t pin;
  bool lastRaw;
  bool stable;
  bool pressedEvent;
  unsigned long lastChange;

  void begin(uint8_t p);
  void update();
  bool isPressed();
  bool wasPressed();
};
