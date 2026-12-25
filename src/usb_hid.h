#pragma once
#include <Arduino.h>
#include "config_mgr.h"

#if defined(CONFIG_IDF_TARGET_ESP32S3) && defined(ARDUINO_USB_MODE) && (ARDUINO_USB_MODE == 0)
#define HAS_NATIVE_USB_HID 1
#include <USB.h>
#include <USBHIDKeyboard.h>
#include <USBHIDMouse.h>
#else
#define HAS_NATIVE_USB_HID 0
#endif

class UsbHidController {
public:
    void begin(const AppConfig& cfg);
    void applyConfig(const AppConfig& cfg);
    void loop();

    bool isSupported() const { return HAS_NATIVE_USB_HID == 1; }
    bool isJigglerEnabled() const { return _cfg.jigglerEnabled; }
    void setJigglerEnabled(bool enabled);

    void lockScreen();
    void showDesktop();
    void pressEnter();
    void pressSpace();
    void typeText(const String& text, bool withEnter);
    void mouseMove(int16_t dx, int16_t dy);
    void mouseClick(bool rightButton);
    void mouseScroll(int8_t wheel);
    void jiggleOnce();

private:
    AppConfig _cfg;
    bool _started = false;
    unsigned long _lastJiggleMs = 0;

#if HAS_NATIVE_USB_HID
    USBHIDKeyboard _keyboard;
    USBHIDMouse _mouse;
#endif
};
