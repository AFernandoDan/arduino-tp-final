#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("== Display test ==");

  tft.begin();
  tft.setRotation(1);

  Serial.println("ROJO");
  tft.fillScreen(TFT_RED);
  delay(1200);
  Serial.println("VERDE");
  tft.fillScreen(TFT_GREEN);
  delay(1200);
  Serial.println("AZUL");
  tft.fillScreen(TFT_BLUE);
  delay(1200);

  Serial.println("TEXTO + FIGURAS");
  tft.fillScreen(TFT_BLACK);
  tft.drawRect(8, 8, 304, 224, TFT_CYAN);
  tft.fillCircle(160, 150, 45, TFT_YELLOW);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextFont(4);
  tft.setCursor(30, 30);
  tft.println("TFT OK");
  tft.setTextFont(2);
  tft.setCursor(30, 80);
  tft.print("320x240 ILI9341");
  Serial.println("LISTO: deberias ver 'TFT OK' + circulo amarillo");
}

void loop() {
}
