#ifndef MONITOR_H
#define MONITOR_H

#include <Arduino.h>
#include <ArduinoJson.h>

static const size_t MAX_SERVICES = 10;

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

    // Config
    uint32_t intervalMs;
    uint32_t timeoutMs;
    uint8_t failureThreshold;
    uint8_t successThreshold;
    String authToken;
    String expectedStatus;
};

class ServiceMonitor {
public:
    typedef void (*StateChangeCallback)(const ServiceStatus& service);

    bool begin(JsonArray servicesConfig);
    void setStateChangeCallback(StateChangeCallback cb);
    void checkAll();
    void checkService(size_t index);
    size_t getServiceCount();
    const ServiceStatus* getService(size_t index);

private:
    ServiceStatus _services[MAX_SERVICES];
    size_t _serviceCount = 0;
    StateChangeCallback _callback = nullptr;

    bool performCheck(ServiceStatus& service);
    bool checkHttpStatus(const String& response, const String& expectedStatus);
    void updateState(ServiceStatus& service, bool success);
};

#endif
