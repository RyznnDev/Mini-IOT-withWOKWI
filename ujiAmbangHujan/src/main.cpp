#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Selaras dengan diagram.json revisi (ADC1: GPIO 32)
constexpr int RAIN_ADC_PIN = 32;
constexpr int PUMP_PIN     = 26;
constexpr int BUZZER_PIN   = 27;

// Ambang curah hujan (%) & histeresis pompa
constexpr float RAIN_WARN_PCT = 40.0f; // Mulai masuk WASPADA
constexpr float RAIN_ON_PCT   = 70.0f; // Pompa ON & masuk BAHAYA
constexpr float RAIN_OFF_PCT  = 55.0f; // Pompa baru OFF jika turun <= 55%

// Interval & filter EMA
constexpr unsigned long INTERVAL_BACA_MS = 200;
constexpr float EMA_ALPHA = 0.5f; // Dipercepat agar respons di simulasi lebih terasa

unsigned long lastRead = 0;
unsigned long lastBeep = 0;

float rainFiltered = 0.0f;
bool pumpState = false;
bool firstSample = true;

void prosesBuzzer(float hujan, unsigned long now) {
  if (hujan < RAIN_WARN_PCT) {
    noTone(BUZZER_PIN);
    return;
  }

  bool modeBahaya = (hujan >= RAIN_ON_PCT);
  int frekuensi = modeBahaya ? 2000 : 1000;
  unsigned long durasiBunyi = modeBahaya ? 45 : 100;
  unsigned long jedaSiklus  = modeBahaya ? 120 : 350;

  if (now - lastBeep >= jedaSiklus) {
    lastBeep = now;
    tone(BUZZER_PIN, frekuensi, durasiBunyi);
  }
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  analogSetPinAttenuation(RAIN_ADC_PIN, ADC_11db);

  pinMode(PUMP_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  lcd.setCursor(0, 0);
  lcd.print("UJI AMBANG HUJAN");
  lcd.setCursor(0, 1);
  lcd.print("ADC1 + Histeresis");
  tone(BUZZER_PIN, 1200, 120);
  delay(600);
  lcd.clear();
}

void loop() {
  unsigned long now = millis();

  if (now - lastRead >= INTERVAL_BACA_MS) {
    lastRead = now;

    // 1. Baca ADC 12-bit (0..4095) -> persentase (0..100%)
    int raw = analogRead(RAIN_ADC_PIN);
    float hujanPct = (raw / 4095.0f) * 100.0f;

    // 2. Filter EMA
    if (firstSample) {
      rainFiltered = hujanPct;
      firstSample = false;
    } else {
      rainFiltered = (1.0f - EMA_ALPHA) * rainFiltered + EMA_ALPHA * hujanPct;
    }

    // 3. Logika histeresis pompa
    if (!pumpState && rainFiltered >= RAIN_ON_PCT) {
      pumpState = true;
    } else if (pumpState && rainFiltered <= RAIN_OFF_PCT) {
      pumpState = false;
    }

    digitalWrite(PUMP_PIN, pumpState ? HIGH : LOW);

    // 4. Label status
    const char* statusStr =
        pumpState ? "BAHAYA " : (rainFiltered >= RAIN_WARN_PCT ? "WASPADA" : "AMAN   ");

    // 5. Baris 1: Persentase + nilai RAW agar mudah dipantau di LCD
    lcd.setCursor(0, 0);
    lcd.print(rainFiltered, 1);
    lcd.print("% R:");
    lcd.print(raw);
    lcd.print("    ");

    // 6. Baris 2: Status & pompa
    lcd.setCursor(0, 1);
    lcd.print(statusStr);
    lcd.print(pumpState ? "  P:ON " : "  P:OFF");

    // 7. Log Serial Monitor
    Serial.printf("RAW=%d | Hujan=%.1f%% | Status=%s | Pompa=%s\n",
                  raw, rainFiltered, statusStr, pumpState ? "ON" : "OFF");
  }

  prosesBuzzer(rainFiltered, now);
}