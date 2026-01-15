# Watchdog32 Implementation Specification

## Project Overview

**Watchdog32** is an open-source uptime monitoring service that runs on an ESP32-C3 microcontroller. It polls HTTP/HTTPS endpoints, detects state changes (up/down), and sends notifications through pluggable backends.

### Target Hardware

- **Board**: ESP32-C3-DevKitC-02
- **Power**: Always-on USB power (no deep sleep considerations)
- **Connectivity**: WiFi 2.4GHz

### Core Requirements

1. Monitor multiple services via HTTP/HTTPS health checks
2. Support optional API authentication (Bearer tokens)
3. Detect state changes using threshold-based debouncing
4. Send notifications only on state transitions (UP→DOWN, DOWN→UP)
5. Store configuration in JSON file on LittleFS filesystem
6. Support multiple notification backends (all optional)

---

## Architecture Overview

```
┌─────────────────────────────────────────────────────────────┐
│                        ESP32-C3                             │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────────┐  │
│  │   WiFi      │  │   Config    │  │   Service Monitor   │  │
│  │   Manager   │  │   Manager   │  │   (State Machine)   │  │
│  └─────────────┘  └─────────────┘  └──────────┬──────────┘  │
│                                               │              │
│                                    ┌──────────▼──────────┐  │
│                                    │ Notification Manager│  │
│                                    └──────────┬──────────┘  │
│                                               │              │
│         ┌────────────┬────────────┬───────────┤              │
│         ▼            ▼            ▼           ▼              │
│    ┌────────┐  ┌──────────┐  ┌─────────┐  ┌────────┐        │
│    │  ntfy  │  │ Discord  │  │Telegram │  │ Future │        │
│    └────────┘  └──────────┘  └─────────┘  └────────┘        │
└─────────────────────────────────────────────────────────────┘
```

---

## Project Structure

```
watchdog32/
├── platformio.ini
├── README.md
├── LICENSE                         # MIT
├── src/
│   ├── main.cpp                    # Entry point, setup/loop
│   ├── wifi_manager.cpp            # WiFi connection handling
│   ├── wifi_manager.h
│   ├── config_manager.cpp          # LittleFS JSON config
│   ├── config_manager.h
│   ├── monitor.cpp                 # Health check + state machine
│   ├── monitor.h
│   ├── notification_manager.cpp    # Provider registry + dispatch
│   ├── notification_manager.h
│   └── providers/
│       ├── notification_provider.h # Abstract base class
│       ├── ntfy_provider.cpp
│       ├── ntfy_provider.h
│       ├── discord_provider.cpp
│       ├── discord_provider.h
│       ├── telegram_provider.cpp
│       └── telegram_provider.h
├── data/
│   └── config.json                 # Default configuration (uploaded to LittleFS)
└── docs/
    └── adding_providers.md         # Guide for contributors
```

---

## Configuration Schema

The configuration file lives at `/config.json` on the LittleFS filesystem.

```json
{
  "wifi": {
    "ssid": "YourNetworkName",
    "password": "YourPassword"
  },
  "services": [
    {
      "name": "Main API",
      "url": "https://api.example.com/health",
      "interval_sec": 60,
      "timeout_ms": 5000,
      "failure_threshold": 3,
      "success_threshold": 2,
      "auth_token": null,
      "expected_status": null
    },
    {
      "name": "Database",
      "url": "http://192.168.1.100:5432/health",
      "interval_sec": 30,
      "timeout_ms": 3000,
      "failure_threshold": 2,
      "success_threshold": 1,
      "auth_token": "Bearer secret123",
      "expected_status": "healthy"
    }
  ],
  "notifications": {
    "ntfy": {
      "enabled": true,
      "server": "https://ntfy.sh",
      "topic": "watchdog32-alerts",
      "priority_down": "5",
      "priority_up": "2"
    },
    "discord": {
      "enabled": false,
      "webhook_url": "",
      "username": "Watchdog32"
    },
    "telegram": {
      "enabled": false,
      "bot_token": "",
      "chat_id": ""
    }
  },
  "settings": {
    "check_interval_sec": 10,
    "send_recovery_alerts": true,
    "startup_delay_sec": 5
  }
}
```

### Configuration Field Reference

#### wifi

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| ssid | string | Yes | WiFi network name |
| password | string | Yes | WiFi password |

#### services[]

