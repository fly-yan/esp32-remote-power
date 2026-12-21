#include "mqtt_client.h"

void MqttController::begin(const AppConfig& cfg) {
    _cfg = cfg;
    _client.setCallback([this](char* topic, byte* payload, unsigned int length) {
        this->handleMessage(topic, payload, length);
    });
}

void MqttController::applyConfig(const AppConfig& cfg) {
    _cfg = cfg;
    if (_client.connected()) {
        _client.disconnect();
    }
    _lastReconnectMs = 0;
}

void MqttController::handleMessage(char* topic, byte* payload, unsigned int length) {
    String msg;
    msg.reserve(length + 1);
    for (unsigned int i = 0; i < length; i++) {
        msg += (char)payload[i];
    }
    msg.trim();
    msg.toLowerCase();

    Serial.printf("[MQTT] Rx [%s]: %s\n", topic, msg.c_str());

    if (_onCommand) {
        _onCommand(msg);
    }
}

void MqttController::reconnect() {
    if (!_cfg.mqttEnabled || _cfg.mqttHost.isEmpty() || _cfg.mqttTopicCmd.isEmpty()) {
        return;
    }

    _client.setServer(_cfg.mqttHost.c_str(), _cfg.mqttPort);

    // Bemfa uses Private Key as ClientID; standard brokers use clientId + user/pass
    String cid = _cfg.mqttClientId;
    if (cid.isEmpty()) {
        cid = _cfg.mqttUser.isEmpty()
            ? ("esp32-power-" + String((uint32_t)ESP.getEfuseMac(), HEX))
            : _cfg.mqttUser;
    }

    bool ok = false;
    if (!_cfg.mqttUser.isEmpty() && _cfg.mqttHost.indexOf("bemfa") == -1) {
        ok = _client.connect(cid.c_str(), _cfg.mqttUser.c_str(), _cfg.mqttPass.c_str());
    } else {
        ok = _client.connect(cid.c_str());
    }

    if (ok) {
        Serial.println("[MQTT] Connected!");
        _client.subscribe(_cfg.mqttTopicCmd.c_str());
        Serial.printf("[MQTT] Subscribed: %s\n", _cfg.mqttTopicCmd.c_str());
    } else {
        Serial.printf("[MQTT] Connect failed, rc=%d\n", _client.state());
    }
}

void MqttController::publishState(bool pcOnline) {
    if (!_cfg.mqttEnabled || !_client.connected()) {
        return;
    }
    String topic = _cfg.mqttTopicState.isEmpty() ? _cfg.mqttTopicCmd : _cfg.mqttTopicState;
    if (topic.isEmpty()) {
        return;
    }
    // Bemfa convention: "on" / "off"
    _client.publish(topic.c_str(), pcOnline ? "on" : "off");
}

void MqttController::loop(bool wifiConnected) {
    if (!_cfg.mqttEnabled || !wifiConnected) {
        return;
    }
    if (!_client.connected()) {
        if (millis() - _lastReconnectMs >= 5000) {
            _lastReconnectMs = millis();
            reconnect();
        }
        return;
    }
    _client.loop();
}
