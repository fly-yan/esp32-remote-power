#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <functional>
#include "config_mgr.h"

class MqttController {
public:
    using CommandCallback = std::function<void(const String& cmd)>;

    void begin(const AppConfig& cfg);
    void applyConfig(const AppConfig& cfg);
    void loop(bool wifiConnected);

    bool isConnected() { return _client.connected(); }
    void publishState(bool pcOnline);
    void setOnCommand(CommandCallback cb) { _onCommand = cb; }

private:
    void reconnect();
    void handleMessage(char* topic, byte* payload, unsigned int length);

    AppConfig _cfg;
    WiFiClient _wifiClient;
    PubSubClient _client{_wifiClient};
    unsigned long _lastReconnectMs = 0;
    CommandCallback _onCommand = nullptr;
};
