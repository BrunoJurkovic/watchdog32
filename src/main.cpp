#include <Arduino.h>
#include "config_manager.h"
#include "wifi_manager.h"
#include "monitor.h"
#include "notification_manager.h"
#include "providers/ntfy_provider.h"
#include "providers/discord_provider.h"
#include "providers/telegram_provider.h"
#include "providers/whatsapp_provider.h"

ConfigManager configManager;
WiFiManager wifiManager;
ServiceMonitor serviceMonitor;
NotificationManager notificationManager;

NtfyProvider ntfyProvider;
DiscordProvider discordProvider;
TelegramProvider telegramProvider;
WhatsAppProvider whatsappProvider;

bool sendRecoveryAlerts = true;

void onStateChange(const ServiceStatus& service) {
    if (service.state == ServiceState::DOWN) {
        // Always notify when service goes down
        notificationManager.notify(service);
    } else if (service.state == ServiceState::UP &&
               service.previousState == ServiceState::DOWN &&
               sendRecoveryAlerts) {
        // Only notify recovery if it was previously DOWN (not on initial boot)
        notificationManager.notify(service);
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("=================================");
    Serial.println("   Watchdog32 Starting Up...");
    Serial.println("=================================");

    // Initialize config
    if (!configManager.begin()) {
        Serial.println("[Main] Failed to initialize filesystem. Halting.");
        while (true) { delay(1000); }
    }

    if (!configManager.load()) {
        Serial.println("[Main] Failed to load configuration. Halting.");
        while (true) { delay(1000); }
    }

    // Connect to WiFi
    if (!wifiManager.begin(configManager.getWifiSsid(), configManager.getWifiPassword())) {
        Serial.println("[Main] Failed to connect to WiFi. Halting.");
        while (true) { delay(1000); }
    }

    // Initialize service monitor
    if (!serviceMonitor.begin(configManager.getServices())) {
        Serial.println("[Main] Failed to initialize service monitor. Halting.");
        while (true) { delay(1000); }
    }
    serviceMonitor.setStateChangeCallback(onStateChange);

    // Register notification providers
    notificationManager.registerProvider(&ntfyProvider);
    notificationManager.registerProvider(&discordProvider);
    notificationManager.registerProvider(&telegramProvider);
    notificationManager.registerProvider(&whatsappProvider);

    // Configure notification providers
    JsonObject notifications = configManager.getNotificationConfig("ntfy");
    if (!notifications.isNull()) {
        ntfyProvider.configure(notifications);
    }
    notifications = configManager.getNotificationConfig("discord");
    if (!notifications.isNull()) {
        discordProvider.configure(notifications);
    }
    notifications = configManager.getNotificationConfig("telegram");
    if (!notifications.isNull()) {
        telegramProvider.configure(notifications);
    }
    notifications = configManager.getNotificationConfig("whatsapp");
    if (!notifications.isNull()) {
        whatsappProvider.configure(notifications);
    }

    // Load settings
    JsonObject settings = configManager.getSettings();
    sendRecoveryAlerts = settings["send_recovery_alerts"] | true;
    int startupDelay = settings["startup_delay_sec"] | 5;

    Serial.println();
    Serial.print("[Main] Monitoring ");
    Serial.print(serviceMonitor.getServiceCount());
    Serial.println(" service(s)");
    Serial.print("[Main] Enabled notification providers: ");
    Serial.println(notificationManager.getEnabledProviderCount());
    Serial.print("[Main] Waiting ");
    Serial.print(startupDelay);
    Serial.println(" seconds before first check...");

    delay(startupDelay * 1000);

    Serial.println("[Main] Startup complete. Beginning monitoring.");
    Serial.println("=================================");
    Serial.println();
}

void loop() {
    wifiManager.maintain();

    if (wifiManager.isConnected()) {
        serviceMonitor.checkAll();
    }

    delay(100);
}
