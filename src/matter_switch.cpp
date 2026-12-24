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

    _plugin.begin(_hasPendingState ? _pendingOnline : false);
    _plugin.onChange([this](bool state) -> bool {
        if (_syncingState) {
            return true;
        }
        Serial.printf("[Matter] Switch command: %s\n", state ? "ON" : "OFF");
        if (_onPowerCommand) {
            _onPowerCommand(state);
        }
        return true;
    });

    Matter.begin();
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
    if (!_started || !Matter.isDeviceCommissioned()) {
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

void MatterController::loop(bool wifiConnected) {
    if (!wifiConnected || !_cfg.matterEnabled) {
        return;
    }
    startMatterIfNeeded();
}

bool MatterController::isCommissioned() const {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    return _started && Matter.isDeviceCommissioned();
#else
    return false;
#endif
}

String MatterController::getManualPairingCode() const {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    if (!_started) {
        return "";
    }
    return Matter.getManualPairingCode();
#else
    return "";
#endif
}

String MatterController::getOnboardingQrUrl() const {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    if (!_started) {
        return "";
    }
    return Matter.getOnboardingQRCodeUrl();
#else
    return "";
#endif
}

bool MatterController::decommission() {
#if defined(CONFIG_IDF_TARGET_ESP32C6) || defined(ENABLE_MATTER)
    if (!_started) {
        return false;
    }
    Serial.println("[Matter] Decommissioning device...");
    Matter.decommission();
    return true;
#else
    return false;
#endif
}
