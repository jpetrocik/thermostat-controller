#include "sensor.h"

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_SHT4x.h>

static const unsigned long SENSOR_READ_INTERVAL_MS = 2000;
// No good sample for this long marks the reading invalid (heat then turns off).
static const unsigned long SENSOR_STALE_MS = 30000;
// Exponential moving average weight: about 15 samples, ~30 s at 2 s per sample.
static const float SMOOTHING = 1.0f / 15.0f;
// Samples outside this range are treated as a sensor fault, not a temperature.
static const float PLAUSIBLE_MIN_F = 20.0f;
static const float PLAUSIBLE_MAX_F = 120.0f;

static Adafruit_SHT4x sht4;
static bool sensorFound = false;
static bool haveSample = false;
static unsigned long lastReadAttempt = 0;
static unsigned long lastGoodSample = 0;

static bool startSensor()
{
  if (!sht4.begin(&Wire))
    return false;

  sht4.setPrecision(SHT4X_HIGH_PRECISION);
  sht4.setHeater(SHT4X_NO_HEATER);
  return true;
}

void sensor_setup()
{
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  sensorFound = startSensor();
  Serial.println(sensorFound ? "SHT45 found" : "SHT45 not found");
}

bool sensor_loop(SensorReading *reading)
{
  unsigned long now = millis();
  bool changed = false;

  if (now - lastReadAttempt >= SENSOR_READ_INTERVAL_MS)
  {
    lastReadAttempt = now;

    // Keep retrying, so a reseated sensor cable recovers without a reboot.
    if (!sensorFound)
      sensorFound = startSensor();

    sensors_event_t humidityEvent, temperatureEvent;
    if (sensorFound && sht4.getEvent(&humidityEvent, &temperatureEvent))
    {
      float sampleF = temperatureEvent.temperature * 9.0f / 5.0f + 32.0f;
      float sampleHumidity = humidityEvent.relative_humidity;

      if (sampleF >= PLAUSIBLE_MIN_F && sampleF <= PLAUSIBLE_MAX_F)
      {
        if (!haveSample)
        {
          reading->temperatureF = sampleF;
          reading->humidity = sampleHumidity;
        }
        else
        {
          reading->temperatureF += SMOOTHING * (sampleF - reading->temperatureF);
          reading->humidity += SMOOTHING * (sampleHumidity - reading->humidity);
        }
        haveSample = true;
        lastGoodSample = now;
        changed = true;
      }
      else
      {
        Serial.printf("SHT45 sample out of range: %.1f F\n", sampleF);
      }
    }
    else
    {
      sensorFound = false;
      Serial.println("SHT45 read failed");
    }
  }

  bool valid = haveSample && now - lastGoodSample < SENSOR_STALE_MS;
  if (valid != reading->valid)
  {
    reading->valid = valid;
    changed = true;
    if (!valid)
    {
      // Start the average afresh from the next good sample.
      haveSample = false;
      Serial.println("Temperature reading lost");
    }
  }

  return changed;
}
