/*******************************************************************************
 * environment_sensor.cpp
 *
 * BME280 environmental monitoring for study conditions.
 ******************************************************************************/

#include "environment_sensor.h"

EnvironmentSensor::EnvironmentSensor()
    : _ready(false)
    , _temperature(0.0f)
    , _humidity(0.0f)
    , _pressure(0.0f)
    , _temp_min(18.0f)
    , _temp_max(24.0f)
    , _hum_min(30.0f)
    , _hum_max(60.0f)
{
}

bool EnvironmentSensor::begin(uint8_t addr, TwoWire *wire) {
    if (!_bme.begin(addr, wire)) {
        Serial.println("[ENV] BME280 not found!");
        _ready = false;
        return false;
    }

    // Configure for weather monitoring: low power, on-demand reads
    _bme.setSampling(
        Adafruit_BME280::MODE_FORCED,     // Read only when asked
        Adafruit_BME280::SAMPLING_X1,     // Temperature oversampling
        Adafruit_BME280::SAMPLING_X1,     // Pressure oversampling
        Adafruit_BME280::SAMPLING_X1,     // Humidity oversampling
        Adafruit_BME280::FILTER_OFF,      // No IIR filter
        Adafruit_BME280::STANDBY_MS_1000  // Standby (irrelevant in forced mode)
    );

    _ready = true;

    // Take an initial reading
    read();

    Serial.print("[ENV] BME280 ready. T=");
    Serial.print(_temperature, 1);
    Serial.print("°C, H=");
    Serial.print(_humidity, 1);
    Serial.print("%, P=");
    Serial.print(_pressure, 1);
    Serial.println(" hPa");

    return true;
}

void EnvironmentSensor::read() {
    if (!_ready) return;

    _bme.takeForcedMeasurement();
    _temperature = _bme.readTemperature();
    _humidity    = _bme.readHumidity();
    _pressure    = _bme.readPressure() / 100.0f;  // Pa → hPa
}

float EnvironmentSensor::getTemperature() const { return _temperature; }
float EnvironmentSensor::getHumidity()    const { return _humidity; }
float EnvironmentSensor::getPressure()    const { return _pressure; }

bool EnvironmentSensor::isTemperatureIdeal() const {
    return (_temperature >= _temp_min && _temperature <= _temp_max);
}

bool EnvironmentSensor::isHumidityIdeal() const {
    return (_humidity >= _hum_min && _humidity <= _hum_max);
}

StudyCondition EnvironmentSensor::evaluateCondition() const {
    if (!_ready) return CONDITION_UNKNOWN;

    if (_temperature > _temp_max)  return CONDITION_TOO_HOT;
    if (_temperature < _temp_min)  return CONDITION_TOO_COLD;
    if (_humidity > _hum_max)      return CONDITION_TOO_HUMID;
    if (_humidity < _hum_min)      return CONDITION_TOO_DRY;

    return CONDITION_IDEAL;
}

const char* EnvironmentSensor::getConditionText() const {
    switch (evaluateCondition()) {
        case CONDITION_IDEAL:      return "Ideal!";
        case CONDITION_TOO_HOT:    return "Too hot!";
        case CONDITION_TOO_COLD:   return "Too cold!";
        case CONDITION_TOO_HUMID:  return "Too humid!";
        case CONDITION_TOO_DRY:    return "Too dry!";
        default:                   return "N/A";
    }
}

bool EnvironmentSensor::isSensorReady() const { return _ready; }

void EnvironmentSensor::setTemperatureRange(float min_c, float max_c) {
    _temp_min = min_c;
    _temp_max = max_c;
}

void EnvironmentSensor::setHumidityRange(float min_pct, float max_pct) {
    _hum_min = min_pct;
    _hum_max = max_pct;
}
