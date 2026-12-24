#include "matter_switch.h"

void MatterController::begin(const AppConfig& cfg) {
    _cfg = cfg;
}

void MatterController::applyConfig(const AppConfig& cfg) {
    _cfg = cfg;
}

bool MatterController::isSupported() const {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    return true;
#else
    return false;
#endif
}

void MatterController::startMatterIfNeeded() {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    if (_started || !_cfg.matterEnabled) {
        return;
    }
    if (_startAttempted && millis() - _lastStartAttemptMs < kStartRetryMs) {
        return;
    }
    _startAttempted = true;
    _lastStartAttemptMs = millis();

    if (!_endpointCreated) {
        if (!_plugin.begin(_hasPendingState ? _pendingOnline : false)) {
            Serial.println("[Matter] Failed to create On/Off endpoint, will retry.");
            return;
        }
        _plugin.onChange([this](bool state) -> bool {
            if (_syncingState) {
                return true;
            }
            // Runs in the Matter/CHIP task: only record the command; loop() executes it.
            _cmdState = state;
            _cmdReceived = true;
            return true;
        });
        _endpointCreated = true;
    }

    Matter.begin();
    if (!Matter.isStackStarted()) {
        Serial.println("[Matter] Matter.begin() failed, will retry.");
        return;
    }

    _started = true;
    Serial.println("[Matter] Native Matter On/Off Plugin started.");
    if (!Matter.isDeviceCommissioned()) {
        Serial.printf("[Matter] Manual pairing code: %s\n", Matter.getManualPairingCode().c_str());
        Serial.printf("[Matter] Onboarding QR URL: %s\n", Matter.getOnboardingQRCodeUrl().c_str());
    }
#endif
}

void MatterController::syncPcState(bool online) {
    _hasPendingState = true;
    _pendingOnline = online;
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    if (!_started || !Matter.isStackStarted() || !Matter.isDeviceCommissioned()) {
        return;
    }
    if (_plugin.getOnOff() != online) {
        _syncingState = true;
        _plugin.setOnOff(online);
        _syncingState = false;
        Serial.printf("[Matter] Synced PC state -> %s\n", online ? "ON" : "OFF");
    }
#endif
}

void MatterController::loop(bool wifiConnected, bool hasPingResult, bool pcOnline) {
    if (!wifiConnected) {
        return;
    }

    if (!_started) {
        if (!_cfg.matterEnabled) {
            return;
        }
        // Keep the latest known PC state so a newly started endpoint boots with the right value.
        if (hasPingResult) {
            _hasPendingState = true;
            _pendingOnline = pcOnline;
        }
        startMatterIfNeeded();
    }

#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    if (!_started) {
        return;
    }

    if (!Matter.isDeviceCommissioned()) {
        // Wait until paired; syncPcState() keeps the pending state up to date meanwhile.
        _initialSyncDone = false;
        _awaitingPcState = false;
        return;
    }

    // First loop after boot / pairing with a valid ping result: align the switch with the real PC state.
    // (NetMonitor intentionally skips the state-change callback on the very first ping.)
    if (!_initialSyncDone && hasPingResult) {
        _initialSyncDone = true;
        syncPcState(pcOnline);
    }

    // Execute commands received from the Matter/CHIP task in the main loop (safe for GPIO access).
    if (_cmdReceived) {
        bool wantOn = _cmdState;
        _cmdReceived = false;
        Serial.printf("[Matter] Switch command: %s\n", wantOn ? "ON" : "OFF");
        if (_onPowerCommand) {
            _onPowerCommand(wantOn);
        }
        _awaitingPcState = hasPingResult;
        _expectedOnline = wantOn;
        _commandStartMs = millis();
    }

    // If the PC never reaches the requested state (e.g. the press had no effect), roll the
    // switch back after a timeout so it does not stay out of sync with the PC forever.
    if (_awaitingPcState) {
        if (!hasPingResult) {
            _awaitingPcState = false;
        } else if (pcOnline == _expectedOnline) {
            _awaitingPcState = false;
        } else if (millis() - _commandStartMs >= kCommandConfirmTimeoutMs) {
            _awaitingPcState = false;
            Serial.println("[Matter] PC state did not follow the command, resyncing switch.");
            syncPcState(pcOnline);
        }
    }
#endif
}

bool MatterController::isCommissioned() const {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    return _started && Matter.isStackStarted() && Matter.isDeviceCommissioned();
#else
    return false;
#endif
}

String MatterController::getManualPairingCode() const {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    if (!_started || !Matter.isStackStarted()) {
        return "";
    }
    return Matter.getManualPairingCode();
#else
    return "";
#endif
}

String MatterController::getOnboardingQrUrl() const {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    if (!_started || !Matter.isStackStarted()) {
        return "";
    }
    return Matter.getOnboardingQRCodeUrl();
#else
    return "";
#endif
}

bool MatterController::decommission() {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    if (!_started || !Matter.isStackStarted()) {
        return false;
    }
    Serial.println("[Matter] Decommissioning device...");
    Matter.decommission();
    return true;
#else
    return false;
#endif
}
