#ifndef Configuration_h
#define Configuration_h

#include <Arduino.h>

#define CLIENT_ID "thermostat-%i"

#define LCD_ENABLED
// #define MQTT_ENABLED
// #define WEBSERVER_ENABLED
// #define OTA_ENABLED
// #define MDNS_ENABLED
#define LITTLEFS_ENABLED

// ESP32-S3 pin map, from pcb/Thermostat Millivolt.kicad_sch. The display and
// touch SPI pins (TFT CS 10, DC 16, RST 8, SCLK 12, MOSI 11, MISO 13, touch
// CS 17) are TFT_eSPI build flags in platformio.ini.
#define HEAT_PIN 41          // HEAT: SSR U7 input + LED3. R1 pulls it low (heat off) while the pin floats.
#define LED_PIN 2            // LED1 (blue), active-high
#define BUTTON_PIN 0         // SW2 BOOT, active-low (external pull-up R7)
#define I2C_SDA_PIN 21       // SHT45 module on JP7
#define I2C_SCL_PIN 14
#define TFT_BACKLIGHT_PIN 7  // TFT_BL: active-high, PWM, R6 pull-down keeps it off during reset
#define TOUCH_IRQ_PIN 5      // T_IRQ: active-low, 10k pull-up on the display module

#define LED_ON HIGH
#define LED_OFF LOW

// Setpoint and differential limits, in degrees F
#define SET_TEMP_MIN 45
#define SET_TEMP_MAX 90
#define HYSTERESIS_MAX 3 // the settings dropdown offers 0-3 degrees (each side of setTemp)

// Furnace cycle limits. The furnace is a gravity floor furnace with no blower:
// short runs leave the heat exchanger and flue cold and wet, so each burn runs
// at least HEAT_MIN_ON_MS once started. HEAT_MIN_OFF_MS caps short cycling and
// also delays the first call for heat after a power-up or watchdog reset.
#define HEAT_MIN_ON_MS (10UL * 60UL * 1000UL)
#define HEAT_MIN_OFF_MS (5UL * 60UL * 1000UL)

// A loop() that doesn't return within this time resets the ESP32, which drops HEAT.
#define WATCHDOG_TIMEOUT_S 8

// Screen: 480x320 landscape. TFT_eSPI rotation 1 or 3 (180 degrees apart).
#define TFT_HOR_RES 480
#define TFT_VER_RES 320
#define TFT_ROTATION 1
#define BACKLIGHT_BRIGHTNESS 255     // 0-255
// After BACKLIGHT_IDLE_MS without a touch the backlight drops to
// BACKLIGHT_DIM_BRIGHTNESS (0 = off). Saves power and cuts the display's
// self-heating, which skews the SHT45 reading.
#define BACKLIGHT_DIM_BRIGHTNESS 25  // ~10%
#define BACKLIGHT_IDLE_MS 60000UL

struct DeviceConfig
{
  char deviceName[20] = "thermostat";
  char roomName[20] = "livingroom";
  char locationName[20] = "house";
  char hostname[41] = "livingroom-thermostat";
  char mqttHost[50] = "";
  char wifiSsid[25] = "";
  char wifiPassword[50] = "";
  int8_t setTemp = 68;            // degrees F
  bool heatEnabled = true;
  uint8_t hysteresis = 2;         // degrees F below setTemp to turn on, and above it to turn off
  uint16_t touchCalibration[5] = {0, 0, 0, 0, 0}; // TFT_eSPI calibrateTouch() data; all zero = not calibrated
  bool dirty = false;
};

DeviceConfig *currentDeviceConfig();

// Clamps setTemp and hysteresis to the ranges above. Every source of settings
// (UI, saved file) goes through this.
void constrainDeviceConfig(DeviceConfig *config);
#endif
