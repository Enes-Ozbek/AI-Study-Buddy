/*******************************************************************************
 * weight_sensor.cpp
 *
 * Phone detection via HX711 load cell.
 ******************************************************************************/

#include "weight_sensor.h"

WeightSensor::WeightSensor()
    : _ready(false)
    , _current_weight(0.0f)
    , _threshold_low(80.0f)
    , _threshold_high(350.0f)
    , _phone_present(false)
    , _pending_state(false)
    , _debounce_start(0)
{
}

bool WeightSensor::begin(uint8_t dt_pin, uint8_t sck_pin) {
    _scale.begin(dt_pin, sck_pin);

    // Wait up to 2 seconds for the HX711 to become ready
    unsigned long timeout = millis() + 2000;
    while (!_scale.is_ready() && millis() < timeout) {
        delay(10);
    }

    if (!_scale.is_ready()) {
        Serial.println("[WEIGHT] HX711 not responding!");
        _ready = false;
        return false;
    }

    // Tare with 10 averaged readings (pad should be empty at boot)
    _scale.tare(10);

    // Load persisted calibration factor from NVS, fall back to default
    _prefs.begin("weight", true);  // read-only namespace
    float factor = _prefs.getFloat("cal_factor", 420.0f);
    _prefs.end();
    _scale.set_scale(factor);
    Serial.printf("[WEIGHT] Calibration factor: %.2f %s\n",
                  factor, (factor == 420.0f) ? "(default)" : "(saved)");

    _ready = true;
    _phone_present = false;
    _pending_state = false;
    _debounce_start = 0;

    Serial.print("[WEIGHT] Initialized. Tare complete. Reading: ");
    Serial.print(_scale.get_units(5), 1);
    Serial.println(" g");

    return true;
}

void WeightSensor::calibrate(float known_weight_grams) {
    if (!_ready) return;

    // Read raw value with the known weight on the cell
    _scale.set_scale();  // Reset to raw mode
    float raw = _scale.get_units(10);

    float factor = raw / known_weight_grams;
    _scale.set_scale(factor);

    _prefs.begin("weight", false);  // read-write namespace
    _prefs.putFloat("cal_factor", factor);
    _prefs.end();

    Serial.print("[WEIGHT] Calibrated. Factor = ");
    Serial.print(factor, 2);
    Serial.print(", verification: ");
    Serial.print(_scale.get_units(5), 1);
    Serial.println(" g (saved to NVS)");
}

void WeightSensor::setThresholds(float low_grams, float high_grams) {
    _threshold_low = low_grams;
    _threshold_high = high_grams;
}

PhoneState WeightSensor::update() {
    if (!_ready) return PHONE_ABSENT;

    // Read weight (average of 3 for speed vs. accuracy balance)
    if (_scale.is_ready()) {
        _current_weight = _scale.get_units(3);
    }

    // Determine instantaneous state from weight
    bool weight_indicates_phone =
        (_current_weight >= _threshold_low && _current_weight <= _threshold_high);

    // Debounce logic: require the new state to hold for DEBOUNCE_MS
    if (weight_indicates_phone != _phone_present) {
        // State is different from the current stable state
        if (weight_indicates_phone != _pending_state) {
            // New transition — start debounce timer
            _pending_state = weight_indicates_phone;
            _debounce_start = millis();
        } else if (millis() - _debounce_start >= DEBOUNCE_MS) {
            // Debounce period elapsed — commit the transition
            bool old_state = _phone_present;
            _phone_present = _pending_state;

            if (_phone_present && !old_state) {
                return PHONE_JUST_PLACED;
            } else if (!_phone_present && old_state) {
                return PHONE_JUST_REMOVED;
            }
        }
        // Still debouncing — return current stable state
    } else {
        // Weight agrees with stable state — reset any pending transition
        _pending_state = _phone_present;
        _debounce_start = millis();
    }

    return _phone_present ? PHONE_PRESENT : PHONE_ABSENT;
}

float WeightSensor::getCurrentWeight() const {
    return _current_weight;
}

bool WeightSensor::isPhonePresent() const {
    return _phone_present;
}

bool WeightSensor::isSensorReady() const {
    return _ready;
}

void WeightSensor::tare() {
    if (_ready) {
        _scale.tare(10);
        _phone_present = false;
        Serial.println("[WEIGHT] Re-tared.");
    }
}
