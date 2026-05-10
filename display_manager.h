/*******************************************************************************
 * display_manager.h
 *
 * Multi-screen OLED display manager for the Study Buddy.
 * Manages 3 rotatable screens:
 *   Screen 0: Main / Status
 *   Screen 1: Pomodoro Timer
 *   Screen 2: Environment
 * Supports auto-rotation and forced screen overrides (alerts).
 ******************************************************************************/

#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "pomodoro_timer.h"
#include "weight_sensor.h"
#include "environment_sensor.h"

// Screen IDs
enum ScreenID {
    SCREEN_MAIN        = 0,
    SCREEN_POMODORO    = 1,
    SCREEN_ENVIRONMENT = 2,
    SCREEN_COUNT       = 3,

    // Overlay (drawn on top of any screen)
    SCREEN_ALERT       = 99
};

class DisplayManager {
public:
    DisplayManager();

    // Initialize with a reference to the display and data sources
    void begin(Adafruit_SSD1306* display);

    // Set data source pointers (must be set before calling draw)
    void setPomodoro(PomodoroTimer* pomo);
    void setWeight(WeightSensor* weight);
    void setEnvironment(EnvironmentSensor* env);

    // Switch to a specific screen
    void setScreen(ScreenID screen);

    // Cycle to the next screen
    void nextScreen();

    // Show/hide the phone removal alert overlay
    void showAlert(const char* message);
    void hideAlert();

    // Main draw call — call this at ~5 Hz from the display task
    void draw();

    // Enable/disable auto-rotation (default: enabled, 10s interval)
    void setAutoRotate(bool enabled, unsigned long interval_ms = 10000);

    // Get the current screen
    ScreenID getCurrentScreen() const;

private:
    void _drawMain();
    void _drawPomodoro();
    void _drawEnvironment();
    void _drawAlertOverlay();

    // Helper: draw the phone status bar at the bottom of any screen
    void _drawPhoneStatus(int y);

    Adafruit_SSD1306*  _display;
    PomodoroTimer*     _pomo;
    WeightSensor*      _weight;
    EnvironmentSensor* _env;

    static const uint8_t ALERT_MSG_MAX = 21;  // max chars at text size 1 (128px / 6px)

    ScreenID       _current_screen;
    bool           _alert_active;
    char           _alert_message[ALERT_MSG_MAX + 1];
    bool           _alert_blink;         // Toggle for blinking effect
    unsigned long  _alert_blink_time;

    bool           _auto_rotate;
    unsigned long  _auto_rotate_interval;
    unsigned long  _last_rotate_time;
};

#endif // DISPLAY_MANAGER_H
