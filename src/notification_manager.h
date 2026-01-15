#ifndef NOTIFICATION_MANAGER_H
#define NOTIFICATION_MANAGER_H

#include <Arduino.h>
#include "providers/notification_provider.h"
#include "monitor.h"

static const size_t MAX_PROVIDERS = 10;

class NotificationManager {
public:
    void registerProvider(NotificationProvider* provider);
    bool configure(JsonObject notificationsConfig);
    void notify(const ServiceStatus& service);
    size_t getEnabledProviderCount();

private:
    NotificationProvider* _providers[MAX_PROVIDERS];
    size_t _providerCount = 0;

    String buildMessage(const ServiceStatus& service);
};

#endif
