#ifndef HEAT_H
#define HEAT_H

#include "configuration.h"
#include "sensor.h"

// Drives HEAT low (furnace off) and starts the minimum-off timer.
void heat_setup();

// Turns the furnace on at setTemp - hysteresis and off at
// setTemp + hysteresis, holding each state for at least HEAT_MIN_ON_MS /
// HEAT_MIN_OFF_MS. Heat off, or an invalid reading, turns it off at once.
// Returns true when the output changed.
bool heat_loop(const DeviceConfig &config, const SensorReading &reading);

bool heat_isOn();

#endif
