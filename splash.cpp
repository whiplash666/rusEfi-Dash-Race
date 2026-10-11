#include "splash.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#if defined(ESP_PLATFORM)
#include <esp_heap_caps.h>
#endif

#include "logo_gif.h"

namespace {

constexpr float kScale = 1.6f;      // the GIF is 237x269, the screen 800x480
constexpr int kBandRows = 48;       // rows scaled and pushed at a time
constexpr int kScreenW = 800;
constexpr int kScreenH = 480;

void* allocBuf(size_t bytes) {
#if defined(ESP_PLATFORM)
  void* p = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  return p ? p : heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
  return malloc(bytes);
#endif
}

// RGB565 with the green channel moved up, so one multiplication blends all three channels
inline uint32_t expand(uint32_t p) { return (p | p << 16) & 0x07E0F81F; }
inline uint16_t compact(uint32_t e) { return (uint16_t)(e | e >> 16); }
inline uint32_t blend(uint32_t a, uint32_t b, uint32_t w) {  // w = 0..32, weight of b
  return (((b - a) * w >> 5) + a) & 0x07E0F81F;
}

}  // namespace

bool Splash::begin() {
  end();
  if (!gif_.open(kLogoGif, kLogoGifSize)) return false;
  const int w = gif_.width(), h = gif_.height();
  outW_ = (int)(w * kScale + 0.5f);
  outH_ = (int)(h * kScale + 0.5f);
  left_ = (kScreenW - outW_) / 2;
  top_ = (kScreenH - outH_) / 2;

  src_ = (uint16_t*)allocBuf((size_t)w * h * sizeof(uint16_t));
  strip_ = (uint16_t*)allocBuf((size_t)outW_ * kBandRows * sizeof(uint16_t));
  tmp_ = (uint32_t*)allocBuf((size_t)w * sizeof(uint32_t));
  xi_ = (uint16_t*)allocBuf((size_t)outW_ * sizeof(uint16_t));
  xf_ = (uint8_t*)allocBuf((size_t)outW_);
  if (!src_ || !strip_ || !tmp_ || !xi_ || !xf_) {
    end();
    return false;
  }

  for (int ox = 0; ox < outW_; ox++) {
    float s = (ox + 0.5f) / kScale - 0.5f;
    if (s < 0) s = 0;
    int x0 = (int)s;
    if (x0 > w - 1) x0 = w - 1;
    xi_[ox] = (uint16_t)x0;
    xf_[ox] = x0 >= w - 1 ? 0 : (uint8_t)((s - x0) * 32.0f + 0.5f);
  }
  lastFrame_ = -1;
  prevA_ = prevB_ = 0;
  return true;
}

void Splash::end() {
  free(src_);
  free(strip_);
  free(tmp_);
  free(xi_);
  free(xf_);
  src_ = strip_ = nullptr;
  tmp_ = nullptr;
  xi_ = nullptr;
  xf_ = nullptr;
}

void Splash::draw(lgfx::LovyanGFX& out, uint32_t t) {
  if (!src_) return;
  const int n = gif_.frames();
  int k = 0;
  uint32_t acc = 0;  // frame durations come from the file
  for (; k < n - 1; k++) {
    acc += gif_.delayMs(k);
    if (t < acc) break;
  }
  if (k == lastFrame_) return;
  lastFrame_ = k;

  int minX, maxX;
  if (!gif_.decode(k, src_, &minX, &maxX)) return;
  const int w = gif_.width(), h = gif_.height();

  // output columns this frame needs, and the ones the previous frame left lit
  int a = 0, b = 0;
  if (maxX >= 0) {
    a = (int)floorf(minX * kScale) - 2;
    b = (int)ceilf((maxX + 1) * kScale) + 2;
    if (a < 0) a = 0;
    if (b > outW_) b = outW_;
  }
  const bool hasCur = b > a, hasPrev = prevB_ > prevA_;
  int ca = a, cb = b;
  if (hasCur && hasPrev) {
    ca = a < prevA_ ? a : prevA_;
    cb = b > prevB_ ? b : prevB_;
  } else if (hasPrev) {
    ca = prevA_;
    cb = prevB_;
  }
  prevA_ = a;
  prevB_ = b;
  if (cb <= ca) return;
  const int cw = cb - ca;

  for (int oy0 = 0; oy0 < outH_; oy0 += kBandRows) {
    const int rows = outH_ - oy0 < kBandRows ? outH_ - oy0 : kBandRows;
    for (int r = 0; r < rows; r++) {
      float sy = (oy0 + r + 0.5f) / kScale - 0.5f;
      if (sy < 0) sy = 0;
      int y0 = (int)sy;
      if (y0 > h - 1) y0 = h - 1;
      const int y1 = y0 + 1 < h ? y0 + 1 : h - 1;
      const uint32_t fy = y0 >= h - 1 ? 0 : (uint32_t)((sy - y0) * 32.0f + 0.5f);
      const uint16_t* r0 = src_ + y0 * w;
      const uint16_t* r1 = src_ + y1 * w;

      // vertical blend of the source columns this output row reads
      const int sx0 = xi_[ca], sx1 = xi_[cb - 1] + 1 < w ? xi_[cb - 1] + 1 : w - 1;
      for (int x = sx0; x <= sx1; x++) tmp_[x] = r0[x] == r1[x] ? expand(r0[x]) : blend(expand(r0[x]), expand(r1[x]), fy);

      uint16_t* o = strip_ + r * cw;
      for (int i = 0; i < cw; i++) {
        const int ox = ca + i;
        const int x0 = xi_[ox];
        const uint32_t p0 = tmp_[x0], p1 = tmp_[x0 + 1 < w ? x0 + 1 : x0];
        o[i] = compact(p0 == p1 ? p0 : blend(p0, p1, xf_[ox]));
      }
    }
    out.pushImage(left_ + ca, top_ + oy0, cw, rows, (const lgfx::rgb565_t*)strip_);
  }
}
