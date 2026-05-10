/*******************************************************************************
 * weight_sensor.h
 *
 * Phone detection via HX711 load cell.
 * Continuously monitors weight and detects phone placement/removal transitions.
 ******************************************************************************/

#ifndef WEIGHT_SENSOR_H
#define WEIGHT_SENSOR_H

#include <Arduino.h>
#include <HX711.h>
#include <Preferences.h>

// Phone detection states
enum PhoneState {
    PHONE_ABSENT,        // No phone on the pad
    PHONE_PRESENT,       // Phone is on the pad
    PHONE_JUST_PLACED,   // Transition: absent → present (single-fire event)
    PHONE_JUST_REMOVED   // Transition: present → absent (single-fire event)
};

class WeightSensor {
public:
    WeightSensor();

    // Initialize the HX711 on specified pins. Returns true if sensor responds.
    bool begin(uint8_t dt_pin, uint8_t sck_pin);

    // Calibrate the scale factor using a known weight (grams).
    // Place the known weight on the cell, then call this.
    void calibrate(float known_weight_grams);

    // Set the weight thresholds for phone detection (grams).
    // Default: 80g low, 350g high — covers most smartphones (130–240g).
    void setThresholds(float low_grams, float high_grams);

    // Call this in the main loop at ~10 Hz.
    // Returns the current phone state, including transition events.
    PhoneState update();

    // Getters
    float    getCurrentWeight() const;
    bool     isPhonePresent() const;
    bool     isSensorReady() const;

    // Re-tare (zero out) the scale — call when pad is empty
    void     tare();

private:
    HX711        _scale;
    Preferences  _prefs;
    bool         _ready;

    float    _current_weight;       // Latest weight reading (grams)
    float    _threshold_low;        // Below this = no phone
    float    _threshold_high;       // Above this but within range = phone
    bool     _phone_present;        // Current stable state

    // Debounce
    bool     _pending_state;        // State we're transitioning to
    unsigned long _debounce_start;  // When the transition began
    static const unsigned long DEBOUNCE_MS = 500;  // 500ms debounce window
};

#endif // WEIGHT_SENSOR_H
