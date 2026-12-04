# Firmware TODO

Findings from the firmware review of 2026-12-03, plus follow-ups from the port to the
ESP32-S3 board. Numbers match the review. Status: `[x]` resolved, `[~]` partly done,
`[ ]` open. "Untested" means it builds but has not run on a fabricated board yet.

## Next up

Status 2026-12-03: all of this work is uncommitted on the `kicad` branch (firmware files plus
notes in `AGENTS.md`, `pcb/TODO.txt`, `pcb/REVIEW.md`). The firmware builds with
`~/.platformio/penv/bin/pio run`.

Open, in the suggested order:
1. **5** – remove the `lib/wifimanager` symlink (unused); restore it with 16.
2. **13** – flash write on every settings change (minor; may just stay as is).
3. **16** – Wi-Fi, MQTT, web server, OTA, mDNS (decide whether to port now).
4. **18a** – add the Calibrate Touch button in SquareLine (owner: John).
5. First board on hand: **5a** watchdog, **19** SPI clock, **20** orientation, then touch
   calibration and a few days of heat-cycle logs to tune hysteresis and the minimum times.

## Safety and function

- [x] **1. No heat control.** `main.cpp` had empty TODOs for the heat output and never set up
  the relay pin. *Resolved 2026-12-03 (untested):* `src/heat.cpp` drives HEAT (IO41). On at
  setpoint − hysteresis, off at setpoint + hysteresis; minimum 10 min on / 5 min off for the
  gravity floor furnace (`HEAT_MIN_ON_MS` / `HEAT_MIN_OFF_MS` in `configuration.h`). Each
  change is logged to serial with the temperature and the length of the previous state.
- [x] **2. No watchdog.** The firmware watchdog is the only heat fail-safe (TODO.txt in
  `pcb/`). *Resolved 2026-12-03 (untested):* `src/watchdog.cpp` sets the task watchdog to 8 s
  with reset and subscribes the loop task; the interrupt watchdog (300 ms) is on in the core.
  `setup()` drives HEAT low first and arms the watchdog last. The reset reason is printed at
  boot.
- [x] **3. No fail-safe on sensor failure.** A failed read kept the last value forever (0 at
  boot). *Resolved 2026-12-03:* implausible samples (outside 20-120 °F) and failed reads are
  discarded, and the reading is marked invalid after 30 s without a good sample; heat then
  turns off at once and the screen shows `--`.
- [x] **4. °C reading shown and compared as °F.** *Resolved 2026-12-03:* converted to °F once
  in `sensor.cpp`; shown rounded instead of truncated.
- [~] **5. Build not reproducible.** `lv_conf.h` and the TFT_eSPI setup were hand-edited in
  the git-ignored `.pio/libdeps`; touch library from a `file://` path; LVGL floating.
  *Resolved 2026-12-03:* `include/lv_conf.h`, TFT_eSPI setup as `build_flags`, platform and
  libraries pinned, `file://` library dropped. **Open:** `lib/wifimanager` is still a symlink
  to `../../../wifi-manager` outside the repo (unused today; needed if Wi-Fi comes back).
  Note: LVGL is pinned to 9.3.0 (what the old build used) but the SquareLine UI is generated
  for 9.1; it compiles, but check the screens on hardware, and set SquareLine's LVGL version to
  match if it offers 9.3.
- [ ] **5a. Verify the watchdog on hardware.** Make loop() hang on purpose (e.g. a temporary
  serial command) with HEAT on, and confirm the board resets within 8 s, HEAT drops, and the
  boot log says "task watchdog".

## Board port

- [x] **6. Wrong board and pin map.** *Resolved 2026-12-03 (untested):* targets
  ESP32-S3-WROOM-1-N16R8; pins from the schematic netlist in `configuration.h` and
  `platformio.ini`. LED1 is active-high. Flash and monitor through JP6 (USB is not wired).
- [x] **7. Touch shares the display's SPI bus.** *Resolved 2026-12-03:* touch uses TFT_eSPI's
  built-in XPT2046 support, which shares the bus with the display. Calibration: see 18.
- [x] **8. DHT20 library for an SHT45.** *Resolved 2026-12-03:* Adafruit SHT4x library, high
  precision, heater off, ~30 s moving average, retries if the sensor drops off the bus.
