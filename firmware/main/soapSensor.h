// --- soapSensor.h ---
#ifndef SOAP_SENSOR_H
#define SOAP_SENSOR_H

#include <Arduino.h>

const int trigPin = 12;
const int echoPin = 14;

void setupSoapSensor();
long getDistance();
String getSoapData();

#endif