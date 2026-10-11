#pragma once

// Anti-aliased polygon fill and slanted ("racing") seven segment digits.
// Works on any LovyanGFX target (sprite or panel), does not read pixels back:
// edge pixels are mixed with the flat colour that is known to be underneath.

#include <math.h>
#include <string.h>
#include <stdint.h>

#ifndef LGFX_USE_V1
#define LGFX_USE_V1
#endif
#include <LovyanGFX.hpp>

struct Pt {
  float x, y;
};

// Drawing happens in a small tile buffer; everything is given in screen coordinates and shifted by this origin
inline int gOriginX = 0;
inline int gOriginY = 0;

static inline uint32_t mixRgb(uint32_t bg, uint32_t fg, uint32_t a) {  // a: 0..255
  uint32_t ia = 255 - a;
  uint32_t r = (((bg >> 16) & 0xFF) * ia + ((fg >> 16) & 0xFF) * a + 127) / 255;
  uint32_t g = (((bg >> 8) & 0xFF) * ia + ((fg >> 8) & 0xFF) * a + 127) / 255;
  uint32_t b = ((bg & 0xFF) * ia + (fg & 0xFF) * a + 127) / 255;
  return (r << 16) | (g << 8) | b;
}

constexpr int kAaMaxPts = 64;
constexpr int kAaMaxW = 704;

// Scan-converts a simple polygon (may be concave, even-odd rule) inside the rectangle [cx, cx+cw) x [cy, cy+ch).
// 4 sub-scanlines per pixel row with exact horizontal coverage. For every row it calls row(y, x0, acc, w):
// acc[i] is the coverage (0..256) of pixel x0 + i.
template <class Row>
static void aaScan(const Pt* p, int n, int cx, int cy, int cw, int ch, Row&& row) {
  float ymin = p[0].y, ymax = p[0].y, xmin = p[0].x, xmax = p[0].x;
  for (int i = 1; i < n; i++) {
    if (p[i].y < ymin) ymin = p[i].y;
    if (p[i].y > ymax) ymax = p[i].y;
    if (p[i].x < xmin) xmin = p[i].x;
    if (p[i].x > xmax) xmax = p[i].x;
  }
  int y0 = (int)floorf(ymin), y1 = (int)ceilf(ymax);
  int x0 = (int)floorf(xmin), x1 = (int)ceilf(xmax);
  if (y0 < cy) y0 = cy;
  if (y1 > cy + ch) y1 = cy + ch;
  if (x0 < cx) x0 = cx;
  if (x1 > cx + cw) x1 = cx + cw;
  if (x1 - x0 > kAaMaxW) x1 = x0 + kAaMaxW;
  if (y0 >= y1 || x0 >= x1) return;
  const int w = x1 - x0;

  uint16_t acc[kAaMaxW];
  for (int y = y0; y < y1; y++) {
    memset(acc, 0, w * sizeof(uint16_t));
    for (int s = 0; s < 4; s++) {
      const float sy = y + (s + 0.5f) * 0.25f;
      float xs[16];
      int k = 0;
      for (int i = 0; i < n && k < 16; i++) {
        const Pt& a = p[i];
        const Pt& b = p[(i + 1) % n];
        if ((a.y <= sy) != (b.y <= sy)) xs[k++] = a.x + (sy - a.y) * (b.x - a.x) / (b.y - a.y);
      }
      for (int i = 1; i < k; i++) {  // insertion sort, k is tiny
        float v = xs[i];
        int j = i - 1;
        while (j >= 0 && xs[j] > v) {
          xs[j + 1] = xs[j];
          j--;
        }
        xs[j + 1] = v;
      }
      for (int j = 0; j + 1 < k; j += 2) {
        float l = xs[j] < x0 ? (float)x0 : xs[j];
        float r = xs[j + 1] > x1 ? (float)x1 : xs[j + 1];
        if (r <= l) continue;
        int il = (int)l, ir = (int)r;
        if (il == ir) {
          acc[il - x0] += (uint16_t)((r - l) * 64.0f + 0.5f);
        } else {
          acc[il - x0] += (uint16_t)((il + 1 - l) * 64.0f + 0.5f);
          for (int m = il + 1; m < ir; m++) acc[m - x0] += 64;
          if (ir < x1) acc[ir - x0] += (uint16_t)((r - ir) * 64.0f + 0.5f);
        }
      }
    }
    row(y, x0, acc, w);
  }
}

// Anti-aliased fill of a simple polygon given in screen coordinates (shifted by the tile origin).
static void aaFill(lgfx::LovyanGFX& g, const Pt* screenPts, int n, uint32_t fg, uint32_t bg) {
  if (n > kAaMaxPts) return;
  Pt p[kAaMaxPts];
  for (int i = 0; i < n; i++) p[i] = {screenPts[i].x - gOriginX, screenPts[i].y - gOriginY};
  int32_t cx, cy, cw, ch;
  g.getClipRect(&cx, &cy, &cw, &ch);

  g.startWrite();
  aaScan(p, n, cx, cy, cw, ch, [&](int y, int x0, const uint16_t* acc, int w) {
    int run = -1;
    for (int x = 0; x <= w; x++) {
      uint16_t a = x < w ? acc[x] : 0;
      if (a >= 250) {
        if (run < 0) run = x;
        continue;
      }
      if (run >= 0) {
        g.writeFastHLine(x0 + run, y, x - run, fg);
        run = -1;
      }
      if (a > 3) g.writePixel(x0 + x, y, mixRgb(bg, fg, a > 255 ? 255 : a));
    }
  });
  g.endWrite();
}

