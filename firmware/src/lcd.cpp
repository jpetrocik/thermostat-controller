#include "configuration.h"

#ifdef LCD_ENABLED
#include <Arduino.h>
#include <lvgl.h>
#include <TFT_eSPI.h>
#include <esp_attr.h>
#include <esp_system.h>
#include "lcd.h"
#include "ui/ui.h"

// Partial-render buffer: 1/10 of the screen, RGB565. TFT_eSPI converts to the
// ILI9488's 18-bit SPI format as it sends.
static const size_t DRAW_BUF_PIXELS = TFT_HOR_RES * TFT_VER_RES / 10;
static uint16_t drawBuffer[DRAW_BUF_PIXELS];

static const uint8_t BACKLIGHT_PWM_CHANNEL = 0;

static TFT_eSPI tft;
static bool backlightDimmed = false;
static bool ignoreTouchUntilRelease = false;

static uint32_t lcd_tickProvider()
{
    return millis();
}

static void lcd_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *pixels)
{
    uint32_t width = lv_area_get_width(area);
    uint32_t height = lv_area_get_height(area);

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, width, height);
    tft.pushColors((uint16_t *)pixels, width * height, true);
    tft.endWrite();

    lv_display_flush_ready(disp);
}

static void touchscreen_read(lv_indev_t *indev, lv_indev_data_t *data)
{
    uint16_t x, y;

    // T_IRQ goes low while pressed; skip the SPI transfer otherwise.
    bool pressed = digitalRead(TOUCH_IRQ_PIN) == LOW && tft.getTouch(&x, &y);

    // A touch on a dimmed screen only wakes it: LVGL sees no press until the
    // finger lifts, so it can't change the setpoint or a setting.
    if (pressed && backlightDimmed)
    {
        ledcWrite(BACKLIGHT_PWM_CHANNEL, BACKLIGHT_BRIGHTNESS);
        backlightDimmed = false;
        ignoreTouchUntilRelease = true;
        lv_display_trigger_activity(NULL);
    }
    if (!pressed)
        ignoreTouchUntilRelease = false;

    if (pressed && !ignoreTouchUntilRelease)
    {
        data->state = LV_INDEV_STATE_PRESSED;
        data->point.x = x;
        data->point.y = y;
    }
    else
    {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

static bool hasTouchCalibration(const uint16_t calibration[5])
{
    for (int i = 0; i < 5; i++)
        if (calibration[i] != 0)
            return true;
    return false;
}

// Set before a software restart to ask the next boot to calibrate touch.
// RTC_NOINIT memory survives a software restart but not a power cycle.
static const uint32_t TOUCH_CALIBRATION_REQUEST = 0x7C41B8A5;
RTC_NOINIT_ATTR static uint32_t touchCalibrationRequest;

void lcd_restartForTouchCalibration()
{
    Serial.println("Restarting to calibrate touch");
    touchCalibrationRequest = TOUCH_CALIBRATION_REQUEST;
    Serial.flush();
    ESP.restart();
}

// Returns true once, on the boot after lcd_restartForTouchCalibration().
static bool takeTouchCalibrationRequest()
{
    bool requested = esp_reset_reason() == ESP_RST_SW && touchCalibrationRequest == TOUCH_CALIBRATION_REQUEST;
    touchCalibrationRequest = 0;
    return requested;
}

static void calibrateTouch(uint16_t calibration[5])
{
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Touch the tip of each arrow", TFT_HOR_RES / 2, TFT_VER_RES / 2, 2);

    // Waits until all four corners are touched.
    tft.calibrateTouch(calibration, TFT_MAGENTA, TFT_BLACK, 15);

    Serial.printf("Touch calibration: %u, %u, %u, %u, %u\n",
                  calibration[0], calibration[1], calibration[2], calibration[3], calibration[4]);
    tft.fillScreen(TFT_BLACK);
}

void lcd_setup()
{
    pinMode(TOUCH_IRQ_PIN, INPUT_PULLUP);

    // Pulses TFT_RST, initialises the ILI9488 and the shared SPI bus.
    tft.begin();
    tft.setRotation(TFT_ROTATION);
    tft.fillScreen(TFT_BLACK);

    ledcSetup(BACKLIGHT_PWM_CHANNEL, 5000, 8);
    ledcAttachPin(TFT_BACKLIGHT_PIN, BACKLIGHT_PWM_CHANNEL);
    ledcWrite(BACKLIGHT_PWM_CHANNEL, BACKLIGHT_BRIGHTNESS);

    // Runs before the watchdog is armed, with HEAT already off.
    DeviceConfig *config = currentDeviceConfig();
    if (takeTouchCalibrationRequest() || !hasTouchCalibration(config->touchCalibration))
    {
        calibrateTouch(config->touchCalibration);
        config->dirty = true;
    }
    tft.setTouch(config->touchCalibration);

    lv_init();
    lv_tick_set_cb(lcd_tickProvider);

    lv_display_t *disp = lv_display_create(TFT_HOR_RES, TFT_VER_RES);
    lv_display_set_flush_cb(disp, lcd_flush);
    lv_display_set_buffers(disp, drawBuffer, NULL, sizeof(drawBuffer), LV_DISPLAY_RENDER_MODE_PARTIAL);

    lv_indev_t *indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touchscreen_read);
    lv_indev_set_long_press_time(indev, 500);
    lv_indev_set_long_press_repeat_time(indev, 250);

    ui_init();
}

void lcd_loop(bool refresh, const SensorReading &reading, bool heatOn)
{
    if (refresh)
    {
        if (reading.valid)
        {
            lv_label_set_text_fmt(ui_Temperature, "%d", (int)lroundf(reading.temperatureF));
            lv_label_set_text_fmt(ui_HumidityValue, "%d", (int)lroundf(reading.humidity));
        }
        else
        {
            lv_label_set_text(ui_Temperature, "--");
            lv_label_set_text(ui_HumidityValue, "--");
        }

        if (heatOn)
        {
            lv_obj_add_flag(ui_Flame, LV_OBJ_FLAG_HIDDEN);
            lv_obj_remove_flag(ui_FlameOn, LV_OBJ_FLAG_HIDDEN);
        }
        else
        {
            lv_obj_add_flag(ui_FlameOn, LV_OBJ_FLAG_HIDDEN);
            lv_obj_remove_flag(ui_Flame, LV_OBJ_FLAG_HIDDEN);
        }
        ui_object_set_themeable_style_property(ui_Heating, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_COLOR,
                                               heatOn ? _ui_theme_color_PrimaryText : _ui_theme_color_PrimaryDisabled);
        ui_object_set_themeable_style_property(ui_Heating, LV_PART_MAIN | LV_STATE_DEFAULT, LV_STYLE_TEXT_OPA,
                                               heatOn ? _ui_theme_alpha_PrimaryText : _ui_theme_alpha_PrimaryDisabled);

        DeviceConfig *config = currentDeviceConfig();
        lv_opa_t setTempOpacity = config->heatEnabled ? LV_OPA_COVER : LV_OPA_30;
        lv_label_set_text_fmt(ui_SetTemperature, "%i", config->setTemp);
        lv_obj_set_style_opa(ui_UpArrow, setTempOpacity, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_opa(ui_UpDivider, setTempOpacity, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_opa(ui_SetTemperature, setTempOpacity, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_opa(ui_SetTemperature_F, setTempOpacity, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_opa(ui_DownDivider, setTempOpacity, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_opa(ui_DownArrow, setTempOpacity, LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    // LVGL paces its own refresh (LV_DEF_REFR_PERIOD) and touch polling.
    lv_timer_handler();

    if (!backlightDimmed && lv_display_get_inactive_time(NULL) >= BACKLIGHT_IDLE_MS)
    {
        ledcWrite(BACKLIGHT_PWM_CHANNEL, BACKLIGHT_DIM_BRIGHTNESS);
        backlightDimmed = true;
    }
}
#endif
