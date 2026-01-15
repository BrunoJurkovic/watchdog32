#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <Arduino.h>

class WiFiManager {
public:
    bool begin(const char* ssid, const char* password);
    bool isConnected();
    void maintain();
    String getLocalIP();

private:
    const char* _ssid = nullptr;
    const char* _password = nullptr;
    unsigned long _lastReconnectAttempt = 0;
    static const unsigned long RECONNECT_INTERVAL_MS = 10000;
    static const unsigned long CONNECTION_TIMEOUT_MS = 30000;

    bool connect();
};

#endif
