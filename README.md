<p align="center">
  <img src="docs/logo.png" alt="Watchdog32 Logo" width="200">
  <br>
  <em>When your server goes down at 3am, you'll know.</em>
</p>

<h1 align="center">Watchdog32</h1>

<p align="center">
  <strong>A tiny, always-on uptime monitor that fits in your palm.</strong>
  <br>
  Open-source service monitoring on ESP32-C3 microcontroller.
</p>

<p align="center">
  <a href="#features">Features</a> •
  <a href="#quick-start">Quick Start</a> •
  <a href="#configuration">Configuration</a> •
  <a href="#notification-providers">Notifications</a> •
  <a href="#contributing">Contributing</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-ESP32--C3-blue?style=flat-square" alt="Platform">
  <img src="https://img.shields.io/badge/framework-Arduino-teal?style=flat-square" alt="Framework">
  <img src="https://img.shields.io/badge/license-MIT-green?style=flat-square" alt="License">
  <img src="https://img.shields.io/badge/PRs-welcome-brightgreen?style=flat-square" alt="PRs Welcome">
</p>

---

## Why Watchdog32?

Most uptime monitors run in the cloud or on a server — but what monitors the monitor?

**Watchdog32** runs on a $10 microcontroller, completely independent from your infrastructure. It sips power, runs 24/7, and alerts you via push notification, WhatsApp, Discord, or Telegram when your services go down.

```
┌─────────────────────────────────────────────────────────────┐
│                                                             │
│   ESP32-C3          Your Services         Your Phone        │
│   ┌───────┐         ┌───────────┐         ┌─────────┐       │
│   │ ~~~~  │ ──GET── │  Server   │         │  Push   │       │
│   │ \__/  │ ──200── │  API      │ ──UP──► │  Notif  │       │
│   │  USB  │         │  Website  │         │         │       │
│   └───────┘         └───────────┘         └─────────┘       │
│       │                   │                    ▲            │
│       │                   ✗ DOWN               │            │
│       └────────────────────────────────────────┘            │
│                                                             │
└─────────────────────────────────────────────────────────────┘
```

## Features

