#pragma once
#include <Arduino.h>
#include <functional>
#include "config_mgr.h"

#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
#include <Matter.h>
#endif

class MatterController {
public:
    using PowerCommandCallback = std::function<void(bool wantOn)>;

    void begin(const AppConfig& cfg);
    void applyConfig(const AppConfig& cfg);
    void setOnPowerCommand(PowerCommandCallback cb) { _onPowerCommand = cb; }
    void syncPcState(bool online);
    void loop(bool wifiConnected);

    bool isSupported() const;
    bool isStarted() const { return _started; }
    bool isCommissioned() const;
    String getManualPairingCode() const;
    String getOnboardingQrUrl() const;
    bool decommission();

private:
    void startMatterIfNeeded();

    AppConfig _cfg;
    PowerCommandCallback _onPowerCommand;
    bool _started = false;
    bool _syncingState = false;
    bool _hasPendingState = false;
    bool _pendingOnline = false;

#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    MatterOnOffPlugin _plugin;
#endif
};
