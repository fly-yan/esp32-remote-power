#include <Arduino.h>
#include "config_mgr.h"
#include "actuator.h"
#include "net_monitor.h"
#include "mqtt_client.h"
#include "dingtalk_stream.h"
#include "matter_switch.h"
#include "web_ui.h"

AppConfig g_cfg;
ActuatorController g_actuator;
NetMonitor g_net;
MqttController g_mqtt;
DingTalkStream g_ding;
MatterController g_matter;
WebUiServer g_web;

void setup() {
    Serial.begin(115200);
    delay(300);
    Serial.println("\n=== ESP32 Remote Power Manager ===");

    ConfigManager::load(g_cfg);
    g_actuator.begin(g_cfg);
    g_net.begin(g_cfg);
    g_mqtt.begin(g_cfg);
    g_ding.begin(g_cfg);
    g_matter.begin(g_cfg);

    // Notify via Webhook & MQTT when PC online state changes
    g_net.setOnStateChange([](bool online, float latencyMs) {
        g_mqtt.publishState(online);
        g_matter.syncPcState(online);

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

    g_ding.setOnBotCommand([](const String& text, const String& sessionWebhook) {
        String lower = text;
        lower.toLowerCase();
        String reply;

        if (lower == "开机" || lower == "on" || lower == "press") {
            if (g_net.hasPingResult() && g_net.isPcOnline()) {
                reply = "ℹ️ " + g_cfg.pcName + " 当前已在线，无需重复开机";
            } else {
                g_actuator.triggerShortPress();
                reply = "⚡ 已触发短按开机 (" + String(g_cfg.shortPressMs) + "ms)";
            }
        } else if (lower == "关机" || lower == "off") {
            if (!g_net.hasPingResult() || g_net.isPcOnline()) {
                g_actuator.triggerShortPress();
                reply = "⚡ 已触发短按正常关机 (" + String(g_cfg.shortPressMs) + "ms)";
            } else {
                reply = "ℹ️ " + g_cfg.pcName + " 当前已离线";
            }
        } else if (lower == "强关" || lower == "强制关机" || lower == "force_off") {
            g_actuator.triggerLongPress();
            reply = "🛑 已触发长按强制关机 (" + String(g_cfg.longPressMs) + "ms)";
        } else if (lower == "状态" || lower == "status" || lower == "ping") {
            String pcState = g_cfg.pcIp.isEmpty() ? "未配置 IP" :
                             (!g_net.hasPingResult() ? "检测中" :
                             (g_net.isPcOnline() ? ("在线 (" + String(g_net.getLastLatencyMs(), 1) + " ms)") : "离线"));
            reply = "🖥️ " + g_cfg.pcName + " (" + g_cfg.pcIp + ")\n"
                    "• 状态: " + pcState + "\n"
                    "• ESP32 IP: " + g_net.getLocalIp() + "\n"
                    "• MQTT: " + String(g_cfg.mqttEnabled ? (g_mqtt.isConnected() ? "已连接" : "断开") : "未启用");
        } else {
            reply = "🤖 ESP32 远程开机指令：\n• 开机\n• 关机\n• 强关\n• 状态";
        }

        DingTalkStream::replySessionWebhook(sessionWebhook, reply);
    });

    g_matter.setOnPowerCommand([](bool wantOn) {
        if (wantOn) {
            if (!g_net.hasPingResult() || !g_net.isPcOnline()) {
                g_actuator.triggerShortPress();
            }
        } else {
            if (!g_net.hasPingResult() || g_net.isPcOnline()) {
                g_actuator.triggerShortPress();
            }
        }
    });

    g_web.begin(g_cfg, g_actuator, g_net, g_mqtt, g_ding, g_matter);
}

void loop() {
    g_actuator.loop();
    g_net.loop();
    g_mqtt.loop(g_net.isWifiConnected());
    g_ding.loop(g_net.isWifiConnected());
    g_matter.loop(g_net.isWifiConnected(), g_net.hasPingResult(), g_net.isPcOnline());
    g_web.loop();
}
