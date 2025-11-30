#include "mqtt_manager.h"
#include "device.h"
#include "sensors.h"
#include "wifi_manager.h"
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

// Cliente WiFi
#if MQTT_USE_TLS
WiFiClientSecure wifiClient;
#else
WiFiClient wifiClient;
#endif

// Cliente MQTT
PubSubClient mqttClient(wifiClient);

// Tópicos (serão gerados no initMQTT)
String topicAnnounce;
String topicData;
String topicLWT;
String topicCmd;

void initMQTT() {
    // 1. Gerar tópicos com device_id
    topicAnnounce = "gateway/" + String(GROUP_ID) + "/announce";
    topicData = "gateway/" + String(GROUP_ID) + "/data/" + deviceId;
    topicLWT = "gateway/" + String(GROUP_ID) + "/lwt/" + deviceId;
    topicCmd = "gateway/" + String(GROUP_ID) + "/cmd/" + deviceId;
    
    // 2. Configurar broker
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    
    // 3. Configurar callback
    mqttClient.setCallback(mqttCallback);
    
    // 4. Configurar buffer size
    mqttClient.setBufferSize(1024);
}

bool connectMQTT() {
    // 1. Verificar se WiFi está conectado
    if (!isWiFiConnected()) {
        DEBUG_PRINTLN("! WiFi não conectado. Não é possível conectar MQTT.");
        return false;
    }
    
    // 2. Criar payload LWT (JSON)
    String lwtPayload = "{\"device_id\":\"" + deviceId + "\",\"status\":\"offline\"}";
    
    // 3. Conectar com LWT 
    mqttClient.connect(
        deviceId.c_str(),
        MQTT_USER,
        MQTT_PASS,
        topicLWT.c_str(),    // LWT topic
        0,                   // LWT QoS
        true,                // LWT retained
        lwtPayload.c_str()   // LWT payload
    );
    
    // 4. Se conectou, subscribe em CMD
    if (mqttClient.connected())
    {
        mqttClient.subscribe(topicCmd.c_str());
        DEBUG_PRINTLN("Conectado e inscrito em cmd");
        
        // 5. Publicar ONLINE (apenas se conectou)
        publishOnline();
        return true;
    } else {
        DEBUG_PRINTLN("Falha ao conectar em cmd");
        return false;
    }
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
    // 1. Converter payload para String
    String message;
    for (unsigned int i = 0; i < length; i++) {
        message += (char)payload[i];
    }
    
    // 2. Debug
    DEBUG_PRINTLN("\n=== MENSAGEM RECEBIDA MQTT ===");
    DEBUG_PRINTF("Tópico: %s\n", topic);
    
    // 3. Verificar se é comando
    if (String(topic) == topicCmd) {
        DEBUG_PRINTLN("Comando recebido:");
        DEBUG_PRINTLN(message);
        // Aqui você pode processar o comando conforme necessário
    } else {
        DEBUG_PRINTLN("Tópico desconhecido.");
    }
}

bool publishOnline() {
    String onlinePayload = "{\"device_id\":\"" + deviceId + "\",\"status\":\"online\"}";
    boolean success = mqttClient.publish(topicLWT.c_str(), onlinePayload.c_str(), true);
    
    if (success) {
        DEBUG_PRINTLN("✓ Publicado ONLINE no LWT");
    } else {
        DEBUG_PRINTLN("! Falha ao publicar ONLINE no LWT");
    }
    
    return success;
}

bool publishAnnounce() {
    String announcePayload = "{\"device_id\":\"" + deviceId + "\",\"type\":\"" + DEVICE_TYPE + "\",\"version\":\"" + DEVICE_VERSION + "\"}";
    
    boolean success = mqttClient.publish(topicAnnounce.c_str(), announcePayload.c_str());
    
    if (success) {
        DEBUG_PRINTLN("✓ Announce publicado");
    } else {
        DEBUG_PRINTLN("! Falha ao publicar announce");
    }
    
    return success;
}

bool publishData() {
    // Apenas publica os dados atuais dos sensores
    String eventPayload = "{";
    eventPayload += "\"device_id\":\"" + deviceId + "\"";
    eventPayload += ",\"type\":\"door_event\"";
    eventPayload += ",\"door_open\":" + String(sensorData.doorOpen ? "true" : "false");
    eventPayload += ",\"battery_voltage\":" + String(sensorData.batteryVoltage, 2);
    eventPayload += ",\"boot_count\":" + String(sensorData.bootCount);
    
    if (sensorData.rssi != -999) {
        eventPayload += ",\"rssi\":" + String(sensorData.rssi);
    }
    
    eventPayload += "}";
    
    boolean success = mqttClient.publish(topicData.c_str(), eventPayload.c_str());
    
    if (success) {
        DEBUG_PRINTLN("✓ Dados publicados: " + String(sensorData.doorOpen ? "ABERTA" : "FECHADA"));
    } else {
        DEBUG_PRINTLN("! Falha ao publicar dados");
    }
    
    return success;
}

// Funções auxiliares
void disconnectMQTT() {
    mqttClient.disconnect();
}

bool isMQTTConnected() {
    return mqttClient.connected();
}

void mqttLoop() {
    mqttClient.loop();
}