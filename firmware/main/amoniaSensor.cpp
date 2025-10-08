// --- amoniaSensor.cpp ---
#include "amoniaSensor.h"

// Definisi variabel
float R0 = 0.0;
bool sedangKalibrasi = true;
unsigned long lastCalibrationTime = 0;

void setupAmoniaSensor() {
  pinMode(gasPinLantai1, INPUT);
}

void kalibrasiAmoniaSensor() {
  const int maxPembacaan = 30;
  float rsLama = 0;
  float totalRs = 0;
  int stabilCount = 0;

  Serial.println("🔥 Memulai Kalibrasi Sensor TGS2602...");
  if (lastChatId != "") {
    bot.sendMessage(lastChatId, "🛠 Memulai kalibrasi sensor TGS2602... Mohon tunggu...", "");
  }

  for (int i = 0; i < maxPembacaan; i++) {
    digitalWrite(ledPin, HIGH);
    delay(300);
    digitalWrite(ledPin, LOW);
    delay(300);

    int adc = analogRead(gasPinLantai1);
    float Vout = (adc / 4095.0) * Vcc;
    float Rs = ((Vcc - Vout) / Vout) * RL;
    
    if (i > 0) {
      float delta = abs(Rs - rsLama) / rsLama;
      if (delta < 0.02) stabilCount++;
      else stabilCount = 0;
    }
    totalRs += Rs;
    rsLama = Rs;
    if (stabilCount >= 5) {
      R0 = totalRs / (i + 1);
      sedangKalibrasi = false;
      if (lastChatId != "") {
        bot.sendMessage(lastChatId, "✅ Kalibrasi selesai! Kirim /data untuk lihat hasil.", "");
      }
      lastCalibrationTime = millis();
      return;
    }
  }
  R0 = totalRs / maxPembacaan;
  sedangKalibrasi = false;
  if (lastChatId != "") {
    bot.sendMessage(lastChatId, "✅ Kalibrasi selesai! Kirim /data untuk lihat hasil.", "");
  }
  lastCalibrationTime = millis();
}

void autoKalibrasiAmoniaSensor() {
  if (!sedangKalibrasi && millis() - lastCalibrationTime >= calibrationInterval) {
    sedangKalibrasi = true;
    Serial.println("Mulai kalibrasi ulang otomatis...");
    kalibrasiAmoniaSensor();
  }
}

float getPPM(float ratio, float a, float b) {
  float log_ppm = a * log10(ratio) + b;
  return pow(10, log_ppm);
}

int konversiKeLikert(float ppm) {
  if (ppm < 0) ppm = 0;
  float score = 1.8045 + 0.5836 * ppm;
  if (score < 1.5) return 1;
  else if (score < 2.5) return 2;
  else if (score < 3.5) return 3;
  else if (score < 4.5) return 4;
  else return 5;
}

String getAmoniaData() {
  int adc = analogRead(gasPinLantai1);
  float Vout = (adc / 4095.0) * Vcc;
  float Rs = ((Vcc - Vout) / Vout) * RL;
  float ratio = Rs / R0;
  float ppm_NH3 = getPPM(ratio, NH3_Curve[0], NH3_Curve[1]);
  int skor = konversiKeLikert(ppm_NH3);

  String statusBau;
  if (skor == 1) statusBau = "Wangi sekali";
  else if (skor == 2) statusBau = "Wangi";
  else if (skor == 3) statusBau = "Biasa";
  else if (skor == 4) statusBau = "Bau";
  else statusBau = "Bau sekali";

  String data = "--- Deteksi Gas (NH₃) ---\n";
  data += "→ NH₃: " + String(ppm_NH3, 2) + " ppm\n";
  data += "→ Skor bau: " + String(skor) + "/5\n";
  data += "→ Interpretasi: " + statusBau;
  return data;
}