| Field | Type | Required | Default | Description |
|-------|------|----------|---------|-------------|
| name | string | Yes | - | Display name for notifications |
| url | string | Yes | - | HTTP/HTTPS endpoint to monitor |
| interval_sec | integer | No | 60 | Seconds between checks for this service |
| timeout_ms | integer | No | 5000 | Request timeout in milliseconds |
| failure_threshold | integer | No | 3 | Consecutive failures before DOWN state |
| success_threshold | integer | No | 2 | Consecutive successes before UP state |
| auth_token | string | No | null | Authorization header value (e.g., "Bearer xyz") |
| expected_status | string | No | null | If set, check JSON response for this status field value |

#### notifications.ntfy

| Field | Type | Required | Default | Description |
|-------|------|----------|---------|-------------|
| enabled | boolean | Yes | false | Enable/disable this provider |
| server | string | No | "https://ntfy.sh" | ntfy server URL |
| topic | string | Yes (if enabled) | - | Topic name to publish to |
| priority_down | string | No | "5" | Priority for DOWN alerts (1-5, 5=urgent) |
| priority_up | string | No | "2" | Priority for UP alerts |

#### notifications.discord

| Field | Type | Required | Default | Description |
|-------|------|----------|---------|-------------|
| enabled | boolean | Yes | false | Enable/disable this provider |
| webhook_url | string | Yes (if enabled) | - | Discord webhook URL |
| username | string | No | "Watchdog32" | Bot username shown in Discord |

#### notifications.telegram

| Field | Type | Required | Default | Description |
|-------|------|----------|---------|-------------|
| enabled | boolean | Yes | false | Enable/disable this provider |
| bot_token | string | Yes (if enabled) | - | Telegram bot token from BotFather |
| chat_id | string | Yes (if enabled) | - | Target chat/group ID |

#### settings

| Field | Type | Required | Default | Description |
|-------|------|----------|---------|-------------|
| check_interval_sec | integer | No | 10 | Main loop interval (services have individual intervals) |
| send_recovery_alerts | boolean | No | true | Send notifications when services recover |
| startup_delay_sec | integer | No | 5 | Delay before first check after boot |

---

## Component Specifications

### 1. WiFi Manager

**File**: `src/wifi_manager.cpp`, `src/wifi_manager.h`

**Responsibilities**:
- Connect to WiFi using credentials from config
- Handle reconnection on disconnect
- Provide connection status

**Public Interface**:

```cpp
class WiFiManager {
public:
    bool begin(const char* ssid, const char* password);
    bool isConnected();
    void maintain();  // Call in loop() to handle reconnection
    String getLocalIP();
};
```

**Behavior**:
- On `begin()`: Attempt connection with 30-second timeout
- On disconnect: Attempt reconnection every 10 seconds
- Serial logging for connection status changes

---

### 2. Config Manager

**File**: `src/config_manager.cpp`, `src/config_manager.h`

**Responsibilities**:
- Initialize LittleFS filesystem
- Load and parse JSON configuration
- Provide typed accessors for config values
- Handle missing/malformed config gracefully

**Public Interface**:

```cpp
class ConfigManager {
public:
    bool begin();                      // Initialize LittleFS
    bool load();                       // Load /config.json
    
    const char* getWifiSsid();
    const char* getWifiPassword();
    
    JsonArray getServices();           // Returns services array
    JsonObject getNotificationConfig(const char* provider);  // e.g., "ntfy"
    JsonObject getSettings();
    
    bool isValid();                    // True if config loaded successfully
};
```

**Error Handling**:
- If LittleFS fails to mount: Log error, return false from `begin()`
- If config.json missing: Log error, return false from `load()`
- If JSON parse fails: Log error with position, return false from `load()`

**Dependencies**:
- ArduinoJson v7
- LittleFS

---

### 3. Service Monitor

**File**: `src/monitor.cpp`, `src/monitor.h`

**Responsibilities**:
- Perform HTTP/HTTPS health checks
- Track service state with debouncing
- Trigger callbacks on state changes

**State Machine**:

```
                    ┌─────────┐
          ┌────────▶│ UNKNOWN │◀────────┐
          │         └────┬────┘         │
          │              │              │
          │         first check         │
          │              │              │
          │              ▼              │
          │    ┌─────────────────┐      │
          │    │ Check Passed?   │      │
          │    └────────┬────────┘      │
          │        Yes/  \No            │
          │          /    \             │
          │         ▼      ▼            │
     ┌────┴───┐              ┌─────────┴┐
     │   UP   │◀────────────▶│   DOWN   │
     └────────┘  (threshold)  └──────────┘
```

