#include <Arduino.h>
#include "config.h"
#include "device.h"
#include "sensors.h"
#include "wifi_manager.h"     // usa connectWiFi(), getIP(), getRSSI()
#include "mqtt_manager.h"     // usa connectMQTT(), publishX()

void setup() {
    Serial.begin(115200);
    delay(700);

    Serial.println("\n========================================");
    Serial.println("        DEBUG TEMPORARIO - MAIN         ");
    Serial.println("========================================\n");

    generateDeviceId();
    initSensors();
    bootCount++;

    Serial.printf("[BOOT] Contagem: %d\n", bootCount);
    Serial.printf("[DEVICE] ID: %s\n", deviceId.c_str());

    // -------------------------------------------------------
    // WIFI
    // -------------------------------------------------------
    Serial.println("\n[WIFI] Tentando conectar...");

    if (!connectWiFi()) {
        Serial.println("[WIFI] ❌ Falha ao conectar!");
    } else {
        Serial.println("[WIFI] ✔ Conectado!");
        Serial.printf("[WIFI] IP: %s\n", getIP().c_str());
        Serial.printf("[WIFI] RSSI: %d dBm\n", getRSSI());
    }

    // -------------------------------------------------------
    // MQTT
    // -------------------------------------------------------
    Serial.println("\n[MQTT] Inicializando...");
    initMQTT();

    Serial.println("[MQTT] Tentando conectar ao broker...");

    if (!connectMQTT()) {
        Serial.println("[MQTT] ❌ Falha ao conectar ao broker!");
    } else {
        Serial.println("[MQTT] ✔ Conectado!");

        // Mostrar tópicos atuais
        Serial.println("[MQTT] Tópicos configurados:");
        Serial.printf("  Announce: %s\n", topicAnnounce.c_str());
        Serial.printf("  Data:     %s\n", topicData.c_str());
        Serial.printf("  LWT:      %s\n", topicLWT.c_str());
        Serial.printf("  Cmd:      %s\n", topicCmd.c_str());
    }

    // -------------------------------------------------------
    // PUBLICAÇÕES
    // -------------------------------------------------------
    Serial.println("\n[MQTT] Iniciando publicações...");

    if (publishOnline())
        Serial.println("[MQTT] ✔ publishOnline OK");
    else
        Serial.println("[MQTT] ❌ publishOnline FALHOU");

    if (publishAnnounce())
        Serial.println("[MQTT] ✔ publishAnnounce OK");
    else
        Serial.println("[MQTT] ❌ publishAnnounce FALHOU");

    if (publishData())
        Serial.println("[MQTT] ✔ publishData OK");
    else
        Serial.println("[MQTT] ❌ publishData FALHOU");

    // -------------------------------------------------------
    // CHAMADA PRINCIPAL
    // -------------------------------------------------------
    Serial.println("\n[APP] Executando shouldPublishAndHandleMQTT()...");
    bool ok = shouldPublishAndHandleMQTT();

    Serial.printf("[APP] Resultado: %s\n",
                  ok ? "✔ OK" : "❌ FALHOU");

    // -------------------------------------------------------
    // PREPARAR SLEEP
    // -------------------------------------------------------
    Serial.println("\n[SENSORS] Configurando interrupt de wake...");
    enableSleepInterrupt();

    Serial.println("\n[SLEEP] Entrando em deep sleep...");
    Serial.flush();
    esp_deep_sleep_start();
}

void loop() {
    // nunca executa
}
