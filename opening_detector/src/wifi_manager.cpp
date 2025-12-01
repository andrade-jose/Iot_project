#include "WiFi_manager.h"

bool connectWiFi() {
    DEBUG_PRINTLN("\n=== CONECTANDO WiFi ===");

    WiFi.disconnect(true);  // Garantir desconexão prévia

    WiFi.mode(WIFI_OFF);
    delay(100);

    WiFi.mode(WIFI_STA);

    DEBUG_PRINTF("SSID: %s\n", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    unsigned long startTime = millis();
    while (WiFi.status() != WL_CONNECTED)
    {
        if (millis() - startTime > WIFI_TIMEOUT_MS) {
            DEBUG_PRINTLN("! Falha ao conectar WiFi (timeout)");
            return false;
        }

        delay(500);
        DEBUG_PRINT(".");
    }
    
    if (WiFi.status() == WL_CONNECTED)
    {
        DEBUG_PRINTLN("\n✓ WiFi conectado");
        DEBUG_PRINTF("IP: %s\n", WiFi.localIP().toString().c_str());
        DEBUG_PRINTF("RSSI: %d dBm\n", WiFi.RSSI());
        return true;
    } else {
        DEBUG_PRINTLN("\n! Falha ao conectar WiFi");
        return false;
    }
}

void disconnectWiFi() {
    WiFi.disconnect(true);
    DEBUG_PRINTLN("✓ WiFi desconectado");
}

bool isWiFiConnected() {
    return (WiFi.status() == WL_CONNECTED);
}

String getIP() {
    return WiFi.localIP().toString();
}

int getRSSI() {
    return WiFi.RSSI();
}