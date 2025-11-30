#include "sensors.h"
#include <WiFi.h>
#include "driver/rtc_io.h"
#include "wifi_manager.h"
#include "mqtt_manager.h"

SensorData sensorData;

// Definições de variáveis RTC para manter estado entre deep sleeps
RTC_DATA_ATTR int bootCount = 0;
RTC_DATA_ATTR bool lastPublishedDoorState = false;
RTC_DATA_ATTR unsigned long lastPeriodicPublish = 0;

// Variável para detectar mudança via interrupção
volatile bool doorChanged = false;

void IRAM_ATTR doorInterrupt() {
    doorChanged = true;
}

void initSensors() {
    pinMode(HALL_PIN, INPUT_PULLUP);
    pinMode(BAT_ADC_PIN, INPUT);
    
    // Configurar interrupção para mudança de estado da porta
    attachInterrupt(digitalPinToInterrupt(HALL_PIN), doorInterrupt, CHANGE);
    
    DEBUG_PRINTLN("✓ Sensores inicializados com interrupção");
}

void enableSleepInterrupt() {
    gpio_wakeup_enable((gpio_num_t)HALL_PIN, GPIO_INTR_HIGH_LEVEL);
    esp_sleep_enable_gpio_wakeup();
}

bool checkDoorChange() {
    if (doorChanged) {
        doorChanged = false;
        return true;
    }
    return false;
}

void readSensors() {
    // Porta
    int hallValue = digitalRead(HALL_PIN);
    sensorData.doorOpen = (hallValue == HIGH);
    
    // Bateria (média de 10 leituras)
    int adcSum = 0;
    for(int i = 0; i < 10; i++) {
        adcSum += analogRead(BAT_ADC_PIN);
        delay(5);
    }
    sensorData.batteryVoltage = (adcSum / 10.0 / 4095.0) * 3.3;
    
    // Boot count
    sensorData.bootCount = bootCount;
    
    // RSSI (só se WiFi estiver conectado)
    sensorData.rssi = WiFi.isConnected() ? WiFi.RSSI() : -999;
}

// Toda a lógica de decisão fica aqui
bool shouldPublishAndHandleMQTT() {
    readSensors();
    
    bool doorStateChanged = checkDoorChange();
    bool shouldPublish = false;
    
    // 1. Verificar se porta mudou
    if (doorStateChanged && sensorData.doorOpen != lastPublishedDoorState) {
        shouldPublish = true;
        Serial.println("✓ Porta mudou - deve publicar");
    }
    
    // 2. Verificar publicação periódica (a cada ~24h)
    if (bootCount % 17280 == 0) { // ~24h considerando 5s entre sleeps
        shouldPublish = true;
        Serial.println("✓ Publicação periódica (24h)");
    }
    
    if (shouldPublish) {
        Serial.println("Conectando WiFi e MQTT...");
        
        // Conectar WiFi
        if (connectWiFi()) {
            initMQTT();
            
            // Conectar MQTT
            if (connectMQTT()) {
                // Publicar announce se for a primeira vez ou mudança importante
                if (lastPublishedDoorState == false && bootCount == 1) { // Estado inicial
                    publishAnnounce();
                }
                
                // Publicar dados
                if (publishData()) {
                    // Atualizar estado apenas se publicação for bem sucedida
                    lastPublishedDoorState = sensorData.doorOpen;
                    Serial.println("✓ Publicação realizada com sucesso");
                }
                
                // Pequeno delay para garantir o envio
                delay(500);
            } else {
                Serial.println("! Falha ao conectar MQTT");
            }
            
            // Desconectar
            disconnectMQTT();
            disconnectWiFi();
        } else {
            Serial.println("! Falha ao conectar WiFi");
        }
        
        return true;
    }
    
    return false;
}

void printSensorStatus() {
    Serial.printf("Porta: %s | Bateria: %.2fV | Boot: %d | Última publicação: %s\n",
                  sensorData.doorOpen ? "ABERTA" : "FECHADA",
                  sensorData.batteryVoltage,
                  bootCount,
                  lastPublishedDoorState ? "ABERTA" : "FECHADA");
}