#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <Arduino.h>
#include <ArduinoJson.h>

class ConfigManager {
public:
    bool begin();
    bool load();

    const char* getWifiSsid();
    const char* getWifiPassword();

    JsonArray getServices();
    JsonObject getNotificationConfig(const char* provider);
    JsonObject getSettings();

    bool isValid();

private:
    JsonDocument _doc;
    bool _valid = false;
};

#endif
