#include "usb_hid.h"
#include <FS.h>

void UsbHidController::begin(const AppConfig& cfg) {
    _cfg = cfg;
    _lastJiggleMs = millis();

#if HAS_NATIVE_USB_HID
    if (!_started) {
        _keyboard.begin();
        _mouse.begin();
        USB.begin();
        _started = true;
        Serial.println("[USB-HID] Native USB Keyboard + Mouse started (use board USB/OTG port)");
    }
#else
    Serial.println("[USB-HID] Native USB HID not supported on this build target");
#endif
}

void UsbHidController::applyConfig(const AppConfig& cfg) {
    _cfg = cfg;
}

void UsbHidController::setJigglerEnabled(bool enabled) {
    _cfg.jigglerEnabled = enabled;
    _lastJiggleMs = millis();
}

void UsbHidController::lockScreen() {
#if HAS_NATIVE_USB_HID
    if (!_started) return;
    _keyboard.press(KEY_LEFT_GUI);
    _keyboard.press('l');
    delay(80);
    _keyboard.releaseAll();
#endif
}

void UsbHidController::showDesktop() {
#if HAS_NATIVE_USB_HID
    if (!_started) return;
    _keyboard.press(KEY_LEFT_GUI);
    _keyboard.press('d');
    delay(80);
    _keyboard.releaseAll();
#endif
}

void UsbHidController::pressEnter() {
#if HAS_NATIVE_USB_HID
    if (!_started) return;
    _keyboard.write(KEY_RETURN);
#endif
}

void UsbHidController::pressSpace() {
#if HAS_NATIVE_USB_HID
    if (!_started) return;
    _keyboard.write(' ');
#endif
}

void UsbHidController::typeText(const String& text, bool withEnter) {
#if HAS_NATIVE_USB_HID
    if (!_started) return;
    for (size_t i = 0; i < text.length(); i++) {
        _keyboard.write((uint8_t)text[i]);
        delay(12);
    }
    if (withEnter) {
        delay(30);
        _keyboard.write(KEY_RETURN);
    }
#else
    (void)text;
    (void)withEnter;
#endif
}

void UsbHidController::mouseMove(int16_t dx, int16_t dy) {
#if HAS_NATIVE_USB_HID
    if (!_started) return;
    while (dx != 0 || dy != 0) {
        int8_t stepX = (int8_t)constrain((int)dx, -127, 127);
        int8_t stepY = (int8_t)constrain((int)dy, -127, 127);
        _mouse.move(stepX, stepY, 0);
        dx -= stepX;
        dy -= stepY;
        if (dx != 0 || dy != 0) {
            delay(4);
        }
    }
#else
    (void)dx;
    (void)dy;
#endif
}

void UsbHidController::mouseClick(bool rightButton) {
#if HAS_NATIVE_USB_HID
    if (!_started) return;
    _mouse.click(rightButton ? MOUSE_RIGHT : MOUSE_LEFT);
#else
    (void)rightButton;
#endif
}

void UsbHidController::mouseScroll(int8_t wheel) {
#if HAS_NATIVE_USB_HID
    if (!_started) return;
    _mouse.move(0, 0, wheel);
#else
    (void)wheel;
#endif
}

void UsbHidController::jiggleOnce() {
#if HAS_NATIVE_USB_HID
    if (!_started) return;
    _mouse.move(2, 0, 0);
    delay(20);
    _mouse.move(-2, 0, 0);
#endif
}

void UsbHidController::loop() {
#if HAS_NATIVE_USB_HID
    if (!_started || !_cfg.jigglerEnabled) {
        return;
    }
    uint32_t intervalMs = (uint32_t)max<uint16_t>(5, _cfg.jigglerIntervalSec) * 1000UL;
    if (millis() - _lastJiggleMs >= intervalMs) {
        _lastJiggleMs = millis();
        jiggleOnce();
    }
#endif
}