- [ ] **19. Display SPI clock.** Runs at 27 MHz (the old build's value). On the first board,
  raise `SPI_FREQUENCY` in `platformio.ini` toward 40 MHz while the display stays clean.
- [ ] **20. Screen orientation.** Check the image is upright; if not, change `TFT_ROTATION`
  in `configuration.h` from 1 to 3 (and recalibrate touch).

## Correctness

- [x] **9. Setpoint step passed as `uint8_t`**, so −1 became 255 and only worked by `int8_t`
  wraparound. *Resolved 2026-12-03:* `int8_t`.
- [x] **10. Saved config not range-checked; setpoint range 0-99.** *Resolved 2026-12-03:*
  `constrainDeviceConfig()` clamps setpoint to 45-90 °F and hysteresis to 0-3 °F for every
  source (file load, UI). Hysteresis means degrees each side of the setpoint.
- [x] **11. `sensor_loop()` error codes treated as "new data".** *Resolved 2026-12-03:*
  returns true only when the reading changed.
- [x] **12. Relay/Switch classes** read back an output pin, had a `millis()` overflow bug and
  no short-cycle protection. *Resolved 2026-12-03:* removed, replaced by `heat.cpp`.
- [~] **13. Storage.** LittleFS was re-mounted on every save and writes were not atomic.
  *Resolved 2026-12-03:* mounted once; written to a temp file and renamed. **Open (minor):**
  every settings change writes flash at once; fine at a few changes a day, revisit if
  something starts writing often (e.g. MQTT setpoint updates).
- [x] **14. LVGL run only every 100 ms** (~10 fps touch). *Resolved 2026-12-03:* runs every
  loop; LVGL paces itself.
- [x] **15. Backlight and display reset.** *Resolved 2026-12-03 (untested):* backlight on PWM,
  TFT_RST driven by TFT_eSPI. The backlight dims to ~10% after 60 s without a touch
  (`BACKLIGHT_DIM_BRIGHTNESS`, `BACKLIGHT_IDLE_MS` in `configuration.h`; 0 switches it off).
  A touch on the dimmed screen only wakes it; LVGL doesn't see that press, so it can't change
  the setpoint or a setting.

## Not ported (disabled)

- [ ] **16. MQTT, web server, OTA, mDNS.** ESP8266 code that won't compile for ESP32
  (`ESP8266WiFi.h`, `ESP.getChipId()`, `MDNS.update()`); `mqtt.cpp` and `webserver.h` still
  use the deleted `Switch` class; `webserver.cpp` uses SPIFFS and copies 50 bytes into the
  25-byte `wifiSsid` (overflow). Nothing starts Wi-Fi. The Wi-Fi password is stored in plain
  text in LittleFS.

## Tooling

- [x] **17. PlatformIO broken after the Python 3.14 upgrade.** *Resolved 2026-12-03:* VS Code's
  PlatformIO update rebuilt `~/.platformio/penv` on Python 3.14 (Core 6.2.0). Local machine
  only: `/usr/local/bin/pio` is still a stale wrapper; use `~/.platformio/penv/bin/pio` or
  re-link it.

## Touch

- [~] **18. Touch calibration can't be re-run on the wall.** It ran on first boot or when BOOT
  was held during a 2 s prompt at every start-up; BOOT is not reachable once mounted.
  *Done 2026-12-03 (untested):* the BOOT prompt and its 2 s boot delay are gone. First boot (no
  saved calibration) calibrates automatically with TFT_eSPI's `calibrateTouch()`.
  `calibrateTouchClicked()` in `src/ui/ui_events.cpp` calls `lcd_restartForTouchCalibration()`,
  which sets a flag in RTC memory and restarts; the next boot calibrates in `setup()` (before
  the watchdog is armed, HEAT off) and saves the result. A restart triggers the 5 min minimum
  off time.
  - [ ] **18a. Add the button in SquareLine** (`assets/` project): a "Calibrate Touch" button
    on the Settings screen whose CLICKED event calls the function `calibrateTouchClicked`.
    Then export over `src/ui/`. Until then nothing calls the handler.
  - [ ] **18b. Calibration waits forever** for the four corner touches (TFT_eSPI behaviour). If
    started from the wall and abandoned, the thermostat stays on that screen with the heat off.
    Accepted for now.
  - [ ] **18c. Recovery** when touch is too far off to press the button: no trigger yet (BOOT
    and reset are not reachable on the wall).