- **Multi-endpoint monitoring** — Watch unlimited HTTP/HTTPS services
- **Smart alerting** — Threshold-based detection prevents false alarms
- **Multiple notification channels:**
  - [ntfy](https://ntfy.sh) — Free push notifications (iOS/Android)
  - [Discord](https://discord.com) — Webhook with rich embeds
  - [Telegram](https://telegram.org) — Bot messages
  - [WhatsApp](https://whapi.cloud) — Group & individual messages
- **Tiny footprint** — Runs on 320KB RAM, fits in your pocket
- **Always-on** — Plug into USB power and forget about it
- **Zero cloud dependency** — Your data stays local

## Hardware

| Component | Specification |
|-----------|---------------|
| Board | ESP32-C3-DevKitC-02 (~$10) |
| Power | USB 5V (any phone charger) |
| WiFi | 2.4GHz 802.11 b/g/n |
| Flash | 4MB |

## Quick Start

### Prerequisites

- [PlatformIO](https://platformio.org/) CLI or VSCode extension
- ESP32-C3-DevKitC-02 board
- USB-C cable

### Installation

```bash
# Clone the repository
git clone https://github.com/yourusername/watchdog32.git
cd watchdog32

# Copy and edit configuration
cp data/config.example.json data/config.json
nano data/config.json  # Add your WiFi & services

# Build and flash
pio run -t upload      # Upload firmware
pio run -t uploadfs    # Upload config

# Watch it work
pio device monitor
```

## Configuration

Configuration lives in `data/config.json`. See [`config.example.json`](data/config.example.json) for a complete template.

### WiFi

```json
{
  "wifi": {
    "ssid": "YourNetwork",
    "password": "YourPassword"
  }
}
```

> **Note:** ESP32-C3 only supports 2.4GHz WiFi networks.

### Services

```json
{
  "services": [
    {
      "name": "Production API",
      "url": "https://api.example.com/health",
      "interval_sec": 60,
      "timeout_ms": 5000,
      "failure_threshold": 3,
      "success_threshold": 2
    }
  ]
}
```

| Option | Default | Description |
|--------|---------|-------------|
| `name` | *required* | Display name in notifications |
| `url` | *required* | HTTP/HTTPS endpoint to monitor |
| `interval_sec` | `60` | Check interval in seconds |
| `timeout_ms` | `5000` | Request timeout |
| `failure_threshold` | `3` | Consecutive failures before DOWN |
| `success_threshold` | `2` | Consecutive successes before UP |
| `auth_token` | `null` | `Authorization` header value |
| `expected_status` | `null` | Expected JSON `status` field value |

### Settings

```json
{
  "settings": {
    "send_recovery_alerts": true,
    "startup_delay_sec": 5
  }
}
```

## Notification Providers

### ntfy (Recommended)

Free, open-source push notifications. Install the [ntfy app](https://ntfy.sh) and subscribe to your topic.

```json
{
  "ntfy": {
    "enabled": true,
    "server": "https://ntfy.sh",
    "topic": "my-watchdog-alerts",
    "priority_down": "5",
    "priority_up": "2"
  }
}
```

### Discord

Create a [webhook](https://support.discord.com/hc/en-us/articles/228383668-Intro-to-Webhooks) in your Discord server.

```json
{
  "discord": {
    "enabled": true,
    "webhook_url": "https://discord.com/api/webhooks/...",
    "username": "Watchdog32"
  }
}
```

### Telegram

Create a bot via [@BotFather](https://t.me/botfather) and get your chat ID.

```json
{
  "telegram": {
    "enabled": true,
    "bot_token": "123456:ABC-DEF...",
    "chat_id": "123456789"
  }
}
```

### WhatsApp

Uses [Whapi.cloud](https://whapi.cloud) API. Free tier includes 5 conversations/month.

```json
{
  "whatsapp": {
    "enabled": true,
    "api_token": "your-api-token",
    "to": "120363xxxxx@g.us"
  }
}
```

| Format | Example | Description |
|--------|---------|-------------|
| Individual | `1234567890@s.whatsapp.net` | Phone number with country code |
| Group | `120363xxxxx@g.us` | Group ID from Whapi dashboard |

## How It Works

```
Service Check Loop
──────────────────

    ┌─────────┐
    │  CHECK  │ ─── HTTP GET ───►  Service
    └────┬────┘                       │
         │                            │
    ┌────▼────┐                       │
    │ SUCCESS │ ◄── 2xx Response ─────┘
    └────┬────┘
         │
    ┌────▼─────────────────┐
    │ consecutiveSuccesses │
    │        >= 2?         │
    └────┬────────────┬────┘
         │ YES        │ NO
    ┌────▼────┐       │
    │ Mark UP │       │ (keep checking)
    │ + Alert │       │
    └─────────┘       │
```

1. **Threshold-based detection** — A service must fail 3 times consecutively to be marked DOWN (prevents flaky alerts)
2. **Recovery tracking** — Must succeed 2 times to be marked UP again
3. **State-change alerts** — Notifications only on transitions (UP→DOWN, DOWN→UP)

## Project Structure

```
watchdog32/
├── src/
│   ├── main.cpp              # Entry point
│   ├── config_manager.*      # JSON config from LittleFS
│   ├── wifi_manager.*        # WiFi connection handling
│   ├── monitor.*             # HTTP health checks
│   ├── notification_manager.*
│   └── providers/
│       ├── notification_provider.h  # Base interface
│       ├── ntfy_provider.*
│       ├── discord_provider.*
│       ├── telegram_provider.*
│       └── whatsapp_provider.*
├── data/
│   └── config.example.json   # Configuration template
├── docs/
│   └── adding_providers.md   # Guide for new providers
└── platformio.ini            # Build configuration
```

## Contributing

Contributions are welcome! See [`docs/adding_providers.md`](docs/adding_providers.md) for adding new notification backends.

1. Fork the repository
2. Create your feature branch (`git checkout -b feat/amazing-feature`)
3. Commit your changes (`git commit -m 'feat: Add amazing feature'`)
4. Push to the branch (`git push origin feat/amazing-feature`)
5. Open a Pull Request

## License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.

---

<p align="center">
  <sub>Built with coffee, claude, and worries about server downtime.</sub>
</p>