**State Transition Rules**:
- UNKNOWN → UP: `success_threshold` consecutive successful checks
- UNKNOWN → DOWN: `failure_threshold` consecutive failed checks
- UP → DOWN: `failure_threshold` consecutive failed checks
- DOWN → UP: `success_threshold` consecutive successful checks

**Health Check Logic**:

1. Create HTTP client (WiFiClient for HTTP, WiFiClientSecure for HTTPS)
2. For HTTPS: Use `setInsecure()` to skip certificate validation (internal services)
3. Set timeout from service config
4. Add Authorization header if `auth_token` is configured
5. Perform GET request
6. Success criteria:
   - HTTP status code 2xx (200-299)
   - If `expected_status` is configured: Parse JSON response and check `status` field matches

**Public Interface**:

```cpp
enum class ServiceState { UNKNOWN, UP, DOWN };

struct ServiceStatus {
    String name;
    String url;
    ServiceState state;
    ServiceState previousState;
    uint8_t consecutiveFailures;
    uint8_t consecutiveSuccesses;
    unsigned long lastCheckMs;
    int lastHttpCode;
    bool stateChanged;
};

class ServiceMonitor {
public:
    typedef void (*StateChangeCallback)(const ServiceStatus& service);
    
    bool begin(JsonArray servicesConfig);
    void setStateChangeCallback(StateChangeCallback cb);
    void checkAll();                    // Check services due for checking
    void checkService(size_t index);    // Force check specific service
    size_t getServiceCount();
    const ServiceStatus* getService(size_t index);
};
```

**Memory Constraints**:
- Maximum 10 services (configurable via `MAX_SERVICES` constant)
- HTTPS connections consume ~40KB during TLS handshake
- Process services sequentially, not in parallel

---

### 4. Notification Provider Interface

**File**: `src/providers/notification_provider.h`

**Abstract Base Class**:

```cpp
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
```

---

### 5. ntfy Provider

**File**: `src/providers/ntfy_provider.cpp`, `src/providers/ntfy_provider.h`

**API Endpoint**: `POST {server}/{topic}`

**Request Format**:
- Body: Plain text message
- Headers:
  - `Title`: "{serviceName} is DOWN" or "{serviceName} is UP"
  - `Priority`: "5" for DOWN, "2" for UP (configurable)
  - `Tags`: "rotating_light,skull" for DOWN, "white_check_mark" for UP

**Implementation Notes**:
- For self-hosted ntfy over HTTP: Use `WiFiClient`
- For ntfy.sh (HTTPS): Use `WiFiClientSecure` with `setInsecure()`
- No JSON required - body is plain text

**Example Request**:
```
POST https://ntfy.sh/watchdog32-alerts
Title: Main API is DOWN
Priority: 5
Tags: rotating_light,skull

Service "Main API" is unreachable. Last HTTP status: 0 (timeout)
```

---

### 6. Discord Provider

**File**: `src/providers/discord_provider.cpp`, `src/providers/discord_provider.h`

**API Endpoint**: `POST {webhook_url}`

**Request Format**:
- Content-Type: `application/json`
- Body:
```json
{
  "username": "Watchdog32",
  "embeds": [{
    "title": "🔴 Main API is DOWN",
    "description": "Service \"Main API\" is unreachable. Last HTTP status: 0 (timeout)",
    "color": 15158332
  }]
}
```

