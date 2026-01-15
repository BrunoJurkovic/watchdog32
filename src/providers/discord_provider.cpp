#include <Arduino.h>
#include "discord_provider.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

bool DiscordProvider::configure(JsonObject config) {
    _enabled = config["enabled"] | false;
    _webhookUrl = config["webhook_url"] | "";
    _username = config["username"] | "Watchdog32";

    if (_enabled && _webhookUrl.length() == 0) {
        Serial.println("[Discord] Warning: Enabled but no webhook URL configured");
        _enabled = false;
    }

    Serial.print("[Discord] Provider ");
    Serial.println(_enabled ? "enabled" : "disabled");

    return true;
}

bool DiscordProvider::send(const char* serviceName, const char* message, bool isDown) {
    if (!_enabled) return false;

    HTTPClient http;
    WiFiClientSecure secureClient;
    secureClient.setInsecure();

    if (!http.begin(secureClient, _webhookUrl)) {
        Serial.println("[Discord] Failed to begin HTTP connection");
        return false;
    }

    http.addHeader("Content-Type", "application/json");

    // Build JSON payload
    JsonDocument doc;
    doc["username"] = _username;

    JsonArray embeds = doc["embeds"].to<JsonArray>();
    JsonObject embed = embeds.add<JsonObject>();

    String emoji = isDown ? "🔴" : "🟢";
    String status = isDown ? "DOWN" : "UP";
    embed["title"] = emoji + " " + String(serviceName) + " is " + status;
    embed["description"] = message;
    embed["color"] = isDown ? 15158332 : 3066993;  // Red or Green

    String payload;
    serializeJson(doc, payload);

    int httpCode = http.POST(payload);

    // Discord returns 204 No Content on success
    bool success = (httpCode >= 200 && httpCode < 300);

    Serial.print("[Discord] Send ");
    Serial.print(success ? "OK" : "FAILED");
    Serial.print(" (HTTP ");
    Serial.print(httpCode);
    Serial.println(")");

    http.end();

    return success;
}
