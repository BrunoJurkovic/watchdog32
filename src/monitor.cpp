#include <Arduino.h>
#include "monitor.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>

bool ServiceMonitor::begin(JsonArray servicesConfig) {
    _serviceCount = 0;

    for (JsonObject svc : servicesConfig) {
        if (_serviceCount >= MAX_SERVICES) {
            Serial.println("[Monitor] Warning: Maximum service limit reached");
            break;
        }

        ServiceStatus& status = _services[_serviceCount];
        status.name = svc["name"] | "Unnamed";
        status.url = svc["url"] | "";
        status.state = ServiceState::UNKNOWN;
        status.previousState = ServiceState::UNKNOWN;
        status.consecutiveFailures = 0;
        status.consecutiveSuccesses = 0;
        status.lastCheckMs = 0;
        status.lastHttpCode = 0;
        status.stateChanged = false;

        status.intervalMs = (svc["interval_sec"] | 60) * 1000;
        status.timeoutMs = svc["timeout_ms"] | 5000;
        status.failureThreshold = svc["failure_threshold"] | 3;
        status.successThreshold = svc["success_threshold"] | 2;
        status.authToken = svc["auth_token"] | "";
        status.expectedStatus = svc["expected_status"] | "";

        if (status.url.length() == 0) {
            Serial.print("[Monitor] Skipping service with no URL: ");
            Serial.println(status.name);
            continue;
        }

        Serial.print("[Monitor] Loaded service: ");
        Serial.print(status.name);
        Serial.print(" -> ");
        Serial.println(status.url);

        _serviceCount++;
    }

    Serial.print("[Monitor] Initialized with ");
    Serial.print(_serviceCount);
    Serial.println(" service(s)");

    return _serviceCount > 0;
}

void ServiceMonitor::setStateChangeCallback(StateChangeCallback cb) {
    _callback = cb;
}

void ServiceMonitor::checkAll() {
    unsigned long now = millis();

    for (size_t i = 0; i < _serviceCount; i++) {
        ServiceStatus& svc = _services[i];

        // Check if it's time to check this service
        if (svc.lastCheckMs == 0 || (now - svc.lastCheckMs >= svc.intervalMs)) {
            checkService(i);
        }
    }
}

void ServiceMonitor::checkService(size_t index) {
    if (index >= _serviceCount) return;

    ServiceStatus& svc = _services[index];
    svc.lastCheckMs = millis();
    svc.stateChanged = false;

    Serial.print("[Monitor] Checking: ");
    Serial.println(svc.name);

    bool success = performCheck(svc);
    updateState(svc, success);

    if (svc.stateChanged && _callback) {
        _callback(svc);
    }
}

bool ServiceMonitor::performCheck(ServiceStatus& service) {
    HTTPClient http;
    WiFiClient* client = nullptr;
    WiFiClientSecure* secureClient = nullptr;

    bool isHttps = service.url.startsWith("https://");

    if (isHttps) {
        secureClient = new WiFiClientSecure();
        secureClient->setInsecure();  // Skip cert validation for internal services
        client = secureClient;
    } else {
        client = new WiFiClient();
    }

    http.setTimeout(service.timeoutMs);

    if (!http.begin(*client, service.url)) {
        Serial.println("[Monitor] Failed to begin HTTP connection");
        delete client;
        service.lastHttpCode = 0;
        return false;
    }

    // Add auth header if configured
    if (service.authToken.length() > 0) {
        http.addHeader("Authorization", service.authToken);
    }

    int httpCode = http.GET();
    service.lastHttpCode = httpCode;

    bool success = false;

    if (httpCode >= 200 && httpCode < 300) {
        // Check expected status if configured
        if (service.expectedStatus.length() > 0) {
            String response = http.getString();
            success = checkHttpStatus(response, service.expectedStatus);
        } else {
            success = true;
        }
    }

    Serial.print("[Monitor] ");
    Serial.print(service.name);
    Serial.print(" HTTP ");
    Serial.print(httpCode);
    Serial.print(" -> ");
    Serial.println(success ? "OK" : "FAIL");

    http.end();
    delete client;

    return success;
}

bool ServiceMonitor::checkHttpStatus(const String& response, const String& expectedStatus) {
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, response);

    if (error) {
        Serial.print("[Monitor] JSON parse error: ");
        Serial.println(error.c_str());
        return false;
    }

    const char* status = doc["status"];
    if (status && String(status) == expectedStatus) {
        return true;
    }

    Serial.print("[Monitor] Expected status '");
    Serial.print(expectedStatus);
    Serial.print("' but got '");
    Serial.print(status ? status : "null");
    Serial.println("'");

    return false;
}

void ServiceMonitor::updateState(ServiceStatus& service, bool success) {
    service.previousState = service.state;

    if (success) {
        service.consecutiveFailures = 0;
        service.consecutiveSuccesses++;

        if (service.state != ServiceState::UP &&
            service.consecutiveSuccesses >= service.successThreshold) {
            service.state = ServiceState::UP;
            service.stateChanged = true;
            Serial.print("[Monitor] ");
            Serial.print(service.name);
            Serial.println(" -> UP");
        }
    } else {
        service.consecutiveSuccesses = 0;
        service.consecutiveFailures++;

        if (service.state != ServiceState::DOWN &&
            service.consecutiveFailures >= service.failureThreshold) {
            service.state = ServiceState::DOWN;
            service.stateChanged = true;
            Serial.print("[Monitor] ");
            Serial.print(service.name);
            Serial.println(" -> DOWN");
        }
    }
}

size_t ServiceMonitor::getServiceCount() {
    return _serviceCount;
}

const ServiceStatus* ServiceMonitor::getService(size_t index) {
    if (index >= _serviceCount) return nullptr;
    return &_services[index];
}
