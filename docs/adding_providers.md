# Adding New Notification Providers

This guide explains how to add new notification backends to Watchdog32.

## Overview

Watchdog32 uses a plugin-style architecture for notification providers. Each provider implements the `NotificationProvider` interface.

## Steps

### 1. Create Header File

Create `src/providers/your_provider.h`:

```cpp
#ifndef YOUR_PROVIDER_H
#define YOUR_PROVIDER_H

#include "notification_provider.h"

class YourProvider : public NotificationProvider {
public:
    const char* getName() const override { return "your_provider"; }
    bool configure(JsonObject config) override;
    bool isEnabled() const override { return _enabled; }
    bool send(const char* serviceName, const char* message, bool isDown) override;

private:
    bool _enabled = false;
    // Add your config fields here
    String _apiKey;
};

#endif
```

### 2. Implement the Provider

Create `src/providers/your_provider.cpp`:

```cpp
#include "your_provider.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

bool YourProvider::configure(JsonObject config) {
    _enabled = config["enabled"] | false;
    _apiKey = config["api_key"] | "";

    // Validate required fields
    if (_enabled && _apiKey.length() == 0) {
        Serial.println("[YourProvider] Warning: Enabled but no api_key configured");
        _enabled = false;
    }

    Serial.print("[YourProvider] Provider ");
    Serial.println(_enabled ? "enabled" : "disabled");

    return true;
}

bool YourProvider::send(const char* serviceName, const char* message, bool isDown) {
    if (!_enabled) return false;

    HTTPClient http;
    WiFiClientSecure secureClient;
    secureClient.setInsecure();  // Skip cert validation

    if (!http.begin(secureClient, "https://your-api.com/endpoint")) {
        Serial.println("[YourProvider] Failed to begin HTTP connection");
        return false;
    }

    // Build and send your request
    http.addHeader("Content-Type", "application/json");
    http.addHeader("Authorization", "Bearer " + _apiKey);

    // ... build payload ...

    int httpCode = http.POST(payload);
    bool success = (httpCode >= 200 && httpCode < 300);

    Serial.print("[YourProvider] Send ");
    Serial.print(success ? "OK" : "FAILED");
    Serial.print(" (HTTP ");
    Serial.print(httpCode);
    Serial.println(")");

    http.end();
    return success;
}
```

### 3. Register in main.cpp

Add includes and registration:

```cpp
#include "providers/your_provider.h"

YourProvider yourProvider;

void setup() {
    // ...existing code...

    notificationManager.registerProvider(&yourProvider);

    JsonObject notifications = configManager.getNotificationConfig("your_provider");
    if (!notifications.isNull()) {
        yourProvider.configure(notifications);
    }

    // ...existing code...
}
```

### 4. Add Config Schema

Add to `data/config.json`:

```json
"notifications": {
    "your_provider": {
        "enabled": false,
        "api_key": ""
    }
}
```

## Best Practices

- Always check `_enabled` at the start of `send()`
- Use `WiFiClientSecure` with `setInsecure()` for HTTPS (ESP32-C3 has limited cert storage)
- Log status with provider name prefix for debugging
- Validate required config fields in `configure()`
- Return `false` from `send()` on any failure

## Memory Considerations

- ESP32-C3 has limited RAM (~320KB)
- HTTPS connections consume ~40KB during TLS handshake
- Keep provider instances small
- Avoid large string allocations
