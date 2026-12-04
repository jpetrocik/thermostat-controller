#include "watchdog.h"

#include <Arduino.h>
#include <esp_idf_version.h>
#include <esp_task_wdt.h>

#if ESP_IDF_VERSION_MAJOR != 4
#error "watchdog_setup uses the ESP-IDF 4.4 esp_task_wdt_init(); use esp_task_wdt_reconfigure() on IDF 5"
#endif

void watchdog_setup(uint32_t timeoutSeconds)
{
  // The core has already started the task watchdog (5 s, watching only the
  // CPU0 idle task). Calling init again reconfigures the running one; panic is
  // set explicitly so a reset on expiry doesn't depend on the core's sdkconfig.
  esp_err_t err = esp_task_wdt_init(timeoutSeconds, true);
  if (err != ESP_OK)
    Serial.printf("Task watchdog init failed: %d\n", err);

  enableLoopWDT();
  Serial.printf("Watchdog: %lu s\n", (unsigned long)timeoutSeconds);
}
