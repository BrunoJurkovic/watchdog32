#ifndef WHATSAPP_PROVIDER_H
#define WHATSAPP_PROVIDER_H

#include "notification_provider.h"

class WhatsAppProvider : public NotificationProvider {
public:
    const char* getName() const override { return "whatsapp"; }
    bool configure(JsonObject config) override;
    bool isEnabled() const override { return _enabled; }
    bool send(const char* serviceName, const char* message, bool isDown) override;

private:
    bool _enabled = false;
    String _apiToken;
    String _to;

    String escapeJson(const String& text);
};

#endif
