#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "config_mgr.h"
#include "actuator.h"
#include "net_monitor.h"
#include "mqtt_client.h"
#include "dingtalk_stream.h"
#include "usb_hid.h"

class WebUiServer {
public:
    void begin(AppConfig& cfg, ActuatorController& actuator, NetMonitor& net, MqttController& mqtt, DingTalkStream& ding, UsbHidController& hid);
    void loop();

private:
    void handleRoot();
    void handleStatus();
    void handlePower();
    void handleGetConfig();
    void handleSaveConfig();
    void handleScanWifi();
    void handleTestWebhook();
    void handleHidAction();
    void handleHidType();
    void handleMcpPost();
    void handleMcpOptions();
    void handleNotFound();

    WebServer _server{80};
    AppConfig* _cfg = nullptr;
    ActuatorController* _actuator = nullptr;
    NetMonitor* _net = nullptr;
    MqttController* _mqtt = nullptr;
    DingTalkStream* _ding = nullptr;
    UsbHidController* _hid = nullptr;
};
