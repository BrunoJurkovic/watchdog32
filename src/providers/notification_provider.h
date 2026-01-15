#ifndef NOTIFICATION_PROVIDER_H
#define NOTIFICATION_PROVIDER_H

#include <Arduino.h>
#include <ArduinoJson.h>

class NotificationProvider {
public:
    virtual ~NotificationProvider() = default;

    virtual const char* getName() const = 0;

    virtual bool configure(JsonObject config) = 0;

    virtual bool isEnabled() const = 0;

    virtual bool send(const char* serviceName,
                      const char* message,
                      bool isDown) = 0;
};

#endif
