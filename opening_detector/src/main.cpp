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

    // Verificar causa do wake-up
    esp_sleep_wakeup_cause_t wakeup_reason = esp_sleep_get_wakeup_cause();
    Serial.print("[WAKE] Causa do wake-up: ");
    switch(wakeup_reason) {
        case ESP_SLEEP_WAKEUP_GPIO:
            Serial.println("GPIO - Sensor mudou!");
            break;
        case ESP_SLEEP_WAKEUP_TIMER:
            Serial.println("Timer");
            break;
        case ESP_SLEEP_WAKEUP_UART:
            Serial.println("UART");
            break;
        case ESP_SLEEP_WAKEUP_UNDEFINED:
        default:
            Serial.println("Reset/Power-on");
            break;
    }

    generateDeviceId();

    Serial.println("╔════════════════════════════════════════╗");
    Serial.printf(" ║ Device ID: %-27s ║\n", deviceId.c_str());
    Serial.println("╚════════════════════════════════════════╝\n");

    initSensors();
    bootCount++;

    Serial.printf("[BOOT] Contagem: %d\n", bootCount);

    // -------------------------------------------------------
    // LEITURA DOS SENSORES
    // -------------------------------------------------------
    Serial.println("\n[SENSORS] Lendo sensores...");
    readSensors();
    printSensorStatus();

    // -------------------------------------------------------
    // WIFI
    // -------------------------------------------------------
    Serial.println("\n[WIFI] Tentando conectar...");

    if (!connectWiFi()) {
        Serial.println("[WIFI] ❌ Falha ao conectar!");
        Serial.println("[SYSTEM] Pulando publicações e indo direto para sleep");

        // Se não conectou WiFi, pula tudo e vai direto para sleep
        enableSleepInterrupt();
        Serial.println("\n[SLEEP] Entrando em deep sleep (sem conexão)...");
        Serial.flush();
        esp_deep_sleep_start();
    }

    Serial.println("[WIFI] ✔ Conectado!");
    Serial.printf("[WIFI] IP: %s\n", getIP().c_str());
    Serial.printf("[WIFI] RSSI: %d dBm\n", getRSSI());

    // -------------------------------------------------------
    // MQTT
    // -------------------------------------------------------
    Serial.println("\n[MQTT] Inicializando...");
    initMQTT();

    Serial.println("[MQTT] Tentando conectar ao broker...");

    if (!connectMQTT()) {
        Serial.println("[MQTT] ❌ Falha ao conectar ao broker!");
        Serial.println("[SYSTEM] Pulando publicações e indo direto para sleep");

        disconnectWiFi();
        enableSleepInterrupt();
        Serial.println("\n[SLEEP] Entrando em deep sleep (sem MQTT)...");
        Serial.flush();
        esp_deep_sleep_start();
    }

    Serial.println("[MQTT] ✔ Conectado!");
    Serial.printf("[MQTT] Estado da conexão: %d\n", mqttClient.connected() ? 1 : 0);

    // Mostrar tópicos atuais
    Serial.println("[MQTT] Tópicos configurados:");
    Serial.printf("  Announce: %s\n", topicAnnounce.c_str());
    Serial.printf("  Data:     %s\n", topicData.c_str());
    Serial.printf("  LWT:      %s\n", topicLWT.c_str());
    Serial.printf("  Cmd:      %s\n", topicCmd.c_str());

    // -------------------------------------------------------
    // PUBLICAÇÕES
    // -------------------------------------------------------
    Serial.println("\n[MQTT] Iniciando publicações...");

    // 1. Publicar announce apenas no primeiro boot
    if (bootCount == 1) {
        Serial.println("\n[MQTT] Publicando ANNOUNCE...");
        if (publishAnnounce())
            Serial.println("[MQTT] ✔ publishAnnounce OK");
        else
            Serial.println("[MQTT] ❌ publishAnnounce FALHOU");

        delay(200);
    }

    // 2. Sempre publicar dados (mudança de estado)
    Serial.println("\n[MQTT] Publicando DATA...");
    if (publishData()) {
        Serial.println("[MQTT] ✔ publishData OK");
        lastPublishedDoorState = sensorData.doorOpen;
    } else {
        Serial.println("[MQTT] ❌ publishData FALHOU");
    }

    delay(200);

    // -------------------------------------------------------
    // AGUARDAR COMANDO DE SLEEP VIA MQTT
    // -------------------------------------------------------
    Serial.println("\n[MQTT] Aguardando comando SLEEP do gateway...");
    Serial.printf("[MQTT] Tópico de comando: %s\n", topicCmd.c_str());
    Serial.printf("[MQTT] Envie 'sleep' para: mosquitto_pub -h %s -t \"%s\" -m \"sleep\"\n", MQTT_BROKER, topicCmd.c_str());

    unsigned long startWait = millis();

    while (!sleepCommandReceived && (millis() - startWait < SLEEP_WAIT_TIMEOUT_MS)) {
        mqttLoop();  // Processar mensagens MQTT
        delay(100);   // Pequeno delay para não sobrecarregar
    }

    if (sleepCommandReceived) {
        Serial.println("\n[MQTT] ✓ Comando SLEEP recebido!");
    } else {
        Serial.println("\n[MQTT] ⚠ Timeout aguardando comando SLEEP (30s)");
        Serial.println("[MQTT] Entrando em sleep mesmo sem comando...");
    }

    // -------------------------------------------------------
    // DESCONECTAR PARA ECONOMIZAR BATERIA
    // -------------------------------------------------------
    Serial.println("\n[POWER] Desconectando WiFi/MQTT para economizar bateria...");
    disconnectMQTT();
    disconnectWiFi();

    Serial.println("[POWER] Configurando modo de baixo consumo...");

    // Reduzir frequência da CPU para economizar energia
    setCpuFrequencyMhz(CPU_FREQ_IDLE);
    Serial.printf("[POWER] CPU reduzida para %d MHz\n", CPU_FREQ_IDLE);

    Serial.println("\n[POWER] Entrando em modo de monitoramento contínuo");
    Serial.println("[POWER] WiFi/MQTT serão reativados quando houver mudança no sensor");
    Serial.printf("[POWER] Verificando sensor a cada %d ms\n", SENSOR_CHECK_MS);
}

