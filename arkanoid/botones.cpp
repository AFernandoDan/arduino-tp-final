#include "botones.h"

static const unsigned long DEBOUNCE_MS = 20;

void DebouncedButton::begin(uint8_t p) {
  pin = p;
  pinMode(pin, INPUT_PULLUP);
  lastRaw = digitalRead(pin);
  stable = lastRaw;
  pressedEvent = false;
  lastChange = millis();
}

void DebouncedButton::update() {
  bool raw = digitalRead(pin);
  unsigned long now = millis();
  if (raw != lastRaw) {
    lastChange = now;
    lastRaw = raw;
  }
  pressedEvent = false;
  if (now - lastChange >= DEBOUNCE_MS) {
    pressedEvent = stable == HIGH && lastRaw == LOW;
    stable = lastRaw;
  }
}

bool DebouncedButton::isPressed() { return stable == LOW; }
bool DebouncedButton::wasPressed() { return pressedEvent; }
