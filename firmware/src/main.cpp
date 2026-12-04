#include <Arduino.h>
#include <esp_system.h>
#include "configuration.h"
#include "heat.h"
#include "lcd.h"
#include "sensor.h"
#include "storage.h"
#include "watchdog.h"

DeviceConfig deviceConfig;
SensorReading sensorReading;

bool uiStale = true;

DeviceConfig *currentDeviceConfig()
{
  return &deviceConfig;
}

void constrainDeviceConfig(DeviceConfig *config)
{
  config->setTemp = constrain(config->setTemp, SET_TEMP_MIN, SET_TEMP_MAX);
  config->hysteresis = min<uint8_t>(config->hysteresis, HYSTERESIS_MAX);
}

static void printDeviceConfig(const char *heading)
{
  Serial.println(heading);
  Serial.printf(" Device: %s\n", deviceConfig.deviceName);
  Serial.printf(" Room: %s\n", deviceConfig.roomName);
  Serial.printf(" Location: %s\n", deviceConfig.locationName);
  Serial.printf(" Hostname: %s\n", deviceConfig.hostname);
  Serial.printf(" MQTT Host: %s\n", deviceConfig.mqttHost);
  Serial.printf(" WiFi SSID: %s\n", deviceConfig.wifiSsid);
  Serial.printf(" Set Temp: %d F\n", deviceConfig.setTemp);
  Serial.printf(" Heat Enabled: %s\n", deviceConfig.heatEnabled ? "true" : "false");
  Serial.printf(" Hysteresis: +/-%d F\n", deviceConfig.hysteresis);
}

static const char *resetReasonName(esp_reset_reason_t reason)
{
  switch (reason)
  {
  case ESP_RST_POWERON: return "power-on";
  case ESP_RST_SW: return "software restart";
  case ESP_RST_PANIC: return "panic";
  case ESP_RST_INT_WDT: return "interrupt watchdog";
  case ESP_RST_TASK_WDT: return "task watchdog";
  case ESP_RST_WDT: return "other watchdog";
  case ESP_RST_BROWNOUT: return "brownout";
  case ESP_RST_EXT: return "reset button";
  default: return "other";
  }
}

void setup()
{
  // Furnace off before anything else can fail.
  heat_setup();
  digitalWrite(LED_PIN, LED_OFF);
  pinMode(LED_PIN, OUTPUT);

  Serial.begin(115200);
  Serial.println("Thermostat Controller");
  Serial.printf("Reset reason: %s\n", resetReasonName(esp_reset_reason()));

#ifdef LITTLEFS_ENABLED
  if (storage_begin() && loadDeviceConfig(&deviceConfig))
  {
    constrainDeviceConfig(&deviceConfig);
    printDeviceConfig("Saved Configuration:");
  }
  else
  {
    Serial.println("Using default device configuration");
  }
#endif

#ifdef LCD_ENABLED
  lcd_setup();
#endif

  sensor_setup();

  // Last, so slow one-off start-up steps (touch calibration) can't trip it.
  // HEAT is already low, so a hang before this point leaves the furnace off.
  watchdog_setup(WATCHDOG_TIMEOUT_S);
}

void loop()
{
  if (sensor_loop(&sensorReading))
    uiStale = true;

  if (deviceConfig.dirty)
  {
    constrainDeviceConfig(&deviceConfig);
#ifdef LITTLEFS_ENABLED
    if (saveDeviceConfig(deviceConfig))
      Serial.println("Configuration saved to LittleFS");
    else
      Serial.println("Failed to save configuration");
#endif
    deviceConfig.dirty = false;
    printDeviceConfig("Configuration changed:");
    uiStale = true;
  }

  if (heat_loop(deviceConfig, sensorReading))
    uiStale = true;

#ifdef LCD_ENABLED
  lcd_loop(uiStale, sensorReading, heat_isOn());
  uiStale = false;
#endif
}