**Color Codes**:
- DOWN: 15158332 (red: #E74C3C)
- UP: 3066993 (green: #2ECC71)

**Implementation Notes**:
- Always uses HTTPS (Discord webhooks are HTTPS only)
- Use `WiFiClientSecure` with `setInsecure()`

---

### 7. Telegram Provider

**File**: `src/providers/telegram_provider.cpp`, `src/providers/telegram_provider.h`

**API Endpoint**: `POST https://api.telegram.org/bot{token}/sendMessage`

**Request Format**:
- Content-Type: `application/json`
- Body:
```json
{
  "chat_id": "123456789",
  "text": "🔴 *Main API is DOWN*\nService \"Main API\" is unreachable. Last HTTP status: 0 (timeout)",
  "parse_mode": "Markdown"
}
```

**Implementation Notes**:
- Always HTTPS
- Use `WiFiClientSecure` with `setInsecure()`
- Escape special Markdown characters in message: `_`, `*`, `[`, `]`, `(`, `)`, `~`, `` ` ``, `>`, `#`, `+`, `-`, `=`, `|`, `{`, `}`, `.`, `!`

---

### 8. Notification Manager

**File**: `src/notification_manager.cpp`, `src/notification_manager.h`

**Responsibilities**:
- Register available providers
- Configure providers from config
- Dispatch notifications to all enabled providers

**Public Interface**:

```cpp
class NotificationManager {
public:
    void registerProvider(NotificationProvider* provider);
    bool configure(JsonObject notificationsConfig);
    void notify(const ServiceStatus& service);
    size_t getEnabledProviderCount();
};
```

**Notification Dispatch**:
- On state change callback from ServiceMonitor:
  - If transitioning to DOWN: Always notify
  - If transitioning to UP: Only notify if `settings.send_recovery_alerts` is true
- Iterate through all registered providers
- For each enabled provider: Call `send()`, log success/failure

---

### 9. Main Entry Point

**File**: `src/main.cpp`

**Setup Sequence**:

1. Initialize Serial (115200 baud)
2. Initialize ConfigManager
3. Load configuration
4. Initialize WiFiManager with credentials from config
5. Wait for WiFi connection
6. Initialize ServiceMonitor with services from config
7. Create and register notification providers
8. Configure NotificationManager with notification settings
9. Set state change callback to notification dispatch
10. Wait `startup_delay_sec` before first checks
11. Log startup complete with service count and enabled providers

**Loop Sequence**:

1. `wifiManager.maintain()` - Handle reconnection if needed
2. If WiFi connected:
   - `serviceMonitor.checkAll()` - Check services due for checking
3. Small delay (100ms) to prevent tight loop

---

## PlatformIO Configuration

**File**: `platformio.ini`

```ini
[env:esp32c3]
platform = espressif32
board = esp32-c3-devkitc-02
framework = arduino
board_build.filesystem = littlefs
monitor_speed = 115200

build_flags = 
    -DARDUINO_USB_CDC_ON_BOOT=1
    -DCORE_DEBUG_LEVEL=3

lib_deps = 
    bblanchon/ArduinoJson@^7.0.0
```

**Filesystem Upload**: `pio run -t uploadfs`

---

## Implementation Priorities

### Phase 1: Core Infrastructure
1. Config Manager (LittleFS + JSON parsing)
2. WiFi Manager (connection + reconnection)
3. Basic main.cpp skeleton with serial logging

### Phase 2: Monitoring
4. Service Monitor (HTTP checks only first)
5. State machine with thresholds
6. Add HTTPS support
7. Add auth token support
8. Add expected_status JSON checking

### Phase 3: Notifications
9. Notification Provider interface
10. ntfy provider (simplest, test first)
11. Notification Manager
12. Discord provider
13. Telegram provider

### Phase 4: Polish
14. Error handling and edge cases
15. Serial logging throughout
16. README documentation
17. Example configurations

---

## Testing Checklist

### Config Manager
- [ ] Loads valid config.json
- [ ] Handles missing config.json gracefully
- [ ] Handles malformed JSON gracefully
- [ ] Returns correct values for all config fields

### WiFi Manager
- [ ] Connects to valid network
- [ ] Handles incorrect password
- [ ] Reconnects after disconnect

### Service Monitor
- [ ] HTTP check succeeds for reachable endpoint
- [ ] HTTP check fails for unreachable endpoint
- [ ] HTTPS check works with self-signed certs
- [ ] Auth token sent correctly
- [ ] expected_status JSON parsing works
- [ ] State transitions respect thresholds
- [ ] Callback fires on state change only

### Notification Providers
- [ ] ntfy: Sends to ntfy.sh successfully
- [ ] ntfy: Sends to self-hosted server successfully
- [ ] Discord: Webhook delivers message
- [ ] Telegram: Bot sends to chat
- [ ] All: Handle network errors gracefully
- [ ] All: Respect enabled flag

### Integration
- [ ] Full startup sequence completes
- [ ] Services checked at correct intervals
- [ ] Notifications sent on DOWN transition
- [ ] Notifications sent on UP transition (if configured)
- [ ] Survives WiFi dropout and reconnection

---

## Future Enhancements (Out of Scope for Initial Implementation)

- WhatsApp via TextMeBot API (simple HTTP, no bridge needed)
- Web UI for configuration
- mDNS discovery
- OTA firmware updates
- Prometheus metrics endpoint
- Multiple WiFi network fallback
- MQTT notification provider
- Pushover provider
- Slack provider
