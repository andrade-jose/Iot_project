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

// Flag para controle de sleep
volatile bool sleepCommandReceived = false;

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

    DEBUG_PRINTF("Tentando conectar MQTT ao broker: %s:%d\n", MQTT_BROKER, MQTT_PORT);
    DEBUG_PRINTF("Client ID: %s\n", deviceId.c_str());

    // 2. Conectar SEM LWT (simplificado)
    bool connected = mqttClient.connect(
        deviceId.c_str(),
        MQTT_USER,
        MQTT_PASS
    );

    // 3. Verificar resultado
    if (connected)
    {
        DEBUG_PRINTLN("✓ MQTT Conectado!");
        DEBUG_PRINTF("Inscrevendo no tópico CMD: %s\n", topicCmd.c_str());

        bool subscribed = mqttClient.subscribe(topicCmd.c_str());
        if (subscribed) {
            DEBUG_PRINTLN("✓ Inscrito em CMD");
        } else {
            DEBUG_PRINTLN("! Falha ao inscrever em CMD");
        }

        delay(100);
        return true;
    } else {
        DEBUG_PRINTLN("! Falha ao conectar MQTT");
        DEBUG_PRINTF("! Estado MQTT: %d\n", mqttClient.state());
        DEBUG_PRINTLN("! Códigos de erro:");
        DEBUG_PRINTLN("!   -4: MQTT_CONNECTION_TIMEOUT");
        DEBUG_PRINTLN("!   -3: MQTT_CONNECTION_LOST");
        DEBUG_PRINTLN("!   -2: MQTT_CONNECT_FAILED");
        DEBUG_PRINTLN("!   -1: MQTT_DISCONNECTED");
        DEBUG_PRINTLN("!    1: MQTT_CONNECT_BAD_PROTOCOL");
        DEBUG_PRINTLN("!    2: MQTT_CONNECT_BAD_CLIENT_ID");
        DEBUG_PRINTLN("!    3: MQTT_CONNECT_UNAVAILABLE");
        DEBUG_PRINTLN("!    4: MQTT_CONNECT_BAD_CREDENTIALS");
        DEBUG_PRINTLN("!    5: MQTT_CONNECT_UNAUTHORIZED");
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

        // 4. Processar comando de sleep
        if (message.indexOf("sleep") >= 0 || message.indexOf("SLEEP") >= 0) {
            DEBUG_PRINTLN("✓ Comando SLEEP reconhecido!");
            sleepCommandReceived = true;
        }
    } else {
        DEBUG_PRINTLN("Tópico desconhecido.");
    }
}

bool publishAnnounce() {
    if (!mqttClient.connected()) {
        DEBUG_PRINTLN("! MQTT não conectado - não é possível publicar ANNOUNCE");
        return false;
    }

    String announcePayload = "{\"device_id\":\"" + deviceId + "\",\"type\":\"" + DEVICE_TYPE + "\",\"version\":\"" + DEVICE_VERSION + "\"}";

    DEBUG_PRINTF("Publicando ANNOUNCE em: %s\n", topicAnnounce.c_str());
    DEBUG_PRINTF("Payload: %s\n", announcePayload.c_str());

    boolean success = mqttClient.publish(topicAnnounce.c_str(), announcePayload.c_str());
    delay(100); // Aguardar envio

    if (success) {
        DEBUG_PRINTLN("✓ Announce publicado");
    } else {
        DEBUG_PRINTLN("! Falha ao publicar announce");
        DEBUG_PRINTF("! Estado MQTT: %d\n", mqttClient.state());
    }

    return success;
}

bool publishData() {
    if (!mqttClient.connected()) {
        DEBUG_PRINTLN("! MQTT não conectado - não é possível publicar DATA");
        return false;
    }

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

    DEBUG_PRINTF("Publicando DATA em: %s\n", topicData.c_str());
    DEBUG_PRINTF("Payload: %s\n", eventPayload.c_str());
    DEBUG_PRINTF("Tamanho payload: %d bytes\n", eventPayload.length());

    boolean success = mqttClient.publish(topicData.c_str(), eventPayload.c_str());
    delay(100); // Aguardar envio

    if (success) {
        DEBUG_PRINTLN("✓ Dados publicados: " + String(sensorData.doorOpen ? "ABERTA" : "FECHADA"));
    } else {
        DEBUG_PRINTLN("! Falha ao publicar dados");
        DEBUG_PRINTF("! Estado MQTT: %d\n", mqttClient.state());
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