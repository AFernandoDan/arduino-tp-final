#pragma once

// Dimensiones y reglas generales.
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define BASE_PADDLE_WIDTH 64
#define PADDLE_HEIGHT 6
#define PADDLE_Y (SCREEN_HEIGHT - 22)
#define CONFIG_BALL_SPEED_BASE 2.0f
#define CONFIG_PADDLE_SPEED 5
#define BALL_SPEED CONFIG_BALL_SPEED_BASE
#define PADDLE_SPEED CONFIG_PADDLE_SPEED

#define BRICK_ROWS 5
#define BRICK_COLUMNS 8
#define BRICK_WIDTH 34
#define BRICK_HEIGHT 14
#define BRICK_GAP 4
#define BRICK_OFFSET_X 12
#define BRICK_OFFSET_Y 34
#define HUD_HEIGHT 30
#define FIELD_EDGE 2
#define INITIAL_LIVES 3
#define MAX_LIVES 5
#define BRICK_POINTS 10
#define LEVEL_TIME_MS 300000UL

// Pines de los controles y dispositivos de salida.
#define BTN_LEFT 32
#define BTN_RIGHT 33
#define BTN_ACTION 26
#define BTN_PAUSE 27
#define POTENTIOMETER_PIN 34
// Extremos de la lectura ADC; ajustar tras probar el potenciometro fisico.
#define VOLANTE_ADC_MIN 0
#define VOLANTE_ADC_MAX 4095
// Compensacion inicial para potenciometro A10K; 1.0 desactiva la curva.
#define VOLANTE_CURVA 2.5f
#define LED_RED_PIN 13
#define LED_GREEN_PIN 16
#define LED_BLUE_PIN 17
#define CONFIG_BUZZER_PIN 25
