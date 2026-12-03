#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

#define TFT_CS   5
#define TFT_DC   27
#define TFT_RST  4

Adafruit_ILI9341 tft = Adafruit_ILI9341(TFT_CS, TFT_DC, TFT_RST);

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println();
  Serial.println("== Display test ==");
  Serial.printf("CS=%d DC=%d RST=%d SCK=18 MOSI=23 MISO=19\n", TFT_CS, TFT_DC, TFT_RST);

  Serial.println("begin()...");
  tft.begin();
  tft.setRotation(1);

  Serial.println("ROJO");
  tft.fillScreen(ILI9341_RED);
  delay(1200);
  Serial.println("VERDE");
  tft.fillScreen(ILI9341_GREEN);
  delay(1200);
  Serial.println("AZUL");
  tft.fillScreen(ILI9341_BLUE);
  delay(1200);

  Serial.println("TEXTO + FIGURAS");
  tft.fillScreen(ILI9341_BLACK);
  tft.drawRect(8, 8, 304, 224, ILI9341_CYAN);
  tft.fillCircle(160, 150, 45, ILI9341_YELLOW);
  tft.setTextColor(ILI9341_WHITE);
  tft.setTextSize(3);
  tft.setCursor(30, 30);
  tft.println("TFT OK");
  tft.setTextSize(2);
  tft.setCursor(30, 80);
  tft.print("320x240 ILI9341");
  Serial.println("LISTO: deberias ver 'TFT OK' + circulo amarillo");
}

void loop() {
}
