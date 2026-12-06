#pragma once

enum LedColor { LED_OFF, LED_WHITE, LED_RED, LED_GREEN, LED_BLUE, LED_PURPLE, LED_YELLOW };

void ledInit();
void showLedEvent(LedColor color);
void clearLedEvent();
void updateLed(bool playing, bool paused);
