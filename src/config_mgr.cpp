#include "config_mgr.h"
#include <Preferences.h>

static const char* NVS_NAMESPACE = "esp32_wol";

void ConfigManager::resetDefaults(AppConfig& cfg) {
    cfg.wifiSsid = "";
    cfg.wifiPass = "";
    cfg.mdnsName = "wol";

    cfg.pcName = "My Desktop";
    cfg.pcIp = "";
    cfg.pingIntervalSec = 15;

    cfg.actuatorMode = ACTUATOR_RELAY;
    cfg.relayActiveHigh = true;
    cfg.shortPressMs = 500;
    cfg.longPressMs = 5000;
    cfg.servoRestAngle = 0;
    cfg.servoPressAngle = 45;
#ifdef CONFIG_IDF_TARGET_ESP32C6
    // ESP32-C6: GPIO 12/13 are native USB D-/D+, GPIO 4/5/8/9/15 are strapping pins
    // Use safe GPIO 2 (relay) & GPIO 3 (servo); onboard RGB LED is GPIO 8
    cfg.relayPin = 2;
    cfg.servoPin = 3;
    cfg.ledPin = 8;
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
    cfg.relayPin = 4;
    cfg.servoPin = 13;
    cfg.ledPin = 48;
#else
    cfg.relayPin = 4;
    cfg.servoPin = 13;
    cfg.ledPin = 2;
#endif

    cfg.mqttEnabled = false;
    cfg.mqttHost = "bemfa.com";
    cfg.mqttPort = 9501;
    cfg.mqttUser = "";
    cfg.mqttPass = "";
    cfg.mqttClientId = "";
    cfg.mqttTopicCmd = "pc002";
    cfg.mqttTopicState = "";

    cfg.webhookEnabled = false;
    cfg.webhookType = WEBHOOK_CUSTOM_JSON;
    cfg.webhookUrl = "";

    cfg.dingEnabled = false;
    cfg.dingClientId = "";
    cfg.dingClientSecret = "";

#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    cfg.matterEnabled = true;
#else
    cfg.matterEnabled = false;
#endif
}

void ConfigManager::load(AppConfig& cfg) {
    resetDefaults(cfg);
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, true)) {
        return;
    }

    cfg.wifiSsid = prefs.getString("wifiSsid", cfg.wifiSsid);
    cfg.wifiPass = prefs.getString("wifiPass", cfg.wifiPass);
    cfg.mdnsName = prefs.getString("mdnsName", cfg.mdnsName);

    cfg.pcName = prefs.getString("pcName", cfg.pcName);
    cfg.pcIp = prefs.getString("pcIp", cfg.pcIp);
    cfg.pingIntervalSec = prefs.getUShort("pingInt", cfg.pingIntervalSec);

    cfg.actuatorMode = prefs.getUChar("actMode", cfg.actuatorMode);
    cfg.relayPin = prefs.getUChar("relayPin", cfg.relayPin);
    cfg.relayActiveHigh = prefs.getBool("relayHigh", cfg.relayActiveHigh);
    cfg.shortPressMs = prefs.getUShort("shortMs", cfg.shortPressMs);
    cfg.longPressMs = prefs.getUShort("longMs", cfg.longPressMs);
    cfg.servoPin = prefs.getUChar("servoPin", cfg.servoPin);
    cfg.servoRestAngle = prefs.getUChar("srvRest", cfg.servoRestAngle);
    cfg.servoPressAngle = prefs.getUChar("srvPress", cfg.servoPressAngle);
    cfg.ledPin = prefs.getUChar("ledPin", cfg.ledPin);

    cfg.mqttEnabled = prefs.getBool("mqttEn", cfg.mqttEnabled);
    cfg.mqttHost = prefs.getString("mqttHost", cfg.mqttHost);
    cfg.mqttPort = prefs.getUShort("mqttPort", cfg.mqttPort);
    cfg.mqttUser = prefs.getString("mqttUser", cfg.mqttUser);
    cfg.mqttPass = prefs.getString("mqttPass", cfg.mqttPass);
    cfg.mqttClientId = prefs.getString("mqttCid", cfg.mqttClientId);
    cfg.mqttTopicCmd = prefs.getString("mqttTopC", cfg.mqttTopicCmd);
    cfg.mqttTopicState = prefs.getString("mqttTopS", cfg.mqttTopicState);

    cfg.webhookEnabled = prefs.getBool("whEn", cfg.webhookEnabled);
    cfg.webhookType = prefs.getUChar("whType", cfg.webhookType);
    cfg.webhookUrl = prefs.getString("whUrl", cfg.webhookUrl);

    cfg.dingEnabled = prefs.getBool("dingEn", cfg.dingEnabled);
    cfg.dingClientId = prefs.getString("dingId", cfg.dingClientId);
    cfg.dingClientSecret = prefs.getString("dingSec", cfg.dingClientSecret);

    cfg.matterEnabled = prefs.getBool("matterEn", cfg.matterEnabled);

    prefs.end();
}

void ConfigManager::save(const AppConfig& cfg) {
    Preferences prefs;
    if (!prefs.begin(NVS_NAMESPACE, false)) {
        return;
    }

    prefs.putString("wifiSsid", cfg.wifiSsid);
    prefs.putString("wifiPass", cfg.wifiPass);
    prefs.putString("mdnsName", cfg.mdnsName);

    prefs.putString("pcName", cfg.pcName);
    prefs.putString("pcIp", cfg.pcIp);
    prefs.putUShort("pingInt", cfg.pingIntervalSec);

    prefs.putUChar("actMode", cfg.actuatorMode);
    prefs.putUChar("relayPin", cfg.relayPin);
    prefs.putBool("relayHigh", cfg.relayActiveHigh);
    prefs.putUShort("shortMs", cfg.shortPressMs);
    prefs.putUShort("longMs", cfg.longPressMs);
    prefs.putUChar("servoPin", cfg.servoPin);
    prefs.putUChar("srvRest", cfg.servoRestAngle);
    prefs.putUChar("srvPress", cfg.servoPressAngle);
    prefs.putUChar("ledPin", cfg.ledPin);

    prefs.putBool("mqttEn", cfg.mqttEnabled);
    prefs.putString("mqttHost", cfg.mqttHost);
    prefs.putUShort("mqttPort", cfg.mqttPort);
    prefs.putString("mqttUser", cfg.mqttUser);
    prefs.putString("mqttPass", cfg.mqttPass);
    prefs.putString("mqttCid", cfg.mqttClientId);
    prefs.putString("mqttTopC", cfg.mqttTopicCmd);
    prefs.putString("mqttTopS", cfg.mqttTopicState);

    prefs.putBool("whEn", cfg.webhookEnabled);
    prefs.putUChar("whType", cfg.webhookType);
    prefs.putString("whUrl", cfg.webhookUrl);

    prefs.putBool("dingEn", cfg.dingEnabled);
    prefs.putString("dingId", cfg.dingClientId);
    prefs.putString("dingSec", cfg.dingClientSecret);

    prefs.putBool("matterEn", cfg.matterEnabled);

    prefs.end();
}
