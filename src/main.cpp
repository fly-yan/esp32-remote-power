#include <Arduino.h>
#include "config_mgr.h"
#include "actuator.h"
#include "net_monitor.h"
#include "mqtt_client.h"
#include "web_ui.h"

AppConfig g_cfg;
ActuatorController g_actuator;
NetMonitor g_net;
MqttController g_mqtt;
WebUiServer g_web;

void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println("\n=== ESP32 Remote Power Manager ===");

    ConfigManager::load(g_cfg);
    g_actuator.begin(g_cfg);
    g_net.begin(g_cfg);
    g_mqtt.begin(g_cfg);

    // Notify via Webhook & MQTT when PC online state changes
    g_net.setOnStateChange([](bool online, float latencyMs) {
        g_mqtt.publishState(online);

        if (g_cfg.webhookEnabled && !g_cfg.webhookUrl.isEmpty()) {
            String title = g_cfg.pcName + (online ? " 已上线" : " 已离线");
            String body = online
                ? ("设备已开机上线 (Ping: " + String(latencyMs, 1) + " ms)")
                : "设备已关机或网络断开";
            g_net.sendWebhook(title, body);
        }
    });

    // Handle remote MQTT commands ("on", "press", "off", "force_off")
    g_mqtt.setOnCommand([](const String& cmd) {
        if (cmd == "on" || cmd == "press" || cmd == "1" || cmd == "power") {
            g_actuator.triggerShortPress();
        } else if (cmd == "force_off" || cmd == "long") {
            g_actuator.triggerLongPress();
        } else if (cmd == "off" || cmd == "0") {
            // Short press triggers graceful shutdown if PC is currently online
            if (!g_net.hasPingResult() || g_net.isPcOnline()) {
                g_actuator.triggerShortPress();
            }
        }
    });

    g_web.begin(g_cfg, g_actuator, g_net, g_mqtt);
}

void loop() {
    g_actuator.loop();
    g_net.loop();
    g_mqtt.loop(g_net.isWifiConnected());
    g_web.loop();
}
