#include "pantallas.h"
#include "configuracion.h"

namespace {
void drawMenuBorder(TFT_eSPI &tft) {
  tft.drawRect(2, 2, SCREEN_WIDTH - 4, SCREEN_HEIGHT - 4, TFT_WHITE);
}

void prepareMenuScreen(TFT_eSPI &tft) {
  tft.fillScreen(TFT_BLACK);
  drawMenuBorder(tft);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
}

void drawOptionBox(TFT_eSPI &tft, int centerX, int y, int width, bool selected) {
  if (selected) tft.drawRect(centerX - width / 2, y, width, 30, TFT_YELLOW);
}

void drawMenuHelp(TFT_eSPI &tft, const char *first, const char *second) {
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  if (tft.fontsLoaded() & 0x0004) {
    tft.drawCentreString(first, SCREEN_WIDTH / 2, 198, 2);
    tft.drawCentreString(second, SCREEN_WIDTH / 2, 216, 2);
  } else {
    tft.drawCentreString(second, SCREEN_WIDTH / 2, 200, 4);
  }
}
}

namespace Pantallas {
void menuPrincipal(TFT_eSPI &tft, int seleccion, int record, const char *dificultad) {
  tft.fillScreen(TFT_BLACK);
  drawMenuBorder(tft);
  tft.setTextFont(4);
  tft.setTextSize(1);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString("ARKANOID", SCREEN_WIDTH / 2, 8, 4);
  char recordText[32];
  snprintf(recordText, sizeof(recordText), "Record: %d", record);
  tft.drawCentreString(recordText, SCREEN_WIDTH / 2, 45, 4);
  tft.setTextColor(seleccion == 0 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  drawOptionBox(tft, SCREEN_WIDTH / 2, 82, 210, seleccion == 0);
  tft.drawCentreString("Jugar", SCREEN_WIDTH / 2, 85, 4);
  tft.setTextColor(seleccion == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  drawOptionBox(tft, SCREEN_WIDTH / 2, 117, 210, seleccion == 1);
  tft.drawCentreString("Dificultad", SCREEN_WIDTH / 2, 120, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(dificultad, SCREEN_WIDTH / 2, 155, 4);
  drawMenuHelp(tft, "Izq/Der: elegir", "Accion: confirmar");
}

void dificultad(TFT_eSPI &tft, int seleccion, const char *const nombres[]) {
  prepareMenuScreen(tft);
  tft.drawCentreString("Dificultad", SCREEN_WIDTH / 2, 20, 4);
  for (int i = 0; i < 3; i++) {
    tft.setTextColor(i == seleccion ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    drawOptionBox(tft, SCREEN_WIDTH / 2, 62 + i * 32, 210, i == seleccion);
    tft.drawCentreString(nombres[i], SCREEN_WIDTH / 2, 65 + i * 32, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  drawMenuHelp(tft, "Izq/Der: elegir  Accion: confirmar", "Pausa: cancelar");
}

void controles(TFT_eSPI &tft, int seleccion) {
  const char *options[] = { "Botones", "Volante" };
  prepareMenuScreen(tft);
  tft.drawCentreString("Control", SCREEN_WIDTH / 2, 20, 4);
  for (int i = 0; i < 2; i++) {
    tft.setTextColor(i == seleccion ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    drawOptionBox(tft, SCREEN_WIDTH / 2, 62 + i * 32, 210, i == seleccion);
    tft.drawCentreString(options[i], SCREEN_WIDTH / 2, 65 + i * 32, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(seleccion == 0 ? "Mover con botones" : "Girar para mover",
                       SCREEN_WIDTH / 2, 145, 4);
  drawMenuHelp(tft, "Izq/Der: elegir  Accion: confirmar", "Pausa: cancelar");
}

void transicionNivel(TFT_eSPI &tft, int nivel, int bonificacion) {
  prepareMenuScreen(tft);
  char text[32];
  snprintf(text, sizeof(text), "Nivel %d superado!", nivel + 1);
  tft.drawCentreString(text, SCREEN_WIDTH / 2, 30, 4);
  snprintf(text, sizeof(text), "Tiempo: +%d", bonificacion);
  tft.drawCentreString(text, SCREEN_WIDTH / 2, 70, 4);
  snprintf(text, sizeof(text), "Siguiente: nivel %d", nivel + 2);
  tft.drawCentreString(text, SCREEN_WIDTH / 2, 110, 4);
  tft.drawCentreString("Accion: continuar", SCREEN_WIDTH / 2, 175, 4);
}

void pausa(TFT_eSPI &tft, int seleccion) {
  const char *options[] = { "Continuar", "Reiniciar", "Menu principal" };
  prepareMenuScreen(tft);
  tft.drawCentreString("PAUSA", SCREEN_WIDTH / 2, 30, 4);
  for (int i = 0; i < 3; i++) {
    tft.setTextColor(i == seleccion ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    drawOptionBox(tft, SCREEN_WIDTH / 2, 77 + i * 32, 230, i == seleccion);
    tft.drawCentreString(options[i], SCREEN_WIDTH / 2, 80 + i * 32, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  drawMenuHelp(tft, "Izq/Der: elegir", "Accion: confirmar");
}

void confirmacion(TFT_eSPI &tft, int seleccionPausa, int seleccion) {
  prepareMenuScreen(tft);
  tft.drawCentreString(seleccionPausa == 1 ? "Reiniciar?" : "Volver al menu?", SCREEN_WIDTH / 2, 40, 4);
  tft.drawCentreString("Perderas la partida", SCREEN_WIDTH / 2, 80, 4);
  tft.setTextColor(seleccion == 0 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  drawOptionBox(tft, 110, 127, 75, seleccion == 0);
  tft.drawCentreString("Si", 110, 130, 4);
  tft.setTextColor(seleccion == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
  drawOptionBox(tft, 210, 127, 75, seleccion == 1);
  tft.drawCentreString("No", 210, 130, 4);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  drawMenuHelp(tft, "Izq/Der: elegir  Accion: confirmar", "Pausa: cancelar");
}

void final(TFT_eSPI &tft, bool victoria, int puntos, int record, int seleccion,
           int bonusTiempo, int bonusDificultad, int bonusVolante) {
  tft.fillScreen(TFT_BLACK);
  drawMenuBorder(tft);
  tft.setTextFont(4);
  tft.setTextSize(1);
  tft.setTextColor(victoria ? TFT_GREEN : TFT_RED, TFT_BLACK);
  tft.drawCentreString(victoria ? "Ganaste!" : "Perdiste!", SCREEN_WIDTH / 2, 5, 4);
  char resultText[40];
  snprintf(resultText, sizeof(resultText), "Puntos: %d", puntos);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawCentreString(resultText, SCREEN_WIDTH / 2, 38, 4);
  snprintf(resultText, sizeof(resultText), "Record: %d", record);
  tft.drawCentreString(resultText, SCREEN_WIDTH / 2, 68, 4);
  if (!victoria) {
    tft.setTextColor(seleccion == 0 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    drawOptionBox(tft, SCREEN_WIDTH / 2, 107, 240, seleccion == 0);
    tft.drawCentreString("Jugar de nuevo", SCREEN_WIDTH / 2, 110, 4);
    tft.setTextColor(seleccion == 1 ? TFT_YELLOW : TFT_WHITE, TFT_BLACK);
    drawOptionBox(tft, SCREEN_WIDTH / 2, 142, 240, seleccion == 1);
    tft.drawCentreString("Menu principal", SCREEN_WIDTH / 2, 145, 4);
  } else {
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    char bonusText[48];
    snprintf(bonusText, sizeof(bonusText), "Tiempo +%d  Dificultad +%d", bonusTiempo, bonusDificultad);
    if (tft.fontsLoaded() & 0x0004) {
      tft.drawCentreString(bonusText, SCREEN_WIDTH / 2, bonusVolante ? 100 : 110, 2);
    } else {
      snprintf(bonusText, sizeof(bonusText), "Bonus: +%d", bonusTiempo + bonusDificultad);
      tft.drawCentreString(bonusText, SCREEN_WIDTH / 2, bonusVolante ? 98 : 110, 4);
    }
    if (bonusVolante) {
      snprintf(bonusText, sizeof(bonusText), "Volante: +%d", bonusVolante);
      tft.drawCentreString(bonusText, SCREEN_WIDTH / 2, 120,
                           (tft.fontsLoaded() & 0x0004) ? 2 : 4);
    }
    tft.drawCentreString("Volver al menu", SCREEN_WIDTH / 2, 145, 4);
  }
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  drawMenuHelp(tft, victoria ? "" : "Izq/Der: elegir", "Accion: confirmar");
}
}
