// --- main.ino ---
// Sertakan library utama
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <WiFiManager.h>          // Captive portal for WiFi provisioning
#include <UniversalTelegramBot.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <math.h>

// Sertakan file header untuk setiap modul sensor
#include "amoniaSensor.h"
#include "waterSensor.h"
#include "soapSensor.h"
#include "tissueSensor.h"

// === WiFi & Telegram ===
#define BOT_TOKEN "8154762651:AAFNUc_t80yLk9ljtKiOe8lRkPYyzoH967s"

const char* wifiSetupApName = "ToiletMonitor-Setup";
const char* wifiSetupApPassword = "monitor123";  // Optional captive-portal password
unsigned long lastReconnectAttempt = 0;
const unsigned long reconnectInterval = 30000UL;  // 30 detik

// === Server Web Lokal ===
const char* serverURL = "http://172.20.10.4:3000/data";

WiFiClientSecure secured_client;
UniversalTelegramBot bot(BOT_TOKEN, secured_client);

// === PIN & Variabel Global Utama ===
const int ledPin = 2;
String lastChatId = "";
struct Petugas {
  String chat_id;
  int lantai;
  bool sensorAvailable;
};
Petugas petugasLantai[10];
int petugasCount = 0;
unsigned long lastSensedTime = 0;
unsigned long interval = 5UL * 60UL * 1000UL;

unsigned long lastWebUpdateTime = 0;
unsigned long webUpdateInterval = 1000UL; // 1 detik dalam milidetik

// Deklarasi fungsi-fungsi
void registrasiPetugas(String chat_id, int lantai, bool sensorAvailable);
String getChatIdByLantai(int lantai);
String cekLantai();
void kirimStatusKeBot(String chat_id, int lantai);
void handleNewMessages(int numNewMessages);
void kirimDataKeServer();
void ensureWifiConnection();

// Fungsi-fungsi sensor yang akan mengembalikan data JSON
String getAmoniaDataJson();
String getWaterDataJson();
String getSoapDataJson();
String getTissueDataJson();

// === Setup ===
void setup() {
  Serial.begin(115200);
  pinMode(ledPin, OUTPUT);
  digitalWrite(ledPin, LOW);

  setupAmoniaSensor();
  setupWaterSensor();
  setupSoapSensor();
  setupTissueSensor();

  WiFi.mode(WIFI_STA);
  WiFiManager wifiManager;
  wifiManager.setTimeout(180);  // timeout konfigurasi 3 menit sebelum restart

  Serial.println("Menyiapkan koneksi WiFi...");
  if (!wifiManager.autoConnect(wifiSetupApName, wifiSetupApPassword)) {
    Serial.println("❌ Gagal konek WiFi, restart untuk coba lagi");
    delay(3000);
    ESP.restart();
    return;
  }

  secured_client.setCACert(TELEGRAM_CERTIFICATE_ROOT);

  Serial.println("✅ Terhubung ke WiFi");
  Serial.print("SSID: ");
  Serial.println(WiFi.SSID());
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
  digitalWrite(ledPin, HIGH);
  delay(1000);
  digitalWrite(ledPin, LOW);

  int newMsgs = bot.getUpdates(bot.last_message_received + 1);
  if (newMsgs > 0) {
    lastChatId = bot.messages[0].chat_id;
  }

  kalibrasiAmoniaSensor();
}

// === Loop ===
void loop() {
  ensureWifiConnection();

  int newMsgs = bot.getUpdates(bot.last_message_received + 1);
  if (newMsgs) {
    handleNewMessages(newMsgs);
  }

  if (millis() - lastWebUpdateTime >= webUpdateInterval) {
    lastWebUpdateTime = millis();
    kirimDataKeServer();
  }

  if (millis() - lastSensedTime >= interval) {
    lastSensedTime = millis();
    for (int j = 0; j < petugasCount; j++) {
      if (petugasLantai[j].sensorAvailable) {
        kirimStatusKeBot(petugasLantai[j].chat_id, petugasLantai[j].lantai);
      }
    }
  }

  autoKalibrasiAmoniaSensor();
  delay(100);
}

void ensureWifiConnection() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  unsigned long now = millis();
  if (now - lastReconnectAttempt < reconnectInterval) {
    return;
  }

  lastReconnectAttempt = now;
  Serial.println("WiFi terputus, mencoba menyambung ulang...");
  digitalWrite(ledPin, HIGH);
  WiFi.reconnect();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi tersambung kembali");
    digitalWrite(ledPin, LOW);
  }
}

void kirimDataKeServer() {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin(serverURL);
    http.addHeader("Content-Type", "application/json");

    StaticJsonDocument<512> doc;
    doc["amonia"] = getAmoniaDataJson();
    doc["air"] = getWaterDataJson();
    doc["sabun"] = getSoapDataJson();
    doc["tisu"] = getTissueDataJson();
    doc["espStatus"] = "active"; // Tambahkan status ESP

    String jsonString;
    serializeJson(doc, jsonString);

    int httpResponseCode = http.POST(jsonString);

    if (httpResponseCode > 0) {
      Serial.printf("[HTTP] POST... code: %d\n", httpResponseCode);
      String payload = http.getString();
      Serial.println(payload);
    } else {
      Serial.printf("[HTTP] POST... failed, error: %s\n", http.errorToString(httpResponseCode).c_str());
    }
    http.end();
  }
}

String getAmoniaDataJson() {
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

    StaticJsonDocument<200> doc;
    doc["ppm"] = String(ppm_NH3, 2);
    doc["score"] = skor;
    doc["status"] = statusBau;

    String jsonString;
    serializeJson(doc, jsonString);
    return jsonString;
}

