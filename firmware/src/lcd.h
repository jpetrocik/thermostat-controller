#include "configuration.h"
#ifdef LCD_ENABLED

#ifndef LCD_H
#define LCD_H

#include "sensor.h"

// Starts the display, backlight, touch and LVGL UI. Runs touch calibration
// when none is saved or lcd_restartForTouchCalibration() asked for it; a
// completed calibration goes into the current DeviceConfig and marks it dirty.
void lcd_setup();

// Restarts the board into touch calibration (calibration has to run in
// setup(), before the watchdog is armed). Does not return.
void lcd_restartForTouchCalibration();

// Refreshes the main-screen values when refresh is set, then runs LVGL.
void lcd_loop(bool refresh, const SensorReading &reading, bool heatOn);
#endif
#endif
