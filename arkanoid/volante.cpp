#include "volante.h"
#include "configuracion.h"
#include <math.h>

namespace {
const unsigned long INTERVALO_LECTURA_MS = 10;
const float FILTRO = 0.25f;
float lecturaFiltrada = 0;
unsigned long ultimaLectura = 0;
}

namespace Volante {
void iniciar() {
  pinMode(POTENTIOMETER_PIN, INPUT);
  lecturaFiltrada = analogRead(POTENTIOMETER_PIN);
  ultimaLectura = millis();
}

int posicion(int minimo, int maximo) {
  unsigned long ahora = millis();
  if (ahora - ultimaLectura >= INTERVALO_LECTURA_MS) {
    ultimaLectura = ahora;
    lecturaFiltrada += FILTRO * (analogRead(POTENTIOMETER_PIN) - lecturaFiltrada);
  }
  if (maximo <= minimo) return minimo;
  float normalizada = (lecturaFiltrada - VOLANTE_ADC_MIN) /
                      (float)(VOLANTE_ADC_MAX - VOLANTE_ADC_MIN);
  normalizada = constrain(normalizada, 0.0f, 1.0f);
  normalizada = powf(normalizada, VOLANTE_CURVA);
  return minimo + (int)(normalizada * (maximo - minimo) + 0.5f);
}
}
