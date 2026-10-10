#pragma once

// Distance counting from the vehicle speed, no hardware in here (tested on the PC).

#include <stdint.h>

#include "config.h"

class OdometerCore {
 public:
  void begin(uint64_t startMeters) {
    meters_ = savedMeters_ = startMeters;
    frac_ = 0;
    haveLast_ = false;
    savePending_ = false;
  }

  // Call for every speed frame. Returns true when the value should be written to flash.
  bool onSpeed(uint32_t nowMs, int speedKmh) {
    const float speed = speedKmh > 0 ? speedKmh + ODO_SPEED_BIAS_KMH : 0;
    const uint32_t dt = nowMs - lastMs_;
    if (haveLast_ && dt <= ODO_MAX_GAP_MS) {
      // mean of the two last speeds, km/h -> m/s, times the time between the frames
      frac_ += (lastSpeed_ + speed) * 0.5f / 3.6f * (dt / 1000.0f);
      const uint32_t whole = (uint32_t)frac_;
      meters_ += whole;
      frac_ -= whole;
    }
    lastMs_ = nowMs;
    lastSpeed_ = speed;
    haveLast_ = true;

    const uint64_t unsaved = meters_ - savedMeters_;
    if ((speedKmh == 0 && unsaved >= ODO_SAVE_STOPPED_M) || unsaved >= ODO_SAVE_RIDING_M) savePending_ = true;
    return savePending_;
  }

  // Marked as saved before the write, so a failing write is not retried on every frame
  uint64_t takeForSave() {
    savePending_ = false;
    savedMeters_ = meters_;
    return meters_;
  }

  uint64_t meters() const { return meters_; }
  uint32_t km() const { return (uint32_t)(meters_ / 1000); }

 private:
  uint64_t meters_ = 0;
  uint64_t savedMeters_ = 0;
  float frac_ = 0;
  float lastSpeed_ = 0;
  uint32_t lastMs_ = 0;
  bool haveLast_ = false;
  bool savePending_ = false;
};
