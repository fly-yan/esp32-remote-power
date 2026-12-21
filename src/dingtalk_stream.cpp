#include "dingtalk_stream.h"
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

void DingTalkStream::begin(const AppConfig& cfg) {
    _cfg = cfg;
    _ws.onEvent([this](WStype_t type, uint8_t* payload, size_t length) {
        this->handleWsEvent(type, payload, length);
    });
    _ws.setReconnectInterval(2000);
}

void DingTalkStream::applyConfig(const AppConfig& cfg) {
    bool changed = (cfg.dingEnabled != _cfg.dingEnabled) ||
                   (cfg.dingClientId != _cfg.dingClientId) ||
                   (cfg.dingClientSecret != _cfg.dingClientSecret);
    _cfg = cfg;
    if (changed) {
        if (_wsActive || _wsConnected) {
            _ws.disconnect();
        }
        _wsActive = false;
        _wsConnected = false;
        _lastRetryMs = 0;
    }
}

bool DingTalkStream::openGateway() {
    if (_cfg.dingClientId.isEmpty() || _cfg.dingClientSecret.isEmpty()) {
        return false;
    }

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    if (!http.begin(client, "https://api.dingtalk.com/v1.0/gateway/connections/open")) {
        return false;
    }
    http.addHeader("Content-Type", "application/json");

    JsonDocument reqDoc;
    reqDoc["clientId"] = _cfg.dingClientId;
    reqDoc["clientSecret"] = _cfg.dingClientSecret;
    JsonArray subs = reqDoc["subscriptions"].to<JsonArray>();
    JsonObject sub = subs.add<JsonObject>();
    sub["type"] = "CALLBACK";
    sub["topic"] = "/v1.0/im/bot/messages/get";
    reqDoc["ua"] = "esp32-remote-power/1.0";

    String reqBody;
    serializeJson(reqDoc, reqBody);

    int code = http.POST(reqBody);
    String resp = http.getString();
    http.end();

    if (code != 200) {
        Serial.printf("[DingTalk] Open gateway failed HTTP %d: %s\n", code, resp.c_str());
        return false;
    }

    JsonDocument respDoc;
    if (deserializeJson(respDoc, resp)) {
        Serial.println("[DingTalk] Invalid gateway JSON");
        return false;
    }

    String endpoint = respDoc["endpoint"] | "";
    String ticket = respDoc["ticket"] | "";
    if (endpoint.isEmpty() || ticket.isEmpty()) {
        Serial.println("[DingTalk] Missing endpoint or ticket");
        return false;
    }

    // Parse wss://host/path
    String host = endpoint;
    if (host.startsWith("wss://")) host.remove(0, 6);
    else if (host.startsWith("ws://")) host.remove(0, 5);

    int slashIdx = host.indexOf('/');
    String path = "/";
    if (slashIdx >= 0) {
        path = host.substring(slashIdx);
        host = host.substring(0, slashIdx);
    }
    uint16_t port = 443;
    int colonIdx = host.indexOf(':');
    if (colonIdx >= 0) {
        port = (uint16_t)host.substring(colonIdx + 1).toInt();
        if (port == 0) port = 443;
        host = host.substring(0, colonIdx);
    }
    path += (path.indexOf('?') >= 0 ? "&ticket=" : "?ticket=") + ticket;

    Serial.printf("[DingTalk] Connecting WSS host=%s port=%u\n", host.c_str(), port);
    _ws.beginSSL(host.c_str(), port, path.c_str(), nullptr, "");
    _wsActive = true;
    return true;
}

void DingTalkStream::handleWsEvent(WStype_t type, uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED:
            _wsConnected = true;
            Serial.println("[DingTalk] Stream WSS connected!");
            break;
        case WStype_DISCONNECTED:
            _wsConnected = false;
            _wsActive = false;
            Serial.println("[DingTalk] Stream WSS disconnected");
            break;
        case WStype_TEXT:
            if (payload && length > 0) {
                String msg((const char*)payload, length);
                handleTextFrame(msg);
            }
            break;
        case WStype_ERROR:
            Serial.printf("[DingTalk] WS Error: %s\n", (payload && length > 0) ? (const char*)payload : "");
            break;
        default:
            break;
    }
}

void DingTalkStream::sendAck(const String& messageId, const String& dataJson) {
    JsonDocument doc;
    doc["code"] = 200;
    doc["headers"]["contentType"] = "application/json";
    doc["headers"]["messageId"] = messageId;
    doc["message"] = "OK";
    doc["data"] = dataJson;

    String out;
    serializeJson(doc, out);
    _ws.sendTXT(out);
}

void DingTalkStream::handleTextFrame(const String& raw) {
    JsonDocument doc;
    if (deserializeJson(doc, raw)) {
        return;
    }

    String frameType = doc["type"] | "";
    String topic = doc["headers"]["topic"] | "";
    String msgId = doc["headers"]["messageId"] | "";
    String dataStr = doc["data"] | "{}";

    if (frameType == "SYSTEM") {
        if (topic == "ping") {
            sendAck(msgId, dataStr);
        } else if (topic == "disconnect") {
            _ws.disconnect();
            _wsConnected = false;
            _wsActive = false;
        }
        return;
    }

    if (frameType == "CALLBACK" && topic == "/v1.0/im/bot/messages/get") {
        sendAck(msgId, "{\"status\":\"SUCCESS\",\"message\":\"success\"}");

        JsonDocument dataDoc;
        if (deserializeJson(dataDoc, dataStr)) {
            return;
        }
        String text = dataDoc["text"]["content"] | "";
        text.trim();
        String sessionWebhook = dataDoc["sessionWebhook"] | "";
        Serial.printf("[DingTalk] Bot Rx: %s\n", text.c_str());

        if (_onBotCommand && !text.isEmpty()) {
            _onBotCommand(text, sessionWebhook);
        }
    }
}

bool DingTalkStream::replySessionWebhook(const String& sessionWebhook, const String& text) {
    if (sessionWebhook.isEmpty()) {
        return false;
    }
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    if (!http.begin(client, sessionWebhook)) {
        return false;
    }
    http.addHeader("Content-Type", "application/json; charset=utf-8");

    JsonDocument doc;
    doc["msgtype"] = "text";
    doc["text"]["content"] = text;
    String body;
    serializeJson(doc, body);

    int code = http.POST(body);
    http.end();
    return (code >= 200 && code < 300);
}

void DingTalkStream::loop(bool wifiConnected) {
    if (!_cfg.dingEnabled || !wifiConnected) {
        if (_wsActive || _wsConnected) {
            _ws.disconnect();
            _wsActive = false;
            _wsConnected = false;
        }
        return;
    }

    if (_wsActive) {
        _ws.loop();
        return;
    }

    if (_lastRetryMs == 0 || millis() - _lastRetryMs >= 10000) {
        _lastRetryMs = millis();
        openGateway();
    }
}
