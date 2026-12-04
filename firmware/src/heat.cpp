#include "heat.h"

#include <Arduino.h>

static bool heatOn = false;
static unsigned long lastSwitchTime = 0;

// One log line per change, so a serial capture shows each burn and off period.
static void setHeat(bool on, const char *reason, const SensorReading &reading, unsigned long now)
{
  unsigned long previousStateMinutes = (now - lastSwitchTime) / 60000UL;

  digitalWrite(HEAT_PIN, on ? HIGH : LOW);
  heatOn = on;
  lastSwitchTime = now;

  Serial.printf("Heat %s (%s) at %.1f F%s, after %lu min %s\n",
                on ? "ON" : "OFF", reason,
                reading.temperatureF, reading.valid ? "" : " (invalid)",
                previousStateMinutes, on ? "off" : "on");
}

void heat_setup()
{
  digitalWrite(HEAT_PIN, LOW);
  pinMode(HEAT_PIN, OUTPUT);
  heatOn = false;
  lastSwitchTime = millis();
}

bool heat_loop(const DeviceConfig &config, const SensorReading &reading)
{
  unsigned long now = millis();
  unsigned long inState = now - lastSwitchTime;

  if (heatOn)
  {
    if (!config.heatEnabled)
      setHeat(false, "heat disabled", reading, now);
    else if (!reading.valid)
      setHeat(false, "no temperature", reading, now);
    else if (reading.temperatureF >= config.setTemp + config.hysteresis && inState >= HEAT_MIN_ON_MS)
      setHeat(false, "reached setpoint", reading, now);
    else
      return false;
    return true;
  }

  if (config.heatEnabled && reading.valid &&
      reading.temperatureF <= config.setTemp - config.hysteresis && inState >= HEAT_MIN_OFF_MS)
  {
    setHeat(true, "below setpoint", reading, now);
    return true;
  }
  return false;
}

bool heat_isOn()
{
  return heatOn;
}
