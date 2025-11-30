#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include "config.h"

// Variável global do Device ID
extern String deviceId;

// Função para gerar Device ID
void generateDeviceId();