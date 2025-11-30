#include "device.h"

// Definição da variável global
String deviceId = "";

void generateDeviceId() {
    uint8_t mac[6];
    WiFi.mode(WIFI_STA);
    WiFi.macAddress(mac);
    
    char macStr[7];
    sprintf(macStr, "%02X%02X%02X", mac[3], mac[4], mac[5]);
    
    deviceId = String(DEVICE_TYPE) + "_" + String(macStr);
    
    DEBUG_PRINTLN("\n=== DEVICE ID GERADO ===");
    DEBUG_PRINTF("MAC completo: %02X:%02X:%02X:%02X:%02X:%02X\n", 
                 mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    DEBUG_PRINTF("Device ID: %s\n", deviceId.c_str());
    DEBUG_PRINTLN("========================\n");
}