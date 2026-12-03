#define LED_PIN 2
#define LED_DELAY_MS 500

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  delay(LED_DELAY_MS);
  digitalWrite(LED_PIN, LOW);
  delay(LED_DELAY_MS);
}
