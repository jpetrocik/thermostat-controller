#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <stdint.h>

// Sets the task watchdog to reset the chip after timeoutSeconds and subscribes
// the Arduino loop task, which the core feeds before every loop() call. A
// reset floats every GPIO, so HEAT falls to its pull-down (furnace off).
// The interrupt watchdog (on by default in the core) also resets on a hang
// with interrupts disabled.
void watchdog_setup(uint32_t timeoutSeconds);

#endif
