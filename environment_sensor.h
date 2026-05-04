/*******************************************************************************
 * environment_sensor.h
 *
 * BME280 environmental monitoring for study conditions.
 * Reads temperature, humidity, and pressure.
 * Evaluates whether conditions are ideal for productive study.
 ******************************************************************************/

#ifndef ENVIRONMENT_SENSOR_H
#define ENVIRONMENT_SENSOR_H

#include <Arduino.h>
#include <Adafruit_BME280.h>

// Study condition evaluation result
enum StudyCondition {
    CONDITION_IDEAL,       // All parameters within ideal range
    CONDITION_TOO_HOT,     // Temperature above ideal
    CONDITION_TOO_COLD,    // Temperature below ideal
    CONDITION_TOO_HUMID,   // Humidity above ideal
    CONDITION_TOO_DRY,     // Humidity below ideal
    CONDITION_UNKNOWN      // Sensor not available
};

class EnvironmentSensor {
public:
    EnvironmentSensor();

    // Initialize BME280 on the specified I2C bus.
    // addr: 0x76 (SDO→GND) or 0x77 (SDO→VCC)
    bool begin(uint8_t addr = 0x76, TwoWire *wire = &Wire);

    // Take a new measurement (forced mode — only reads when asked).
    // Call this every ~30 seconds.
    void read();

    // Getters (return last read values)
    float getTemperature() const;    // °C
    float getHumidity() const;       // %RH
    float getPressure() const;       // hPa

    // Study condition evaluation
    StudyCondition evaluateCondition() const;

    // Human-readable advice string for the OLED
    const char* getConditionText() const;

    // Check marks for individual parameters
    bool isTemperatureIdeal() const;
    bool isHumidityIdeal() const;

    bool isSensorReady() const;

    // Configurable thresholds (defaults: 18–24°C, 30–60% RH)
    void setTemperatureRange(float min_c, float max_c);
    void setHumidityRange(float min_pct, float max_pct);

private:
    Adafruit_BME280 _bme;
    bool _ready;

    float _temperature;
    float _humidity;
    float _pressure;

    float _temp_min;
    float _temp_max;
    float _hum_min;
    float _hum_max;
};

#endif // ENVIRONMENT_SENSOR_H
