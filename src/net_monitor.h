#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <DNSServer.h>
#include <functional>
#include "config_mgr.h"

class NetMonitor {
public:
    using StateChangeCallback = std::function<void(bool online, float latencyMs)>;

    void begin(const AppConfig& cfg);
    void applyConfig(const AppConfig& cfg);
    void loop();

    bool isApMode() const { return _apMode; }
    bool isWifiConnected() const { return WiFi.status() == WL_CONNECTED; }
    String getLocalIp() const;
    bool isPcOnline() const { return _pcOnline; }
    float getLastLatencyMs() const { return _lastLatencyMs; }
    bool hasPingResult() const { return _hasPingResult; }

    void forcePingNow();
    bool sendWebhook(const String& title, const String& body);
    void setOnStateChange(StateChangeCallback cb) { _onStateChange = cb; }

private:
    void startApMode();
    void connectSta();
    void runPingCheck();

    AppConfig _cfg;
    DNSServer _dnsServer;
    bool _apMode = false;
    bool _mdnsStarted = false;
    unsigned long _lastWifiRetryMs = 0;
    unsigned long _lastPingMs = 0;

    bool _hasPingResult = false;
    bool _pcOnline = false;
    float _lastLatencyMs = -1.0f;
    StateChangeCallback _onStateChange = nullptr;
};
