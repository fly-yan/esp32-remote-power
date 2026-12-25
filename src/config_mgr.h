#pragma once
#include <Arduino.h>

enum ActuatorMode : uint8_t {
    ACTUATOR_RELAY = 0,
    ACTUATOR_SERVO = 1
};

enum WebhookType : uint8_t {
    WEBHOOK_CUSTOM_JSON = 0, // Works with Feishu / WeCom / DingTalk / custom JSON
    WEBHOOK_BARK        = 1  // GET/POST https://api.day.app/<key>/<title>/<body>
};

struct AppConfig {
    // Wi-Fi & mDNS
    String wifiSsid;
    String wifiPass;
    String mdnsName;

    // Target PC Monitor
    String pcName;
    String pcIp;
    uint16_t pingIntervalSec;

    // Actuator & Pins
    uint8_t actuatorMode;
    uint8_t relayPin;
    bool relayActiveHigh;
    uint16_t shortPressMs;
    uint16_t longPressMs;
    uint8_t servoPin;
    uint8_t servoRestAngle;
    uint8_t servoPressAngle;
    uint8_t ledPin;

    // MQTT (Bemfa / EMQX / Mosquitto)
    bool mqttEnabled;
    String mqttHost;
    uint16_t mqttPort;
    String mqttUser;
    String mqttPass;
    String mqttClientId;
    String mqttTopicCmd;
    String mqttTopicState;

    // Webhook
    bool webhookEnabled;
    uint8_t webhookType;
    String webhookUrl;

    // DingTalk Stream
    bool dingEnabled;
    String dingClientId;
    String dingClientSecret;

    // USB HID Mouse Jiggler
    bool jigglerEnabled;
    uint16_t jigglerIntervalSec;
};

class ConfigManager {
public:
    static void load(AppConfig& cfg);
    static void save(const AppConfig& cfg);
    static void resetDefaults(AppConfig& cfg);
};
