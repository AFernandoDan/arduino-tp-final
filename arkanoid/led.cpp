#include <Arduino.h>
#include "configuracion.h"
#include "led.h"

static LedColor ledEventColor = LED_OFF;
static unsigned long ledEventStarted = 0;
static bool ledEventActive = false;

static void setLedColor(LedColor color) {
  bool red = color == LED_RED || color == LED_PURPLE || color == LED_YELLOW || color == LED_WHITE;
  bool green = color == LED_GREEN || color == LED_YELLOW || color == LED_WHITE;
  bool blue = color == LED_BLUE || color == LED_PURPLE || color == LED_WHITE;
  // Catodo comun: HIGH enciende el canal.
  digitalWrite(LED_RED_PIN, red ? HIGH : LOW);
  digitalWrite(LED_GREEN_PIN, green ? HIGH : LOW);
  digitalWrite(LED_BLUE_PIN, blue ? HIGH : LOW);
}

void ledInit() {
  digitalWrite(LED_RED_PIN, LOW);
  digitalWrite(LED_GREEN_PIN, LOW);
  digitalWrite(LED_BLUE_PIN, LOW);
  pinMode(LED_RED_PIN, OUTPUT);
  pinMode(LED_GREEN_PIN, OUTPUT);
  pinMode(LED_BLUE_PIN, OUTPUT);
}

void showLedEvent(LedColor color) {
  ledEventColor = color;
  ledEventStarted = millis();
  ledEventActive = true;
  setLedColor(color);
}

void clearLedEvent() { ledEventActive = false; }

void updateLed(bool playing, bool paused) {
  if (paused) {
    setLedColor(LED_YELLOW);
  } else if (!playing) {
    ledEventActive = false;
    setLedColor(LED_OFF);
  } else {
    if (ledEventActive && millis() - ledEventStarted >= 2000) ledEventActive = false;
    setLedColor(ledEventActive ? ledEventColor : LED_WHITE);
  }
}
