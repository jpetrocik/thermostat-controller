#include "storage.h"

#include <Arduino.h>
#include <LittleFS.h>
#include <ArduinoJson.h>

static const char *CONFIG_PATH = "/config.json";
static const char *CONFIG_TEMP_PATH = "/config.tmp";
static const size_t MAX_CONFIG_SIZE = 16 * 1024; // 16 KB cap

static bool mounted = false;

bool storage_begin()
{
  mounted = LittleFS.begin(true);
  if (!mounted)
    Serial.println("LittleFS mount failed");
  return mounted;
}

bool saveDeviceConfig(const DeviceConfig &cfg)
{
  if (!mounted)
    return false;

  JsonDocument doc;
  doc["deviceName"] = cfg.deviceName;
  doc["roomName"] = cfg.roomName;
  doc["locationName"] = cfg.locationName;
  doc["hostname"] = cfg.hostname;
  doc["mqttHost"] = cfg.mqttHost;
  doc["wifiSsid"] = cfg.wifiSsid;
  doc["wifiPassword"] = cfg.wifiPassword;
  doc["setTemp"] = cfg.setTemp;
  doc["heatEnabled"] = cfg.heatEnabled;
  doc["hysteresis"] = cfg.hysteresis;
  JsonArray touchCalibration = doc["touchCalibration"].to<JsonArray>();
  for (uint16_t value : cfg.touchCalibration)
    touchCalibration.add(value);

  // Write a temp file and rename it over the old one, so a power cut mid-write
  // leaves the previous config intact.
  File f = LittleFS.open(CONFIG_TEMP_PATH, "w");
  if (!f)
  {
    Serial.println("Failed to open config file for writing");
    return false;
  }

  size_t written = serializeJsonPretty(doc, f);
  f.close();
  if (written == 0)
  {
    Serial.println("Failed to write config");
    LittleFS.remove(CONFIG_TEMP_PATH);
    return false;
  }

  if (!LittleFS.rename(CONFIG_TEMP_PATH, CONFIG_PATH))
  {
    LittleFS.remove(CONFIG_PATH);
    if (!LittleFS.rename(CONFIG_TEMP_PATH, CONFIG_PATH))
    {
      Serial.println("Failed to replace config file");
      return false;
    }
  }
  return true;
}

bool loadDeviceConfig(DeviceConfig *cfg)
{
  if (!cfg || !mounted)
    return false;

  if (!LittleFS.exists(CONFIG_PATH))
  {
    Serial.println("Config file not found");
    return false;
  }

  File f = LittleFS.open(CONFIG_PATH, "r");
  if (!f)
  {
    Serial.println("Failed to open config file");
    return false;
  }

  size_t size = f.size();
  if (size == 0 || size > MAX_CONFIG_SIZE)
  {
    Serial.println("Config file size invalid");
    f.close();
    return false;
  }

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, f);
  f.close();
  if (err)
  {
    Serial.print("Failed to parse config: ");
    Serial.println(err.c_str());
    return false;
  }

  strlcpy(cfg->deviceName, doc["deviceName"] | cfg->deviceName, sizeof(cfg->deviceName));
  strlcpy(cfg->roomName, doc["roomName"] | cfg->roomName, sizeof(cfg->roomName));
  strlcpy(cfg->locationName, doc["locationName"] | cfg->locationName, sizeof(cfg->locationName));
  strlcpy(cfg->hostname, doc["hostname"] | cfg->hostname, sizeof(cfg->hostname));
  strlcpy(cfg->mqttHost, doc["mqttHost"] | cfg->mqttHost, sizeof(cfg->mqttHost));
  strlcpy(cfg->wifiSsid, doc["wifiSsid"] | cfg->wifiSsid, sizeof(cfg->wifiSsid));
  strlcpy(cfg->wifiPassword, doc["wifiPassword"] | cfg->wifiPassword, sizeof(cfg->wifiPassword));

  cfg->setTemp = doc["setTemp"] | cfg->setTemp;
  cfg->heatEnabled = doc["heatEnabled"] | cfg->heatEnabled;
  cfg->hysteresis = doc["hysteresis"] | cfg->hysteresis;

  JsonArrayConst touchCalibration = doc["touchCalibration"];
  if (touchCalibration.size() == 5)
  {
    for (size_t i = 0; i < 5; i++)
      cfg->touchCalibration[i] = touchCalibration[i] | 0;
  }

  cfg->dirty = false;
  return true;
}
