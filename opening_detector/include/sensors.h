// sensors.h
#ifndef SENSORS_H
#define SENSORS_H

#include "config.h"
#include <Arduino.h>

struct SensorData {
    bool doorOpen;
    float batteryVoltage;
    int bootCount;
    int rssi;
};

// Declarações de variáveis globais
extern SensorData sensorData;
extern int bootCount;
extern bool lastPublishedDoorState;

// Funções
void initSensors();
void readSensors();
void printSensorStatus();
void enableSleepInterrupt();
bool shouldPublishAndHandleMQTT();

#endif