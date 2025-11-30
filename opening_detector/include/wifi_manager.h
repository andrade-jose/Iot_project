#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include "config.h"

// Funções WiFi
bool connectWiFi();
void disconnectWiFi();
bool isWiFiConnected();
String getIP();
int getRSSI();