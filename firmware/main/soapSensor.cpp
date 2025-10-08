// --- soapSensor.cpp ---
#include "soapSensor.h"

void setupSoapSensor() {
  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);
}

long getDistance() {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  long duration = pulseIn(echoPin, HIGH);
  long distanceCm = duration * 0.0343 / 2;
  return distanceCm;
}

String getSoapData() {
  long distance = getDistance();
  String data = "--- Ketersediaan Sabun ---\n";
  data += "Jarak: " + String(distance) + " cm\n";
  if (distance > 10) {
    data += "Status: Sabun Hampir Habis!";
  } else {
    data += "Status: Sabun Aman.";
  }
  return data;
}