#pragma once

// ========== IDENTIFICAÇÃO ==========
#define DEVICE_TYPE "sensor_porta"
#define DEVICE_VERSION "1.0.0"
#define HARDWARE_VERSION "ESP32-C3-SuperMini-COM9"

// ========== SPARKPLUG ==========
#define GROUP_ID "casa_prototipo"
#define EDGE_NODE_ID "bbb_casa_1"
#define DATA_TYPE 

// ========== WIFI ==========
#define WIFI_SSID "Coelho Andrade"
#define WIFI_PASS "190520jg"
#define WIFI_TIMEOUT_MS 15000

// ========== MQTT ==========
#define MQTT_BROKER "192.168.15.38"
#define MQTT_PORT 1883
#define MQTT_USER "usuario"
#define MQTT_PASS "senha"
#define MQTT_USE_TLS false

// ========== HARDWARE (SuperMini) ==========
#define HALL_PIN 3
#define BAT_ADC_PIN 0
#define LED_PIN 10

// ========== TIMINGS ==========
#define DEBOUNCE_MS 100
#define MQTT_TIMEOUT_MS 10000

// ========== DEBUG ==========
#define DEBUG 1

#if DEBUG
  #define DEBUG_PRINT(x) Serial.print(x)
  #define DEBUG_PRINTLN(x) Serial.println(x)
  #define DEBUG_PRINTF(...) Serial.printf(__VA_ARGS__)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_PRINTF(...)
#endif