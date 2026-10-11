#pragma once

#ifndef LGFX_USE_V1
#define LGFX_USE_V1
#endif
#include <LovyanGFX.hpp>

#include "gif_decode.h"

// Animated start-up logo: plays the GIF embedded in logo_gif.h (assets/aprilia_logo.gif) on a black screen,
// enlarged with bilinear filtering. Frames are decoded one at a time, only the columns that changed since the
// previous frame are scaled and pushed, which matters because the panel's framebuffer lives in slow PSRAM.
class Splash {
 public:
  static constexpr uint32_t kDurationMs = 3400;  // 30 frames of 100 ms and a short hold on the last one

  ~Splash() { end(); }
  bool begin();  // about 130 KB of internal RAM
  void draw(lgfx::LovyanGFX& out, uint32_t tMs);
  void end();

 private:
  GifReader gif_;
  uint16_t* src_ = nullptr;    // current frame, as decoded
  uint16_t* strip_ = nullptr;  // a band of the enlarged frame, pushed to the screen
  uint32_t* tmp_ = nullptr;    // one source row after vertical blending
  uint16_t* xi_ = nullptr;     // per output column: source column
  uint8_t* xf_ = nullptr;      // per output column: weight of the next source column (0..32)
  int outW_ = 0, outH_ = 0, left_ = 0, top_ = 0;
  int lastFrame_ = -1;
  int prevA_ = 0, prevB_ = 0;  // output columns the previous frame covered
};
