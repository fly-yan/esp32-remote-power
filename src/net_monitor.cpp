#include "net_monitor.h"
#include <ESPmDNS.h>
#include <ESP32Ping.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

static const byte DNS_PORT = 53;

void NetMonitor::begin(const AppConfig& cfg) {
    _cfg = cfg;
    if (_cfg.wifiSsid.isEmpty()) {
        startApMode();
    } else {
        connectSta();
    }
}

void NetMonitor::applyConfig(const AppConfig& cfg) {
    bool wifiChanged = (cfg.wifiSsid != _cfg.wifiSsid) || (cfg.wifiPass != _cfg.wifiPass);
    _cfg = cfg;
    if (wifiChanged) {
        if (_cfg.wifiSsid.isEmpty()) {
            startApMode();
        } else {
            connectSta();
        }
    }
}

void NetMonitor::startApMode() {
    _apMode = true;
    _mdnsStarted = false;
    WiFi.disconnect(true);
    WiFi.mode(WIFI_AP);
    WiFi.softAP("ESP32-Power-Setup");
    delay(100);
    _dnsServer.start(DNS_PORT, "*", WiFi.softAPIP());
    Serial.print("[Net] AP Mode started. IP: ");
    Serial.println(WiFi.softAPIP());
}

void NetMonitor::connectSta() {
    _apMode = false;
    _dnsServer.stop();
    WiFi.mode(WIFI_STA);
    WiFi.begin(_cfg.wifiSsid.c_str(), _cfg.wifiPass.c_str());

    Serial.print("[Net] Connecting to Wi-Fi: ");
    Serial.println(_cfg.wifiSsid);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
        delay(250);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("[Net] Connected! IP: ");
        Serial.println(WiFi.localIP());
        String host = _cfg.mdnsName.isEmpty() ? "wol" : _cfg.mdnsName;
        if (MDNS.begin(host.c_str())) {
            MDNS.addService("http", "tcp", 80);
            _mdnsStarted = true;
            Serial.printf("[Net] mDNS started: http://%s.local\n", host.c_str());
        }
        _lastPingMs = 0; // trigger immediate ping
    } else {
        Serial.println("[Net] Wi-Fi connect failed, falling back to AP mode.");
        startApMode();
    }
}

String NetMonitor::getLocalIp() const {
    if (_apMode) {
        return WiFi.softAPIP().toString();
    }
    return WiFi.localIP().toString();
}

void NetMonitor::forcePingNow() {
    _lastPingMs = 0;
}

void NetMonitor::runPingCheck() {
    if (_apMode || WiFi.status() != WL_CONNECTED || _cfg.pcIp.isEmpty()) {
        return;
    }

    IPAddress target;
    if (!target.fromString(_cfg.pcIp)) {
        return;
    }

    bool ok = Ping.ping(target, 1);
    float lat = ok ? Ping.averageTime() : -1.0f;

    bool changed = (!_hasPingResult) || (ok != _pcOnline);
    bool firstRun = !_hasPingResult;
    _hasPingResult = true;
    _pcOnline = ok;
    _lastLatencyMs = lat;

    // Notify on state transitions (skip initial boot notification to avoid noise)
    if (changed && !firstRun && _onStateChange) {
        _onStateChange(_pcOnline, _lastLatencyMs);
    }
}

bool NetMonitor::sendWebhook(const String& title, const String& body) {
    if (_apMode || WiFi.status() != WL_CONNECTED || _cfg.webhookUrl.isEmpty()) {
        return false;
    }

    HTTPClient http;
    WiFiClientSecure secureClient;
    WiFiClient plainClient;

    bool isHttps = _cfg.webhookUrl.startsWith("https://");
    bool began = false;
    if (isHttps) {
        secureClient.setInsecure();
        began = http.begin(secureClient, _cfg.webhookUrl);
    } else {
        began = http.begin(plainClient, _cfg.webhookUrl);
    }
    if (!began) {
        return false;
    }

    http.addHeader("Content-Type", "application/json; charset=utf-8");

    JsonDocument doc;
    if (_cfg.webhookType == WEBHOOK_BARK) {
        doc["title"] = title;
        doc["body"] = body;
    } else {
        String fullText = title + "\n" + body;
        // Compatible with Feishu, WeCom, DingTalk, and generic JSON
        doc["msg_type"] = "text";
        doc["content"]["text"] = fullText;
        doc["msgtype"] = "text";
        doc["text"]["content"] = fullText;
        doc["title"] = title;
        doc["message"] = body;
    }

    String payload;
    serializeJson(doc, payload);
    int code = http.POST(payload);
    http.end();

    Serial.printf("[Webhook] POST %d\n", code);
    return (code >= 200 && code < 300);
}

void NetMonitor::loop() {
    if (_apMode) {
        _dnsServer.processNextRequest();
        return;
    }

    // Reconnect STA if dropped
    if (WiFi.status() != WL_CONNECTED) {
        if (millis() - _lastWifiRetryMs >= 10000) {
            _lastWifiRetryMs = millis();
            Serial.println("[Net] Reconnecting Wi-Fi...");
            WiFi.reconnect();
        }
        return;
    }

    // Periodic Ping
    uint32_t intervalMs = (uint32_t)max<uint16_t>(5, _cfg.pingIntervalSec) * 1000UL;
    if (_lastPingMs == 0 || (millis() - _lastPingMs >= intervalMs)) {
        _lastPingMs = millis();
        runPingCheck();
    }
}
