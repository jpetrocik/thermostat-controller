#ifndef STORAGE_H
#define STORAGE_H

#include "configuration.h"

// Mounts LittleFS, formatting it if it has never been formatted. Call once
// before the functions below. Returns true on success.
bool storage_begin();

// Save the given DeviceConfig to LittleFS at /config.json. Returns true on success.
bool saveDeviceConfig(const DeviceConfig &cfg);

// Load DeviceConfig from LittleFS /config.json into cfg. Fields missing from
// the file keep their current values. Returns true on success.
bool loadDeviceConfig(DeviceConfig *cfg);

#endif // STORAGE_H
