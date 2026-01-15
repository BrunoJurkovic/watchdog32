# Watchdog32

An open-source uptime monitoring service for ESP32-C3 microcontrollers.

## Features

- Monitor multiple HTTP/HTTPS endpoints
- Threshold-based state detection (debouncing)
- Multiple notification backends:
  - **ntfy** - Push notifications via ntfy.sh or self-hosted
  - **Discord** - Webhook notifications with embeds
  - **Telegram** - Bot messages with Markdown formatting
  - **WhatsApp** - Group/individual messages via Whapi.cloud
- JSON configuration stored on LittleFS filesystem
- Auto WiFi reconnection

## Hardware

- **Board**: ESP32-C3-DevKitC-02
- **Power**: USB (always-on)
- **Connectivity**: WiFi 2.4GHz

## Getting Started

### Prerequisites

- [PlatformIO](https://platformio.org/) (VSCode extension or CLI)

### Installation

1. Clone this repository
2. Copy `data/config.example.json` to `data/config.json` and edit with your settings
3. Build and upload firmware:
   ```bash
   pio run -t upload
   ```
4. Upload filesystem (config):
   ```bash
   pio run -t uploadfs
   ```
5. Open serial monitor to see logs:
   ```bash
   pio device monitor
   ```

## Configuration

Edit `data/config.json` before uploading to the device.

### WiFi

```json
"wifi": {
  "ssid": "YourNetworkName",
  "password": "YourPassword"
}
```

### Services

```json
"services": [
  {
    "name": "My API",
    "url": "https://api.example.com/health",
    "interval_sec": 60,
    "timeout_ms": 5000,
    "failure_threshold": 3,
    "success_threshold": 2,
    "auth_token": "Bearer secret123",
    "expected_status": "healthy"
  }
]
```

| Field | Default | Description |
|-------|---------|-------------|
| `name` | Required | Display name for notifications |
| `url` | Required | HTTP/HTTPS endpoint to monitor |
| `interval_sec` | 60 | Seconds between checks |
| `timeout_ms` | 5000 | Request timeout |
| `failure_threshold` | 3 | Failures before DOWN state |
| `success_threshold` | 2 | Successes before UP state |
| `auth_token` | null | Authorization header value |
| `expected_status` | null | Check JSON `status` field value |

### Notifications

#### ntfy

```json
"ntfy": {
  "enabled": true,
  "server": "https://ntfy.sh",
  "topic": "my-alerts",
  "priority_down": "5",
  "priority_up": "2"
}
```

#### Discord

```json
"discord": {
  "enabled": true,
  "webhook_url": "https://discord.com/api/webhooks/...",
  "username": "Watchdog32"
}
```

#### Telegram

```json
"telegram": {
  "enabled": true,
  "bot_token": "123456:ABC-DEF...",
  "chat_id": "123456789"
}
```

#### WhatsApp

Uses [Whapi.cloud](https://whapi.cloud) API. Free tier: 5 conversations/month.

```json
"whatsapp": {
  "enabled": true,
  "api_token": "your-whapi-api-token",
  "to": "120363xxxxx@g.us"
}
```

| Field | Description |
|-------|-------------|
| `api_token` | API token from Whapi.cloud dashboard |
| `to` | Recipient: `number@s.whatsapp.net` (individual) or `id@g.us` (group) |

## How It Works

1. Services are checked at their configured intervals
2. State changes use threshold-based debouncing:
   - A service must fail `failure_threshold` times consecutively to be marked DOWN
   - A service must succeed `success_threshold` times consecutively to be marked UP
3. Notifications are sent only on state transitions (UP→DOWN, DOWN→UP)
4. Recovery alerts can be disabled via `send_recovery_alerts` setting

## License

MIT
