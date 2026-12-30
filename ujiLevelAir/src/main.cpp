#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const int TRIG_PIN = 5;
const int ECHO_PIN = 18;
const int BUZZER_PIN = 27;

const float TINGGI_SENSOR_DARI_DASAR = 100.0;
const float BATAS_WASPADA = 40.0;
const float BATAS_TINGGI = 70.0;

const int JUMLAH_SAMPEL = 5;
float bufferJarak[JUMLAH_SAMPEL];
int indeksSampel = 0;
bool bufferPenuh = false;

unsigned long waktuBacaSebelumnya = 0;
const unsigned long INTERVAL_BACA = 250;

unsigned long waktuBuzzerSebelumnya = 0;
float tinggiAirTerakhir = 0.0;

float bacaJarakMentah() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long durasi = pulseIn(ECHO_PIN, HIGH, 30000);
  if (durasi == 0) {
    return -1.0;
  }
  return (durasi * 0.0343) / 2.0;
}

float hitungRataRataJarak(float jarakBaru) {
  bufferJarak[indeksSampel] = jarakBaru;
  indeksSampel++;

  if (indeksSampel >= JUMLAH_SAMPEL) {
    indeksSampel = 0;
    bufferPenuh = true;
  }

  int jumlahData = bufferPenuh ? JUMLAH_SAMPEL : indeksSampel;
  float total = 0.0;
  for (int i = 0; i < jumlahData; i++) {
    total += bufferJarak[i];
  }
  return total / jumlahData;
}

void prosesBuzzer(float tinggiAir, unsigned long sekarang) {
  if (tinggiAir < BATAS_WASPADA) {
    noTone(BUZZER_PIN);
    return;
  }

  bool modeBahaya = (tinggiAir >= BATAS_TINGGI);
  int frekuensi = modeBahaya ? 2000 : 1000;
  unsigned long durasiBunyi = modeBahaya ? 45 : 100;
  unsigned long jedaSiklus = modeBahaya ? 90 : 350;

  if (sekarang - waktuBuzzerSebelumnya >= jedaSiklus) {
    waktuBuzzerSebelumnya = sekarang;
    tone(BUZZER_PIN, frekuensi, durasiBunyi);
  }
}

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  lcd.init();
  lcd.backlight();

  tone(BUZZER_PIN, 1200, 120);
  delay(150);

  lcd.setCursor(0, 0);
  lcd.print("UJI LEVEL AIR");
  lcd.setCursor(0, 1);
  lcd.print("Buzzer Tone Siap");
  delay(800);
  lcd.clear();
}

void loop() {
  unsigned long waktuSekarang = millis();

  if (waktuSekarang - waktuBacaSebelumnya >= INTERVAL_BACA) {
    waktuBacaSebelumnya = waktuSekarang;

    float jarakMentah = bacaJarakMentah();

    if (jarakMentah < 0) {
      noTone(BUZZER_PIN);
      tinggiAirTerakhir = 0.0;
      lcd.setCursor(0, 0);
      lcd.print("Sensor Error!   ");
      lcd.setCursor(0, 1);
      lcd.print("Cek Jangkauan   ");
    } else {
      float jarakHalus = hitungRataRataJarak(jarakMentah);
      float tinggiAir = TINGGI_SENSOR_DARI_DASAR - jarakHalus;
      tinggiAir = constrain(tinggiAir, 0.0, TINGGI_SENSOR_DARI_DASAR);
      tinggiAirTerakhir = tinggiAir;

      lcd.setCursor(0, 0);
      lcd.print("Air: ");
      lcd.print(tinggiAir, 1);
      lcd.print(" cm     ");

      lcd.setCursor(0, 1);
      lcd.print("Status: ");
      if (tinggiAir >= BATAS_TINGGI) {
        lcd.print("BAHAYA! ");
      } else if (tinggiAir >= BATAS_WASPADA) {
        lcd.print("WASPADA ");
      } else {
        lcd.print("AMAN    ");
      }
    }
  }

  prosesBuzzer(tinggiAirTerakhir, waktuSekarang);
}