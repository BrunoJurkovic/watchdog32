#include <Arduino.h>
#include "telegram_provider.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

bool TelegramProvider::configure(JsonObject config) {
    _enabled = config["enabled"] | false;
    _botToken = config["bot_token"] | "";
    _chatId = config["chat_id"] | "";

    if (_enabled && (_botToken.length() == 0 || _chatId.length() == 0)) {
        Serial.println("[Telegram] Warning: Enabled but missing bot_token or chat_id");
        _enabled = false;
    }

    Serial.print("[Telegram] Provider ");
    Serial.println(_enabled ? "enabled" : "disabled");

    return true;
}

bool TelegramProvider::send(const char* serviceName, const char* message, bool isDown) {
    if (!_enabled) return false;

    HTTPClient http;
    WiFiClientSecure secureClient;
    secureClient.setInsecure();

    String url = "https://api.telegram.org/bot" + _botToken + "/sendMessage";

    if (!http.begin(secureClient, url)) {
        Serial.println("[Telegram] Failed to begin HTTP connection");
        return false;
    }

    http.addHeader("Content-Type", "application/json");

    // Build message text
    String emoji = isDown ? "🔴" : "🟢";
    String status = isDown ? "DOWN" : "UP";
    String escapedService = escapeMarkdown(String(serviceName));
    String escapedMessage = escapeMarkdown(String(message));

    String text = emoji + " *" + escapedService + " is " + status + "*\n" + escapedMessage;

    // Build JSON payload
    JsonDocument doc;
    doc["chat_id"] = _chatId;
    doc["text"] = text;
    doc["parse_mode"] = "Markdown";

    String payload;
    serializeJson(doc, payload);

    int httpCode = http.POST(payload);

    bool success = (httpCode >= 200 && httpCode < 300);

    Serial.print("[Telegram] Send ");
    Serial.print(success ? "OK" : "FAILED");
    Serial.print(" (HTTP ");
    Serial.print(httpCode);
    Serial.println(")");

    http.end();

    return success;
}

String TelegramProvider::escapeMarkdown(const String& text) {
    String result = text;
    // Escape special Markdown characters
    result.replace("_", "\\_");
    result.replace("*", "\\*");
    result.replace("[", "\\[");
    result.replace("]", "\\]");
    result.replace("(", "\\(");
    result.replace(")", "\\)");
    result.replace("~", "\\~");
    result.replace("`", "\\`");
    result.replace(">", "\\>");
    result.replace("#", "\\#");
    result.replace("+", "\\+");
    result.replace("-", "\\-");
    result.replace("=", "\\=");
    result.replace("|", "\\|");
    result.replace("{", "\\{");
    result.replace("}", "\\}");
    result.replace(".", "\\.");
    result.replace("!", "\\!");
    return result;
}
