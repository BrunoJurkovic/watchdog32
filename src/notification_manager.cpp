#include <Arduino.h>
#include "notification_manager.h"

void NotificationManager::registerProvider(NotificationProvider* provider) {
    if (_providerCount >= MAX_PROVIDERS) {
        Serial.println("[Notify] Warning: Maximum provider limit reached");
        return;
    }
    _providers[_providerCount++] = provider;
    Serial.print("[Notify] Registered provider: ");
    Serial.println(provider->getName());
}

bool NotificationManager::configure(JsonObject notificationsConfig) {
    for (size_t i = 0; i < _providerCount; i++) {
        JsonObject providerConfig = notificationsConfig[_providers[i]->getName()];
        if (!providerConfig.isNull()) {
            _providers[i]->configure(providerConfig);
        }
    }
    return true;
}

void NotificationManager::notify(const ServiceStatus& service) {
    String message = buildMessage(service);
    bool isDown = (service.state == ServiceState::DOWN);

    Serial.print("[Notify] Sending notification for ");
    Serial.print(service.name);
    Serial.print(" (");
    Serial.print(isDown ? "DOWN" : "UP");
    Serial.println(")");

    for (size_t i = 0; i < _providerCount; i++) {
        if (_providers[i]->isEnabled()) {
            bool success = _providers[i]->send(
                service.name.c_str(),
                message.c_str(),
                isDown
            );
            Serial.print("[Notify] ");
            Serial.print(_providers[i]->getName());
            Serial.print(": ");
            Serial.println(success ? "sent" : "failed");
        }
    }
}

size_t NotificationManager::getEnabledProviderCount() {
    size_t count = 0;
    for (size_t i = 0; i < _providerCount; i++) {
        if (_providers[i]->isEnabled()) {
            count++;
        }
    }
    return count;
}

String NotificationManager::buildMessage(const ServiceStatus& service) {
    String message = "Service \"" + service.name + "\" ";

    if (service.state == ServiceState::DOWN) {
        message += "is unreachable.";
    } else {
        message += "has recovered.";
    }

    message += " Last HTTP status: ";
    if (service.lastHttpCode == 0) {
        message += "0 (timeout/connection failed)";
    } else {
        message += String(service.lastHttpCode);
    }

    return message;
}
