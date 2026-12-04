#define BUZZER_PIN 25
#define SWEEP_FROM 1000
#define SWEEP_TO   5000
#define SWEEP_STEP 100
#define TONE_MS    250
#define PAUSE_MS   350

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  delay(500);
  Serial.println();
  Serial.println("== Barrido de frecuencias ==");
  Serial.println("Anota la frecuencia que suene mas fuerte (resonancia).");
}

void loop() {
  for (int f = SWEEP_FROM; f <= SWEEP_TO; f += SWEEP_STEP) {
    Serial.print("Freq: ");
    Serial.print(f);
    Serial.println(" Hz");
    tone(BUZZER_PIN, f, TONE_MS);
    delay(TONE_MS + PAUSE_MS);
  }
  Serial.println("--- repite ---");
  delay(1000);
}
