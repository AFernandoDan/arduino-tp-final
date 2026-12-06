#include <Arduino.h>
#include "led.h"

static const int LED_RED_PIN = 13;
static const int LED_GREEN_PIN = 16;
static const int LED_BLUE_PIN = 17;
static LedColor ledEventColor = LED_OFF;
static unsigned long ledEventStarted = 0;
static bool ledEventActive = false;

static void setLedColor(LedColor color) {
  bool red = color == LED_RED || color == LED_PURPLE || color == LED_YELLOW || color == LED_WHITE;
  bool green = color == LED_GREEN || color == LED_YELLOW || color == LED_WHITE;
  bool blue = color == LED_BLUE || color == LED_PURPLE || color == LED_WHITE;
  // Anodo comun: LOW enciende el canal.
  digitalWrite(LED_RED_PIN, red ? LOW : HIGH);
  digitalWrite(LED_GREEN_PIN, green ? LOW : HIGH);
  digitalWrite(LED_BLUE_PIN, blue ? LOW : HIGH);
}

void ledInit() {
  digitalWrite(LED_RED_PIN, HIGH);
  digitalWrite(LED_GREEN_PIN, HIGH);
  digitalWrite(LED_BLUE_PIN, HIGH);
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
