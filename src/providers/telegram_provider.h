#ifndef TELEGRAM_PROVIDER_H
#define TELEGRAM_PROVIDER_H

#include "notification_provider.h"

class TelegramProvider : public NotificationProvider {
public:
    const char* getName() const override { return "telegram"; }
    bool configure(JsonObject config) override;
    bool isEnabled() const override { return _enabled; }
    bool send(const char* serviceName, const char* message, bool isDown) override;

private:
    bool _enabled = false;
    String _botToken;
    String _chatId;

    String escapeMarkdown(const String& text);
};

#endif
