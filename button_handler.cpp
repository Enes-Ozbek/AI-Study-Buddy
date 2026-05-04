/*******************************************************************************
 * button_handler.cpp
 *
 * Debounced button handler with short/long press detection.
 ******************************************************************************/

#include "button_handler.h"

ButtonHandler::ButtonHandler()
    : _pin(0)
    , _initialized(false)
    , _last_raw(false)
    , _stable_state(false)
    , _was_pressed(false)
    , _debounce_start(0)
    , _press_start(0)
    , _long_fired(false)
    , _debounce_ms(50)
    , _long_press_ms(2000)
    , _on_short_press(nullptr)
    , _on_long_press(nullptr)
{
}

void ButtonHandler::begin(uint8_t pin) {
    _pin = pin;
    pinMode(_pin, INPUT_PULLUP);

    // Read initial state
    _last_raw = !digitalRead(_pin);  // Invert: HIGH=released, LOW=pressed
    _stable_state = _last_raw;
    _was_pressed = false;
    _long_fired = false;
    _initialized = true;
}

void ButtonHandler::onShortPress(ButtonCallback cb) { _on_short_press = cb; }
void ButtonHandler::onLongPress(ButtonCallback cb)   { _on_long_press = cb; }

void ButtonHandler::update() {
    if (!_initialized) return;

    // Read current state (active LOW → invert)
    bool current_raw = !digitalRead(_pin);

    // Debounce: if raw state changed, reset debounce timer
    if (current_raw != _last_raw) {
        _debounce_start = millis();
        _last_raw = current_raw;
    }

    // Only accept new state after debounce period
    if ((millis() - _debounce_start) >= _debounce_ms) {
        bool new_state = _last_raw;

        // Detect press edge (not pressed → pressed)
        if (new_state && !_stable_state) {
            _press_start = millis();
            _long_fired = false;
        }

        // Detect release edge (pressed → not pressed)
        if (!new_state && _stable_state) {
            if (!_long_fired) {
                // Was a short press (released before long threshold)
                if (_on_short_press) {
                    _on_short_press();
                }
            }
            // If long was already fired, we just ignore the release
        }

        // While held: check for long press threshold
        if (new_state && !_long_fired) {
            if ((millis() - _press_start) >= _long_press_ms) {
                _long_fired = true;
                if (_on_long_press) {
                    _on_long_press();
                }
            }
        }

        _stable_state = new_state;
    }
}

void ButtonHandler::setLongPressMs(unsigned long ms) { _long_press_ms = ms; }
void ButtonHandler::setDebounceMs(unsigned long ms)   { _debounce_ms = ms; }
bool ButtonHandler::isPressed() const                 { return _stable_state; }
