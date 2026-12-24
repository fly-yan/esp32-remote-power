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
    // pcOnline / hasPingResult come from NetMonitor. They are used to align the
    // Matter On/Off state with the real PC state and to confirm sent commands.
    void loop(bool wifiConnected, bool hasPingResult, bool pcOnline);

    bool isSupported() const;
    bool isStarted() const { return _started; }
    bool isCommissioned() const;
    String getManualPairingCode() const;
    String getOnboardingQrUrl() const;
    bool decommission();

private:
    void startMatterIfNeeded();

    static constexpr uint32_t kStartRetryMs = 5000;
    static constexpr uint32_t kCommandConfirmTimeoutMs = 90000;

    AppConfig _cfg;
    PowerCommandCallback _onPowerCommand;
    bool _started = false;
    bool _endpointCreated = false;
    bool _startAttempted = false;
    unsigned long _lastStartAttemptMs = 0;
    bool _syncingState = false;
    bool _hasPendingState = false;
    bool _pendingOnline = false;
    bool _initialSyncDone = false;
    bool _awaitingPcState = false;
    bool _expectedOnline = false;
    unsigned long _commandStartMs = 0;

    // Written by the Matter/CHIP task in onChange(), consumed by loop() in the main task.
    volatile bool _cmdReceived = false;
    volatile bool _cmdState = false;

#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    MatterOnOffPlugin _plugin;
#endif
};
