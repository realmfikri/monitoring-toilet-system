// --- tissuesensor.cpp ---
#include "tissueSensor.h"

void setupTissueSensor() {
  pinMode(tissueSensorPin, INPUT_PULLUP);
}

String getTissueData() {
  String data = "--- Ketersediaan Tisu ---\n";
  if (digitalRead(tissueSensorPin) == LOW) {
    data += "Status: Tisu Habis!";
  } else {
    data += "Status: Tisu Tersedia.";
  }
  return data;
}