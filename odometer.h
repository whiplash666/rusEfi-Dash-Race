#pragma once

#include <stdint.h>

// Total odometer kept in NVS (flash). Counting happens in the CAN task, see can_rx.cpp.
void odometerBegin();
void odometerOnSpeed(uint32_t nowMs, int speedKmh);  // CAN task only
uint32_t odometerKm();                               // any task
