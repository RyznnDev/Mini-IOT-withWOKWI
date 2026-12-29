#include <Arduino.h>

const int TRIG_PIN = 5;
const int ECHO_PIN = 18;
const int LED_GREEN = 25;
const int LED_YELLOW = 26;
const int LED_RED = 27;
const int BUZZER_PIN = 14;

float bacaJarakCm (){
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);
    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);

    long durasi = pulseIn(ECHO_PIN, HIGH, 30000);
    if(durasi == 0) return -1;
    return( durasi * 0.0343f) / 2.0f;
}

void setIndikator(bool hijau, bool kuning, bool merah) {
    digitalWrite(LED_GREEN, hijau);
    digitalWrite(LED_YELLOW, kuning);
    digitalWrite(LED_RED, merah);
}

void setup() {
    Serial.begin(115200);
    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);
    pinMode(LED_GREEN, OUTPUT);
    pinMode(LED_YELLOW, OUTPUT);
    pinMode(LED_RED, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);
    Serial.println("sistem peringatan jarak sudah siap");
}

void loop() {
    float jarak = bacaJarakCm();

    if (jarak < 0) {
        Serial.println("jarak diluar jangkauan sistem");
        setIndikator(false, false, false);
        noTone(BUZZER_PIN);
        delay(200);
        return;
    }

    Serial.print("jarak : ");
    Serial.print(jarak, 1);
    Serial.print(" cm");

    if (jarak > 100){
        setIndikator(true, false, false);
        noTone(BUZZER_PIN);
        delay(200);
    } else if (jarak > 40) {
        setIndikator(false, true, false);
        tone(BUZZER_PIN, 1000, 100);
        delay(350);
    } else {
        setIndikator(false, false, true);
        tone(BUZZER_PIN, 2000, 100);
        delay(150);
    }
}

