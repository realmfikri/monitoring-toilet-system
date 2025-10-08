// --- tissuesensor.h ---
#ifndef TISSUE_SENSOR_H
#define TISSUE_SENSOR_H

#include <Arduino.h>

const int tissueSensorPin = 26;

void setupTissueSensor();
String getTissueData();

#endif