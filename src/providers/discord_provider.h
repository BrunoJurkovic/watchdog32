#ifndef DISCORD_PROVIDER_H
#define DISCORD_PROVIDER_H

#include "notification_provider.h"

class DiscordProvider : public NotificationProvider {
public:
    const char* getName() const override { return "discord"; }
    bool configure(JsonObject config) override;
    bool isEnabled() const override { return _enabled; }
    bool send(const char* serviceName, const char* message, bool isDown) override;

private:
    bool _enabled = false;
    String _webhookUrl;
    String _username;
};

#endif
