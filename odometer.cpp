#include "odometer.h"

#include <Arduino.h>
#include <Preferences.h>

#include "config.h"
#include "odometer_core.h"

static OdometerCore core;
static Preferences prefs;
static volatile uint32_t shownKm = 0;

void odometerBegin() {
  const uint32_t seedKm = ODO_START_KM;
  uint64_t meters = (uint64_t)seedKm * 1000;

  prefs.begin("odo", false);
  if (prefs.isKey("seed") && prefs.isKey("m") && prefs.getUInt("seed") == seedKm) {
    meters = prefs.getULong64("m");
  } else {
    prefs.putUInt("seed", seedKm);
    prefs.putULong64("m", meters);
  }
  prefs.end();

  core.begin(meters);
  shownKm = core.km();
}

void odometerOnSpeed(uint32_t nowMs, int speedKmh) {
  if (core.onSpeed(nowMs, speedKmh)) {
    const uint64_t m = core.takeForSave();
    prefs.begin("odo", false);
    prefs.putULong64("m", m);
    prefs.end();
  }
  shownKm = core.km();
}

uint32_t odometerKm() { return shownKm; }
