/*******************************************************************************
 * button_handler.h
 *
 * Debounced button handler with short press and long press detection.
 * Uses polling (no ISR) for simplicity and reliability.
 ******************************************************************************/

#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include <Arduino.h>
#include <functional>

typedef std::function<void()> ButtonCallback;

class ButtonHandler {
public:
    ButtonHandler();

    // Initialize a button on the given pin (INPUT_PULLUP, active LOW)
    void begin(uint8_t pin);

    // Register callbacks
    void onShortPress(ButtonCallback cb);    // Released before LONG_PRESS_MS
    void onLongPress(ButtonCallback cb);     // Held for >= LONG_PRESS_MS

    // Call this in the loop at ~50–100 Hz
    void update();

    // Configuration
    void setLongPressMs(unsigned long ms);   // Default: 2000ms
    void setDebounceMs(unsigned long ms);    // Default: 50ms

    // State
    bool isPressed() const;

private:
    uint8_t  _pin;
    bool     _initialized;

    bool     _last_raw;           // Last raw digitalRead
    bool     _stable_state;       // Debounced stable state (true = pressed)
    bool     _was_pressed;        // For edge detection

    unsigned long _debounce_start;
    unsigned long _press_start;   // When the button was pressed down
    bool     _long_fired;         // Long press callback already fired?

    unsigned long _debounce_ms;
    unsigned long _long_press_ms;

    ButtonCallback _on_short_press;
    ButtonCallback _on_long_press;
};

#endif // BUTTON_HANDLER_H
