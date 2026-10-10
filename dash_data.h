#pragma once

#include <stdint.h>

// What the UI shows. Filled from CAN (see can_rx.cpp), nothing here depends on hardware.
struct DashData {
  bool alive = false;      // ECU frames are arriving
  uint16_t rpm = 0;
  uint16_t speedKmh = 0;
  int16_t coolantC = 0;
  float vbat = 0;          // V, <= 0 means "no reading"
  float afr = 0;           // <= 0 means "no wideband reading"
  int8_t gear = -1;        // 0 = neutral, 1..9 = gear, -1 = unknown
  float fuelPct = 0;       // 0..100
  uint32_t odoKm = 0;
};