String getWaterDataJson() {
    String status;
    if (digitalRead(waterSensorPin) == LOW) {
        status = "Genangan air terdeteksi.";
    } else {
        status = "Lantai kering.";
    }
    StaticJsonDocument<100> doc;
    doc["status"] = status;
    String jsonString;
    serializeJson(doc, jsonString);
    return jsonString;
}

String getSoapDataJson() {
    long distance = getDistance();
    String status;
    if (distance > 10) {
        status = "Sabun Hampir Habis!";
    } else {
        status = "Sabun Aman.";
    }
    StaticJsonDocument<100> doc;
    doc["distance"] = distance;
    doc["status"] = status;
    String jsonString;
    serializeJson(doc, jsonString);
    return jsonString;
}

String getTissueDataJson() {
    String status;
    if (digitalRead(tissueSensorPin) == LOW) {
        status = "Tisu Habis!";
    } else {
        status = "Tisu Tersedia.";
    }
    StaticJsonDocument<100> doc;
    doc["status"] = status;
    String jsonString;
    serializeJson(doc, jsonString);
    return jsonString;
}

void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = bot.messages[i].chat_id;
    String text = bot.messages[i].text;
    Serial.println("Received message from: " + chat_id);
    Serial.println("Message text: " + text);
    if (text == "/start") {
      lastChatId = chat_id;
      bot.sendMessage(chat_id, "👋 Selamat datang! Silakan pilih lantai Anda.\nKetik nomor lantai (misal: 1, 2, 3, dst.)", "");
    } else if (text.toInt() > 0) {
      int lantai = text.toInt();
      bool sensorAvailable = (lantai == 1);
      registrasiPetugas(chat_id, lantai, sensorAvailable);
    } else if (text == "/cek") {
      String daftarLantai = cekLantai();
      bot.sendMessage(chat_id, daftarLantai, "");
    } else if (text == "/data") {
      bool sent = false;
      for (int j = 0; j < petugasCount; j++) {
        if (petugasLantai[j].sensorAvailable) {
          kirimStatusKeBot(petugasLantai[j].chat_id, petugasLantai[j].lantai);
          sent = true;
        } else {
          bot.sendMessage(petugasLantai[j].chat_id, "🚫 Data tidak tersedia untuk Lantai " + String(petugasLantai[j].lantai) + ". Sensor belum dipasang.", "");
        }
      }
      if (!sent && petugasCount == 0) {
        bot.sendMessage(chat_id, "🚫 Belum ada petugas terdaftar. Silakan gunakan /start untuk mendaftar.", "");
      }
    } else {
      bot.sendMessage(chat_id, "Maaf, perintah tidak dikenali. Gunakan /start untuk memulai atau /data untuk mendapatkan laporan.", "");
    }
  }
}

void registrasiPetugas(String chat_id, int lantai, bool sensorAvailable) {
  for (int i = 0; i < petugasCount; i++) {
    if (petugasLantai[i].chat_id == chat_id) {
      for (int j = i; j < petugasCount - 1; j++) {
        petugasLantai[j] = petugasLantai[j + 1];
      }
      petugasCount--;
      break;
    }
  }
  for (int i = 0; i < petugasCount; i++) {
    if (petugasLantai[i].chat_id == chat_id && petugasLantai[i].lantai == lantai) {
      bot.sendMessage(chat_id, "📍 Anda sudah terdaftar di Lantai " + String(lantai), "");
      return;
    }
  }
  if (petugasCount < 10) {
    petugasLantai[petugasCount].chat_id = chat_id;
    petugasLantai[petugasCount].lantai = lantai;
    petugasLantai[petugasCount].sensorAvailable = sensorAvailable;
    petugasCount++;
    if (!sensorAvailable) {
      bot.sendMessage(chat_id, "🚫 Data tidak tersedia untuk Lantai " + String(lantai) + ". Sensor belum dipasang.", "");
    } else {
      bot.sendMessage(chat_id, "📍 Anda terdaftar di Lantai " + String(lantai), "");
    }
  } else {
    bot.sendMessage(chat_id, "Batas pendaftaran petugas sudah penuh.", "");
  }
}

String getChatIdByLantai(int lantai) {
  for (int i = 0; i < petugasCount; i++) {
    if (petugasLantai[i].lantai == lantai) {
      return petugasLantai[i].chat_id;
    }
  }
  return "";
}

String cekLantai() {
  String result = "📋 Daftar Petugas berdasarkan Lantai:\n";
  for (int i = 1; i <= 3; i++) {
    int count = 0;
    for (int j = 0; j < petugasCount; j++) {
      if (petugasLantai[j].lantai == i) {
        count++;
      }
    }
    result += "Lantai " + String(i) + ": " + String(count) + " petugas terdaftar\n";
  }
  return result;
}

void kirimStatusKeBot(String chat_id, int lantai) {
  if (lantai != 1) {
    bot.sendMessage(chat_id, "🚫 Data tidak tersedia untuk Lantai " + String(lantai) + ". Sensor belum dipasang.", "");
    return;
  }
  String message = "📊 Laporan Status Lantai " + String(lantai) + ":\n";

  String amoniaData = getAmoniaData();
  String waterData = getWaterData();
  String soapData = getSoapData();
  String tissueData = getTissueData();

  message += "\n" + amoniaData;
  message += "\n" + waterData;
  message += "\n" + soapData;
  message += "\n" + tissueData;
  Serial.println("\n--- Data yang dikirim ke chat ID: " + chat_id + " ---");
  Serial.println(message);
  bot.sendMessage(chat_id, message, "");
}
