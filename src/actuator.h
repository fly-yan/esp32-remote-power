#pragma once
#include <Arduino.h>
#include "config_mgr.h"

class ActuatorController {
public:
    void begin(const AppConfig& cfg);
    void applyConfig(const AppConfig& cfg);
    void triggerShortPress();
    void triggerLongPress();
    void loop();
    bool isBusy() const { return _busy; }

private:
    void startPulse(uint16_t durationMs, bool isLong);
    void setIdleState();
    void setActiveState(bool isLong);
    void writeServoAngle(uint8_t angle);

    AppConfig _cfg;
    bool _servoAttached = false;
    bool _busy = false;
    unsigned long _pulseStartMs = 0;
    uint16_t _pulseDurationMs = 0;
};
