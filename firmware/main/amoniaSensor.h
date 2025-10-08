// --- amoniaSensor.h ---
#ifndef AMONIA_SENSOR_H
#define AMONIA_SENSOR_H

#include <Arduino.h>
#include <UniversalTelegramBot.h>

extern UniversalTelegramBot bot;
extern const int ledPin;
extern String lastChatId;

const int gasPinLantai1 = 35;
const float Vcc = 5.0;
const float RL = 4700.0;
const float NH3_Curve[2] = {-2.3447, 0.0670};
const unsigned long calibrationInterval = 2UL * 60UL * 60UL * 1000UL;

// Deklarasi variabel
extern float R0;
extern bool sedangKalibrasi;
extern unsigned long lastCalibrationTime;

// Deklarasi fungsi-fungsi
void setupAmoniaSensor();
void kalibrasiAmoniaSensor();
void autoKalibrasiAmoniaSensor();
float getPPM(float ratio, float a, float b);
int konversiKeLikert(float ppm);
String getAmoniaData();

#endif