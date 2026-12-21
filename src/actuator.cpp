#include "actuator.h"

void ActuatorController::begin(const AppConfig& cfg) {
    applyConfig(cfg);
}

void ActuatorController::applyConfig(const AppConfig& cfg) {
    _cfg = cfg;
    _busy = false;

    // Configure onboard LED
    if (_cfg.ledPin != 48 && _cfg.ledPin != 38) {
        pinMode(_cfg.ledPin, OUTPUT);
        digitalWrite(_cfg.ledPin, LOW);
    } else {
        neopixelWrite(_cfg.ledPin, 0, 0, 0);
    }

    // Configure relay pin safely in idle state
    pinMode(_cfg.relayPin, OUTPUT);
    digitalWrite(_cfg.relayPin, _cfg.relayActiveHigh ? LOW : HIGH);

    // Configure or detach servo (50Hz, 16-bit LEDC PWM)
    if (_cfg.actuatorMode == ACTUATOR_SERVO) {
        if (!_servoAttached) {
            ledcAttach(_cfg.servoPin, 50, 16);
            _servoAttached = true;
        }
        writeServoAngle(_cfg.servoRestAngle);
    } else if (_servoAttached) {
        ledcDetach(_cfg.servoPin);
        _servoAttached = false;
    }
}

void ActuatorController::triggerShortPress() {
    startPulse(_cfg.shortPressMs, false);
}

void ActuatorController::triggerLongPress() {
    startPulse(_cfg.longPressMs, true);
}

void ActuatorController::startPulse(uint16_t durationMs, bool isLong) {
    if (_busy) {
        return;
    }
    _busy = true;
    _pulseStartMs = millis();
    _pulseDurationMs = durationMs;
    setActiveState(isLong);
}

void ActuatorController::setActiveState(bool isLong) {
    // Always light onboard LED during press (cyan for short, red for long)
    if (_cfg.ledPin == 48 || _cfg.ledPin == 38) {
        if (isLong) {
            neopixelWrite(_cfg.ledPin, 120, 0, 0);
        } else {
            neopixelWrite(_cfg.ledPin, 0, 60, 120);
        }
    } else {
        digitalWrite(_cfg.ledPin, HIGH);
    }

    if (_cfg.actuatorMode == ACTUATOR_RELAY) {
        digitalWrite(_cfg.relayPin, _cfg.relayActiveHigh ? HIGH : LOW);
    } else {
        if (!_servoAttached) {
            ledcAttach(_cfg.servoPin, 50, 16);
            _servoAttached = true;
        }
        writeServoAngle(_cfg.servoPressAngle);
    }
}

void ActuatorController::setIdleState() {
    if (_cfg.ledPin == 48 || _cfg.ledPin == 38) {
        neopixelWrite(_cfg.ledPin, 0, 0, 0);
    } else {
        digitalWrite(_cfg.ledPin, LOW);
    }

    if (_cfg.actuatorMode == ACTUATOR_RELAY) {
        digitalWrite(_cfg.relayPin, _cfg.relayActiveHigh ? LOW : HIGH);
    } else if (_servoAttached) {
        writeServoAngle(_cfg.servoRestAngle);
    }
}

void ActuatorController::writeServoAngle(uint8_t angle) {
    uint8_t clamped = angle > 180 ? 180 : angle;
    // 50Hz (20ms period), 16-bit (65536): 0.5ms -> 1638, 2.5ms -> 8192
    uint32_t duty = map(clamped, 0, 180, 1638, 8192);
    ledcWrite(_cfg.servoPin, duty);
}

void ActuatorController::loop() {
    if (!_busy) {
        return;
    }
    if (millis() - _pulseStartMs >= _pulseDurationMs) {
        setIdleState();
        _busy = false;
    }
}
