#include <Arduino.h>
#include "config_manager.h"
#include <LittleFS.h>

bool ConfigManager::begin() {
    if (!LittleFS.begin(true)) {
        Serial.println("[Config] Failed to mount LittleFS");
        return false;
    }
    Serial.println("[Config] LittleFS mounted successfully");
    return true;
}

bool ConfigManager::load() {
    File file = LittleFS.open("/config.json", "r");
    if (!file) {
        Serial.println("[Config] Failed to open /config.json");
        return false;
    }

    DeserializationError error = deserializeJson(_doc, file);
    file.close();

    if (error) {
        Serial.print("[Config] JSON parse error: ");
        Serial.println(error.c_str());
        return false;
    }

    _valid = true;
    Serial.println("[Config] Configuration loaded successfully");
    return true;
}

const char* ConfigManager::getWifiSsid() {
    return _doc["wifi"]["ssid"] | "";
}

const char* ConfigManager::getWifiPassword() {
    return _doc["wifi"]["password"] | "";
}

JsonArray ConfigManager::getServices() {
    return _doc["services"].as<JsonArray>();
}

JsonObject ConfigManager::getNotificationConfig(const char* provider) {
    return _doc["notifications"][provider].as<JsonObject>();
}

JsonObject ConfigManager::getSettings() {
    return _doc["settings"].as<JsonObject>();
}

bool ConfigManager::isValid() {
    return _valid;
}
