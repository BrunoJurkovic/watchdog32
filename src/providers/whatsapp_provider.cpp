#include <Arduino.h>
#include "whatsapp_provider.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

bool WhatsAppProvider::configure(JsonObject config) {
    _enabled = config["enabled"] | false;
    _apiToken = config["api_token"] | "";
    _to = config["to"] | "";

    if (_enabled && (_apiToken.length() == 0 || _to.length() == 0)) {
        Serial.println("[WhatsApp] Warning: Enabled but missing api_token or to");
        _enabled = false;
    }

    Serial.print("[WhatsApp] Provider ");
    Serial.println(_enabled ? "enabled" : "disabled");

    return true;
}

bool WhatsAppProvider::send(const char* serviceName, const char* message, bool isDown) {
    if (!_enabled) return false;

    HTTPClient http;
    WiFiClientSecure secureClient;
    secureClient.setInsecure();

    String url = "https://gate.whapi.cloud/messages/text";

    if (!http.begin(secureClient, url)) {
        Serial.println("[WhatsApp] Failed to begin HTTP connection");
        return false;
    }

    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", "Bearer " + _apiToken);

    // Build message text
    String emoji = isDown ? "\xF0\x9F\x94\xB4" : "\xF0\x9F\x9F\xA2";  // Red/Green circle UTF-8
    String status = isDown ? "DOWN" : "UP";
    String fullMessage = emoji + " *" + String(serviceName) + " is " + status + "*\n" + String(message);

    // Build JSON payload manually to avoid escaping issues
    String payload = "{\"to\":\"" + _to + "\",\"body\":\"" + escapeJson(fullMessage) + "\"}";

    int httpCode = http.POST(payload);

    bool success = (httpCode >= 200 && httpCode < 300);

    Serial.print("[WhatsApp] Send ");
    Serial.print(success ? "OK" : "FAILED");
    Serial.print(" (HTTP ");
    Serial.print(httpCode);
    Serial.println(")");

    if (!success) {
        String response = http.getString();
        Serial.print("[WhatsApp] Response: ");
        Serial.println(response);
    }

    http.end();

    return success;
}

String WhatsAppProvider::escapeJson(const String& text) {
    String result;
    result.reserve(text.length() + 16);

    for (size_t i = 0; i < text.length(); i++) {
        char c = text.charAt(i);
        switch (c) {
            case '"':  result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default:   result += c; break;
        }
    }

    return result;
}
