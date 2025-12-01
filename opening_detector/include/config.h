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
#define SLEEP_WAIT_TIMEOUT_MS 30000  // Timeout para aguardar comando de sleep (30s)

// ========== POWER MANAGEMENT ==========
#define CPU_FREQ_IDLE 40      // CPU em modo idle (MHz) - Reduzido para 40 MHz
#define CPU_FREQ_ACTIVE 160   // CPU em modo ativo (MHz)
#define SENSOR_CHECK_MS 200   // Intervalo de verificação do sensor (ms) - Aumentado para economizar

// ========== BATTERY (2x AA 1.5V = 3.0V) ==========
#define BATTERY_MAX_VOLTAGE 3.0    // Tensão máxima (pilhas novas)
#define BATTERY_MIN_VOLTAGE 2.0    // Tensão mínima (pilhas descarregadas)
#define BATTERY_CRITICAL 2.2       // Alerta de bateria crítica
#define BATTERY_WARNING 2.4        // Aviso de bateria baixa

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