void loop() {
    // Aguardar evento de mudança (interrupt-driven, não polling!)
    static unsigned long lastDebounce = 0;

    // Verificar se houve mudança detectada pela interrupção
    extern volatile bool doorChanged;

    if (doorChanged) {
        // Debounce: aguardar 500ms
        if (millis() - lastDebounce > 500) {
            lastDebounce = millis();
            doorChanged = false; // Reset flag

            // Ler estado atual do sensor
            int currentState = digitalRead(HALL_PIN);
            bool currentDoorOpen = (currentState == HIGH);

            Serial.println("\n╔════════════════════════════════════════╗");
            Serial.println("║     MUDANÇA DE ESTADO DETECTADA!      ║");
            Serial.println("╚════════════════════════════════════════╝");
            Serial.printf("Estado anterior: %s\n", lastPublishedDoorState ? "ABERTA" : "FECHADA");
            Serial.printf("Estado atual:    %s\n", currentDoorOpen ? "ABERTA" : "FECHADA");
            Serial.printf("Pino digital:    %s\n", currentState == HIGH ? "HIGH" : "LOW");
            Serial.println("════════════════════════════════════════\n");

            // Atualizar dados do sensor
            sensorData.doorOpen = currentDoorOpen;
            sensorData.bootCount = bootCount;

            // Reativar CPU para operações de rede
            Serial.printf("[POWER] Aumentando CPU para %d MHz...\n", CPU_FREQ_ACTIVE);
            setCpuFrequencyMhz(CPU_FREQ_ACTIVE);

            // Conectar WiFi
            Serial.println("[WIFI] Reconectando...");
            if (connectWiFi()) {
                Serial.println("[WIFI] ✔ Reconectado!");
                sensorData.rssi = WiFi.RSSI();

                // Conectar MQTT
                Serial.println("[MQTT] Reconectando...");
                initMQTT();
                if (connectMQTT()) {
                    Serial.println("[MQTT] ✔ Reconectado!");

                    // Publicar mudança
                    Serial.println("[MQTT] Publicando mudança de estado...");
                    if (publishData()) {
                        Serial.println("[MQTT] ✔ Mudança publicada!");
                        lastPublishedDoorState = currentDoorOpen;

                        // Aguardar comando de confirmação (5 segundos)
                        Serial.println("[MQTT] Aguardando confirmação do gateway (5s)...");
                        unsigned long startWait = millis();
                        while (millis() - startWait < 5000) {
                            mqttLoop();
                            delay(100);
                        }
                    } else {
                        Serial.println("[MQTT] ❌ Falha ao publicar!");
                    }

                    // Desconectar
                    disconnectMQTT();
                } else {
                    Serial.println("[MQTT] ❌ Falha ao conectar!");
                }

                disconnectWiFi();
            } else {
                Serial.println("[WIFI] ❌ Falha ao conectar!");
            }

            // Reduzir CPU novamente
            Serial.printf("[POWER] Reduzindo CPU para %d MHz...\n", CPU_FREQ_IDLE);
            setCpuFrequencyMhz(CPU_FREQ_IDLE);
        }
    }

    // CPU em modo idle - consumo mínimo
    // Apenas aguarda interrupção do sensor
    delay(100);
}
