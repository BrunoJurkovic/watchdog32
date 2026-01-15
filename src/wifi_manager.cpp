#include <Arduino.h>
#include "wifi_manager.h"
#include <WiFi.h>

bool WiFiManager::begin(const char* ssid, const char* password) {
    _ssid = ssid;
    _password = password;
    return connect();
}

bool WiFiManager::connect() {
    Serial.print("[WiFi] Connecting to ");
    Serial.println(_ssid);

    WiFi.mode(WIFI_STA);
    WiFi.begin(_ssid, _password);

    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED &&
           millis() - startAttempt < CONNECTION_TIMEOUT_MS) {
        delay(500);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("[WiFi] Connected! IP: ");
        Serial.println(WiFi.localIP());
        return true;
    }

    Serial.println("[WiFi] Connection failed");
    return false;
}

bool WiFiManager::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}

void WiFiManager::maintain() {
    if (WiFi.status() == WL_CONNECTED) {
        return;
    }

    unsigned long now = millis();
    if (now - _lastReconnectAttempt >= RECONNECT_INTERVAL_MS) {
        _lastReconnectAttempt = now;
        Serial.println("[WiFi] Connection lost, attempting reconnect...");
        connect();
    }
}

String WiFiManager::getLocalIP() {
    return WiFi.localIP().toString();
}
