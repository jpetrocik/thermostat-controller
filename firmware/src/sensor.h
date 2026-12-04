#ifndef SENSOR_H
#define SENSOR_H

#include "configuration.h"

struct SensorReading
{
  float temperatureF = 0; // smoothed, degrees F
  float humidity = 0;     // smoothed, %RH
  bool valid = false;     // false until the first good sample, and after SENSOR_STALE_MS without one
};

// Starts I2C and the SHT45.
void sensor_setup();

// Samples the SHT45 every couple of seconds and updates reading. Returns true
// when reading changed (a new sample, or it became valid/invalid).
bool sensor_loop(SensorReading *reading);

#endif