// Parallelogram leaning right (top edge shifted by skew), (x, y) = top-left of the bottom-left corner box
static void aaPara(lgfx::LovyanGFX& g, float x, float y, float w, float h, float skew, uint32_t fg, uint32_t bg) {
  Pt p[4] = {{x + skew, y}, {x + skew + w, y}, {x + w, y + h}, {x, y + h}};
  aaFill(g, p, 4, fg, bg);
}

// ---------------------------------------------------------------------------
// Seven segment digits
// ---------------------------------------------------------------------------

namespace seg7 {

constexpr float kShear = 0.16f;  // how far the top leans right, relative to the height

static const uint8_t kMask[10] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F};  // a=1 b=2 c=4 d=8 e=16 f=32 g=64

static inline float width(float h) { return h * 0.56f; }
static inline float thick(float h) { return h * 0.15f; }
static inline float gapOf(float h) { return h * 0.035f; }
static inline float digitCell(float h) { return width(h) + h * 0.13f; }
static inline float dotCell(float h) { return thick(h) + h * 0.12f; }

struct Frame {
  float x, y, h;  // top-left of the unsheared box, height
  Pt at(float px, float py) const { return {x + px + (h - py) * kShear, y + py}; }
};

static void hseg(Pt* o, const Frame& f, float c0, float c1, float cy, float t) {
  const float hw = t * 0.5f;
  o[0] = f.at(c0, cy);
  o[1] = f.at(c0 + hw, cy - hw);
  o[2] = f.at(c1 - hw, cy - hw);
  o[3] = f.at(c1, cy);
  o[4] = f.at(c1 - hw, cy + hw);
  o[5] = f.at(c0 + hw, cy + hw);
}

static void vseg(Pt* o, const Frame& f, float cx, float c0, float c1, float t) {
  const float hw = t * 0.5f;
  o[0] = f.at(cx, c0);
  o[1] = f.at(cx + hw, c0 + hw);
  o[2] = f.at(cx + hw, c1 - hw);
  o[3] = f.at(cx, c1);
  o[4] = f.at(cx - hw, c1 - hw);
  o[5] = f.at(cx - hw, c0 + hw);
}

static void segment(Pt* o, const Frame& f, int s) {
  const float W = width(f.h), t = thick(f.h), gp = gapOf(f.h), hw = t * 0.5f, hh = f.h * 0.5f;
  switch (s) {
    case 0: hseg(o, f, hw + gp, W - hw - gp, hw, t); break;           // a
    case 1: vseg(o, f, W - hw, hw + gp, hh - gp, t); break;           // b
    case 2: vseg(o, f, W - hw, hh + gp, f.h - hw - gp, t); break;     // c
    case 3: hseg(o, f, hw + gp, W - hw - gp, f.h - hw, t); break;     // d
    case 4: vseg(o, f, hw, hh + gp, f.h - hw - gp, t); break;         // e
    case 5: vseg(o, f, hw, hw + gp, hh - gp, t); break;               // f
    default: hseg(o, f, hw + gp, W - hw - gp, hh, t); break;          // g
  }
}

// One cell: a digit (mask from the char), '-' or blank. Unlit segments are drawn in "ghost" colour.
static void digit(lgfx::LovyanGFX& g, float x, float y, float h, char c, uint32_t fg, uint32_t ghost, uint32_t bg) {
  uint8_t mask = 0;
  if (c >= '0' && c <= '9') mask = kMask[c - '0'];
  else if (c == '-') mask = 0x40;
  const Frame f{x, y, h};
  Pt p[6];
  for (int s = 0; s < 7; s++) {
    segment(p, f, s);
    aaFill(g, p, 6, (mask >> s) & 1 ? fg : ghost, bg);
  }
}

static void dot(lgfx::LovyanGFX& g, float x, float y, float h, bool lit, uint32_t fg, uint32_t ghost, uint32_t bg) {
  const Frame f{x, y, h};
  const float t = thick(h);
  Pt p[4] = {f.at(0, h - t), f.at(t, h - t), f.at(t, h), f.at(0, h)};
  aaFill(g, p, 4, lit ? fg : ghost, bg);
}

// Capital N as one concave polygon
static void letterN(lgfx::LovyanGFX& g, float x, float y, float h, uint32_t fg, uint32_t bg) {
  const Frame f{x, y, h};
  const float W = width(h), t = thick(h) * 1.05f, d = t * 1.9f;
  Pt p[10] = {f.at(0, 0),     f.at(t, 0),         f.at(W - t, h - d), f.at(W - t, 0), f.at(W, 0),
              f.at(W, h),     f.at(W - t, h),     f.at(t, d),         f.at(t, h),     f.at(0, h)};
  aaFill(g, p, 10, fg, bg);
}

// Width of a field template: '8' = digit cell, '.' = dot cell
static float fieldWidth(float h, const char* tmpl) {
  float w = 0;
  for (const char* c = tmpl; *c; c++) w += *c == '.' ? dotCell(h) : digitCell(h);
  return w - h * 0.13f + h * kShear;
}

// Right aligned fixed width field. tmpl like "8888" or "88.8", val has the same length (blank = ghost cell).
static void field(lgfx::LovyanGFX& g, float rightX, float y, float h, const char* tmpl, const char* val, uint32_t fg,
                  uint32_t ghost, uint32_t bg) {
  float x = rightX - fieldWidth(h, tmpl);
  for (int i = 0; tmpl[i]; i++) {
    if (tmpl[i] == '.') {
      dot(g, x, y, h, val[i] == '.', fg, ghost, bg);
      x += dotCell(h);
    } else {
      digit(g, x, y, h, val[i], fg, ghost, bg);
      x += digitCell(h);
    }
  }
}

}  // namespace seg7
