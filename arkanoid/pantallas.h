#pragma once

#include <TFT_eSPI.h>

namespace Pantallas {
void menuPrincipal(TFT_eSPI &tft, int seleccion, int record, const char *dificultad);
void dificultad(TFT_eSPI &tft, int seleccion, const char *const nombres[]);
void controles(TFT_eSPI &tft, int seleccion);
void transicionNivel(TFT_eSPI &tft, int nivel, int bonificacion);
void pausa(TFT_eSPI &tft, int seleccion);
void confirmacion(TFT_eSPI &tft, int seleccionPausa, int seleccion);
void final(TFT_eSPI &tft, bool victoria, int puntos, int record, int seleccion,
           int bonusTiempo, int bonusDificultad, int bonusVolante);
}
