#include <Arduino.h>
#include "ntfy_provider.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

bool NtfyProvider::configure(JsonObject config) {
    _enabled = config["enabled"] | false;
    _server = config["server"] | "https://ntfy.sh";
    _topic = config["topic"] | "";
    _priorityDown = config["priority_down"] | "5";
    _priorityUp = config["priority_up"] | "2";

    if (_enabled && _topic.length() == 0) {
        Serial.println("[ntfy] Warning: Enabled but no topic configured");
        _enabled = false;
    }

    Serial.print("[ntfy] Provider ");
    Serial.println(_enabled ? "enabled" : "disabled");

    return true;
}

bool NtfyProvider::send(const char* serviceName, const char* message, bool isDown) {
    if (!_enabled) return false;

    HTTPClient http;
    WiFiClient* client = nullptr;
    WiFiClientSecure* secureClient = nullptr;

    String url = _server + "/" + _topic;
    bool isHttps = url.startsWith("https://");

    if (isHttps) {
        secureClient = new WiFiClientSecure();
        secureClient->setInsecure();
        client = secureClient;
    } else {
        client = new WiFiClient();
    }

    if (!http.begin(*client, url)) {
        Serial.println("[ntfy] Failed to begin HTTP connection");
        delete client;
        return false;
    }

    // Build title
    String title = String(serviceName) + " is " + (isDown ? "DOWN" : "UP");

    // Set headers
    http.addHeader("Title", title);
    http.addHeader("Priority", isDown ? _priorityDown : _priorityUp);
    http.addHeader("Tags", isDown ? "rotating_light,skull" : "white_check_mark");

    int httpCode = http.POST(message);

    bool success = (httpCode >= 200 && httpCode < 300);

    Serial.print("[ntfy] Send ");
    Serial.print(success ? "OK" : "FAILED");
    Serial.print(" (HTTP ");
    Serial.print(httpCode);
    Serial.println(")");

    http.end();
    delete client;

    return success;
}
