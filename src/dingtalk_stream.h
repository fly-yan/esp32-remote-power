#pragma once
#include <Arduino.h>
#include <WebSocketsClient.h>
#include <functional>
#include "config_mgr.h"

class DingTalkStream {
public:
    using BotCallback = std::function<void(const String& text, const String& sessionWebhook)>;

    void begin(const AppConfig& cfg);
    void applyConfig(const AppConfig& cfg);
    void loop(bool wifiConnected);

    bool isConnected() const { return _wsConnected; }
    void setOnBotCommand(BotCallback cb) { _onBotCommand = cb; }
    static bool replySessionWebhook(const String& sessionWebhook, const String& text);

private:
    bool openGateway();
    void handleWsEvent(WStype_t type, uint8_t* payload, size_t length);
    void handleTextFrame(const String& raw);
    void sendAck(const String& messageId, const String& dataJson);

    AppConfig _cfg;
    WebSocketsClient _ws;
    bool _wsActive = false;
    bool _wsConnected = false;
    unsigned long _lastRetryMs = 0;
    BotCallback _onBotCommand = nullptr;
};
