#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include "config.h"

// Variáveis globais MQTT
extern PubSubClient mqttClient;

// Tópicos dinâmicos (gerados com device_id)
extern String topicAnnounce;
extern String topicData;
extern String topicLWT;
extern String topicCmd;

// Flag para controle de sleep
extern volatile bool sleepCommandReceived;

// Funções
void initMQTT();
bool connectMQTT();
void disconnectMQTT();
bool isMQTTConnected();
void mqttLoop();

// Publicações
bool publishAnnounce();
bool publishData();

// Callback de mensagens recebidas
void mqttCallback(char* topic, byte* payload, unsigned int length);