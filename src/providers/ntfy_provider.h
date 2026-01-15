#ifndef NTFY_PROVIDER_H
#define NTFY_PROVIDER_H

#include "notification_provider.h"

class NtfyProvider : public NotificationProvider {
public:
    const char* getName() const override { return "ntfy"; }
    bool configure(JsonObject config) override;
    bool isEnabled() const override { return _enabled; }
    bool send(const char* serviceName, const char* message, bool isDown) override;

private:
    bool _enabled = false;
    String _server;
    String _topic;
    String _priorityDown;
    String _priorityUp;
};

#endif
