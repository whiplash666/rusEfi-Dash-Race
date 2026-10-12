#include "dash_ui.h"

#include <stdio.h>
#include <string.h>

#include "config.h"
#include "gfx_aa.h"

namespace {

constexpr int kW = 800;
constexpr int kH = 480;

// Palette
constexpr uint32_t C_BG = 0x08090C;
constexpr uint32_t C_CARD = 0x12151C;
constexpr uint32_t C_GHOST = 0x1D212B;
constexpr uint32_t C_UNLIT = 0x1A1D25;
constexpr uint32_t C_UNLIT_RED = 0x34100F;
constexpr uint32_t C_TEXT = 0xF4F6FA;
constexpr uint32_t C_DIM = 0x8B93A5;
constexpr uint32_t C_RED = 0xE5101B;
constexpr uint32_t C_RED_HOT = 0xFF2B1F;
constexpr uint32_t C_AMBER = 0xFFB000;
constexpr uint32_t C_ICE = 0x35B8FF;
constexpr uint32_t C_ORANGE = 0xFF7A1A;
constexpr uint32_t C_GREEN = 0x2EE08A;
constexpr uint32_t C_BAR_GREEN = 0x27E04B;

struct Rect {
  int x, y, w, h;
};

// Layout
constexpr Rect R_RPM = {14, 120, 248, 136};
constexpr Rect R_ECT = {14, 266, 248, 62};
constexpr Rect R_VBAT = {14, 340, 248, 62};
constexpr Rect R_GEAR = {272, 120, 256, 282};
constexpr Rect R_AFR = {538, 120, 248, 136};
constexpr Rect R_SPEED = {538, 266, 248, 136};
constexpr Rect R_FUEL = {14, 412, 470, 58};
constexpr Rect R_ODO = {496, 412, 290, 58};

constexpr float kCardSkew = 12;
constexpr float kStripSkew = 8;

// Tachometer bar
constexpr int kBarSegs = 56;
constexpr float kBarX = 14;
constexpr float kBarSkew = 16;
constexpr float kBarPitch = (772 - kBarSkew) / kBarSegs;
constexpr float kBarSegW = kBarPitch - 3.2f;
constexpr float kBarBase = 82;
constexpr float kBarHMin = 22;
constexpr float kBarHMax = 66;

// Gauges
constexpr int kEctSegs = 11;
constexpr int kVbatSegs = 11;
constexpr float kSmallDigitH = 40;  // digits of the two small cards
constexpr int kAfrHalf = 16;
constexpr int kFuelBlocks = 10;

constexpr float kGearH = 226;

const lgfx::IFont* const kLabelFont = &lgfx::fonts::Orbitron_Light_24;
const lgfx::IFont* const kSmallFont = &lgfx::fonts::DejaVu18;

void text(lgfx::LovyanGFX& g, const lgfx::IFont* font, const char* s, int x, int y, uint32_t color,
          lgfx::textdatum::textdatum_t datum = lgfx::textdatum::top_left) {
  g.setFont(font);
  g.setTextDatum(datum);
  g.setTextColor(color);
  g.drawString(s, x - gOriginX, y - gOriginY);
}

// Slanted card with a red edge on its left side
void card(lgfx::LovyanGFX& g, const Rect& r, float skew, uint32_t fill, uint32_t bg, uint32_t accent = C_RED) {
  aaPara(g, r.x, r.y, r.w - skew, r.h, skew, fill, bg);
  aaPara(g, r.x, r.y, 4, r.h, skew, accent, bg);
}

void degreeC(lgfx::LovyanGFX& g, int x, int y, uint32_t color, uint32_t bg) {  // x, y = top-left of the "°C" group
  g.fillCircle(x + 5, y + 5, 5, color);
  g.fillCircle(x + 5, y + 5, 2, bg);
  text(g, kLabelFont, "C", x + 14, y - 2, color);
}

inline uint32_t pack(char ch, uint32_t color) { return (uint8_t)ch | color << 8; }

}  // namespace

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------

bool DashUi::begin(lgfx::LovyanGFX* out) {
  out_ = out;
  tile_.setPsram(false);
  tile_.setColorDepth(16);
  bg_.setPsram(true);
  bg_.setColorDepth(16);
  if (!tile_.createSprite(kTileW, kTileH) || !bg_.createSprite(kW, kH)) return false;
  drawStatic();
  buildCells();
  bg_.pushSprite(out_, 0, 0);
  return true;
}

void DashUi::invalidate() {
  for (int i = 0; i < count_; i++) cells_[i].cur = 0xFFFFFFFF;
}

int DashUi::add(Kind kind, uint8_t group, float x, float y, float w, float h, float skew, uint32_t bg) {
  Cell& c = cells_[count_];
  c.kind = kind;
  c.group = group;
  c.x = x;
  c.y = y;
  c.w = w;
  c.h = h;
  c.skew = skew;
  c.bg = bg;
  c.cur = 0xFFFFFFFF;
  c.want = 0xFFFFFFFF;
  float bw = w + skew, bh = h;
  if (kind == K_DIGIT || kind == K_GEAR) {
    bw = seg7::width(h) + h * seg7::kShear;
  } else if (kind == K_DOT) {
    bw = seg7::thick(h) + h * seg7::kShear;
  }
  c.r = {(int)floorf(x) - 1, (int)floorf(y) - 1, (int)ceilf(bw) + 3, (int)ceilf(bh) + 3};
  return count_++;
}

int DashUi::addField(uint8_t group, const char* tmpl, float rightX, float y, float h) {
  const int first = count_;
  float x = rightX - seg7::fieldWidth(h, tmpl);
  for (int i = 0; tmpl[i]; i++) {
    if (tmpl[i] == '.') {
      add(K_DOT, group, x, y, 0, h, 0, C_CARD);
      x += seg7::dotCell(h);
    } else {
      add(K_DIGIT, group, x, y, 0, h, 0, C_CARD);
      x += seg7::digitCell(h);
    }
  }
  return first;
}

void DashUi::setField(int first, const char* tmpl, const char* val, uint32_t color) {
  for (int i = 0; tmpl[i]; i++) {
    cells_[first + i].want = tmpl[i] == '.' ? ((val[i] == '.' ? 1u : 0u) | color << 8) : pack(val[i], color);
  }
}

void DashUi::buildCells() {
  count_ = 0;

  idx_.bar = count_;
  for (int i = 0; i < kBarSegs; i++) {
    const float h = kBarHMin + (kBarHMax - kBarHMin) * i / (kBarSegs - 1);
    add(K_PARA, G_BAR, kBarX + i * kBarPitch, kBarBase - h, kBarSegW, h, kBarSkew * h / kBarHMax, C_BG);
  }

  idx_.rpm = addField(G_RPM, "88888", R_RPM.x + R_RPM.w - kCardSkew - 16, R_RPM.y + 40, 60);

  idx_.ect = addField(G_ECT, "888", R_ECT.x + R_ECT.w - kCardSkew - 46, R_ECT.y + 11, kSmallDigitH);
  idx_.ectg = count_;
  for (int i = 0; i < kEctSegs; i++) add(K_PARA, G_ECTG, R_ECT.x + 22 + i * 7.0f, R_ECT.y + 40, 4.8f, 10, 3, C_CARD);

  idx_.vbat = addField(G_VBAT, "88.8", R_VBAT.x + R_VBAT.w - kCardSkew - 30, R_VBAT.y + 11, kSmallDigitH);
  idx_.vbatg = count_;
  for (int i = 0; i < kVbatSegs; i++) add(K_PARA, G_VBATG, R_VBAT.x + 22 + i * 7.0f, R_VBAT.y + 40, 4.8f, 10, 3, C_CARD);

  idx_.gear = add(K_GEAR, G_GEAR, 0, R_GEAR.y + 46, 0, kGearH, 0, C_CARD);
  {
    Cell& c = cells_[idx_.gear];
    c.x = R_GEAR.x + R_GEAR.w / 2 - (seg7::width(kGearH) + kGearH * seg7::kShear) * 0.5f;
    c.r.x = (int)floorf(c.x) - 1;
  }
  idx_.label = add(K_GEARLABEL, G_GEAR, 0, 0, 0, 0, 0, C_CARD);
  cells_[idx_.label].r = {R_GEAR.x + R_GEAR.w / 2 - 90, R_GEAR.y + 8, 180, 34};

  idx_.afr = addField(G_AFR, "88.8", R_AFR.x + R_AFR.w - kCardSkew - 16, R_AFR.y + 36, 60);
  idx_.afrg = count_;
  for (int i = 0; i < 2 * kAfrHalf; i++) add(K_PARA, G_AFRG, R_AFR.x + 38 + i * 6.4f, R_AFR.y + 118, 4.4f, 13, 4, C_CARD);
  idx_.afrMark = add(K_PARA, G_AFRG, R_AFR.x + 38 + kAfrHalf * 6.4f - 2.5f, R_AFR.y + 112, 3, 25, 4, C_CARD);

  idx_.speed = addField(G_SPEED, "888", R_SPEED.x + R_SPEED.w - kCardSkew - 16, R_SPEED.y + 38, 88);

  idx_.fuelb = count_;
  for (int i = 0; i < kFuelBlocks; i++) add(K_PARA, G_FUELB, R_FUEL.x + 112 + i * 22, R_FUEL.y + 14, 14, 30, 7, C_CARD);
  idx_.fuel = addField(G_FUEL, "888", R_FUEL.x + R_FUEL.w - kStripSkew - 44, R_FUEL.y + 12, 34);

  idx_.odo = addField(G_ODO, "888888", R_ODO.x + R_ODO.w - kStripSkew - 56, R_ODO.y + 12, 34);

  invalidate();
}

// ---------------------------------------------------------------------------
// Static layer
// ---------------------------------------------------------------------------

void DashUi::drawStatic() {
  lgfx::LGFX_Sprite& g = bg_;
  g.fillScreen((uint32_t)C_BG);

  // tachometer scale under the bar
  for (int k = 0; k * 1000 <= RPM_MAX; k++) {
    float x = kBarX + (float)k * 1000 / RPM_MAX * kBarSegs * kBarPitch + kBarSegW * 0.5f + 2;
    char s[4];
    snprintf(s, sizeof s, "%d", k);
    text(g, kSmallFont, s, (int)x, 88, k * 1000 >= RPM_REDLINE ? C_RED_HOT : C_DIM, lgfx::textdatum::top_center);
  }

  card(g, R_RPM, kCardSkew, C_CARD, C_BG);
  card(g, R_ECT, kCardSkew, C_CARD, C_BG);
  card(g, R_VBAT, kCardSkew, C_CARD, C_BG);
  card(g, R_AFR, kCardSkew, C_CARD, C_BG);
  card(g, R_SPEED, kCardSkew, C_CARD, C_BG);
  card(g, R_FUEL, kStripSkew, C_CARD, C_BG);
  card(g, R_ODO, kStripSkew, C_CARD, C_BG);

  // gear: red framed card
  aaPara(g, R_GEAR.x, R_GEAR.y, R_GEAR.w - 20, R_GEAR.h, 20, C_RED, C_BG);
  aaPara(g, R_GEAR.x + 3, R_GEAR.y + 3, R_GEAR.w - 20 - 6, R_GEAR.h - 6, 20 - 6 * 20.0f / R_GEAR.h, C_CARD, C_RED);

  text(g, kLabelFont, "RPM", R_RPM.x + 30, R_RPM.y + 8, C_DIM);
  text(g, kSmallFont, "r/min", R_RPM.x + R_RPM.w - kCardSkew - 12, R_RPM.y + R_RPM.h - 28, C_DIM, lgfx::textdatum::top_right);

  text(g, kSmallFont, "COOLANT", R_ECT.x + 22, R_ECT.y + 5, C_DIM);
  degreeC(g, R_ECT.x + R_ECT.w - kCardSkew - 40, R_ECT.y + 24, C_DIM, C_CARD);

  text(g, kSmallFont, "VBAT", R_VBAT.x + 22, R_VBAT.y + 5, C_DIM);
  text(g, kLabelFont, "V", R_VBAT.x + R_VBAT.w - kCardSkew - 24, R_VBAT.y + 20, C_DIM);

  text(g, kLabelFont, "AFR", R_AFR.x + 30, R_AFR.y + 8, C_DIM);
  text(g, kSmallFont, "RICH", R_AFR.x + 30, R_AFR.y + 99, C_ORANGE);
  text(g, kSmallFont, "LEAN", R_AFR.x + R_AFR.w - kCardSkew - 12, R_AFR.y + 99, C_ICE, lgfx::textdatum::top_right);

  text(g, kLabelFont, "SPEED", R_SPEED.x + 30, R_SPEED.y + 8, C_DIM);
  text(g, kLabelFont, "km/h", R_SPEED.x + R_SPEED.w - kCardSkew - 14, R_SPEED.y + 8, C_DIM, lgfx::textdatum::top_right);

  text(g, kLabelFont, "FUEL", R_FUEL.x + 26, R_FUEL.y + 17, C_DIM);
  text(g, kLabelFont, "%", R_FUEL.x + R_FUEL.w - kStripSkew - 34, R_FUEL.y + 17, C_DIM);

  text(g, kLabelFont, "ODO", R_ODO.x + 26, R_ODO.y + 17, C_DIM);
  text(g, kLabelFont, "km", R_ODO.x + R_ODO.w - kStripSkew - 48, R_ODO.y + 17, C_DIM);
}

// ---------------------------------------------------------------------------
// Update: work out the wanted state of every cell, redraw what changed
// ---------------------------------------------------------------------------

void DashUi::update(const DashData& d, uint32_t now) {
  const bool a = d.alive;
  const bool blink = (now / 400) & 1;
  const bool flash = (now / 70) & 1;
  const bool shift = a && d.rpm >= RPM_SHIFT;
  const uint32_t dim = C_DIM;
  char v[12];

  // --- tachometer bar
  int lit = a ? (d.rpm * kBarSegs + RPM_MAX / 2) / RPM_MAX : 0;
  if (lit > kBarSegs) lit = kBarSegs;
  for (int i = 0; i < kBarSegs; i++) {
    const float rpmAt = (i + 0.5f) * RPM_MAX / kBarSegs;
    const bool red = rpmAt >= RPM_REDLINE;
    const uint32_t on = red ? C_RED_HOT : rpmAt >= RPM_GREEN_FROM ? C_BAR_GREEN : C_TEXT;
    const uint32_t off = red ? C_UNLIT_RED : C_UNLIT;
    cells_[idx_.bar + i].want = shift ? (flash ? C_RED_HOT : off) : (i < lit ? on : off);
  }

  // --- rpm
  if (a) snprintf(v, sizeof v, "%5d", (d.rpm + 5) / 10 * 10);
  else strcpy(v, "-----");
  setField(idx_.rpm, "88888", v, a ? C_TEXT : dim);

  // --- coolant
  const int t = d.coolantC;
  uint32_t col = C_TEXT;
  if (t < COOLANT_COLD_C) col = C_ICE;
  else if (t >= COOLANT_CRIT_C) col = blink ? C_RED_HOT : C_RED;
  else if (t >= COOLANT_WARN_C) col = C_AMBER;
  if (a) snprintf(v, sizeof v, "%3d", t < 0 ? 0 : t > 999 ? 999 : t);
  else strcpy(v, "---");
  setField(idx_.ect, "888", v, a ? col : dim);
  for (int i = 0; i < kEctSegs; i++) {
    const float at = COOLANT_MIN_C + (i + 0.5f) * (COOLANT_MAX_C - COOLANT_MIN_C) / kEctSegs;
    const uint32_t on = at < COOLANT_COLD_C ? C_ICE : at < COOLANT_WARN_C ? C_TEXT : at < COOLANT_CRIT_C ? C_AMBER : C_RED_HOT;
    cells_[idx_.ectg + i].want = a && at <= t ? on : C_UNLIT;
  }

  // --- battery
  const bool vOk = a && d.vbat > 0.5f;
  if (vOk) snprintf(v, sizeof v, "%4.1f", d.vbat > 99.9f ? 99.9f : d.vbat);
  else strcpy(v, "--.-");
  uint32_t vcol = C_TEXT;
  const bool running = a && d.rpm >= VBAT_RUNNING_RPM;
  if (d.vbat < VBAT_CRIT_LOW_V || d.vbat > VBAT_HIGH_V || (running && d.vbat < VBAT_CHARGE_MIN_V)) vcol = C_RED_HOT;
  else if (d.vbat < VBAT_WARN_LOW_V) vcol = C_AMBER;
  setField(idx_.vbat, "88.8", v, vOk ? vcol : dim);
  for (int i = 0; i < kVbatSegs; i++) {
    const float at = VBAT_MIN_V + (i + 0.5f) * (VBAT_MAX_V - VBAT_MIN_V) / kVbatSegs;
    cells_[idx_.vbatg + i].want = vOk && at <= d.vbat ? vcol : C_UNLIT;
  }

  // --- gear
  const bool gearOk = a && d.gear >= 0 && d.gear <= 9;
  if (a && d.gear == 0) cells_[idx_.gear].want = pack('N', C_GREEN);
  else cells_[idx_.gear].want = pack(gearOk ? '0' + d.gear : '-', a ? (shift ? C_RED_HOT : C_TEXT) : dim);
  cells_[idx_.label].want = a ? 1 : (blink ? 2 : 0);

  // --- AFR
  const bool afrOk = a && d.afr > 0;
  if (afrOk) snprintf(v, sizeof v, "%4.1f", d.afr > 99.9f ? 99.9f : d.afr);
  else strcpy(v, "--.-");
  setField(idx_.afr, "88.8", v, afrOk ? C_TEXT : dim);
  const float dev = afrOk ? (d.afr - STOICH_AFR) / AFR_BAR_SPAN * kAfrHalf : 0;  // segments, + = lean
  for (int i = -kAfrHalf; i < kAfrHalf; i++) {
    uint32_t c = C_UNLIT;
    if (afrOk) {
      if (i >= 0 && dev > i) c = C_ICE;
      if (i < 0 && -dev > -i - 1) c = C_ORANGE;
    }
    cells_[idx_.afrg + i + kAfrHalf].want = c;
  }
  cells_[idx_.afrMark].want = C_TEXT;

  // --- speed
  if (a) snprintf(v, sizeof v, "%3d", d.speedKmh > 999 ? 999 : d.speedKmh);
  else strcpy(v, "---");
  setField(idx_.speed, "888", v, a ? C_TEXT : dim);

  // --- fuel
  const int pct = d.fuelPct < 0 ? 0 : d.fuelPct > 100 ? 100 : (int)(d.fuelPct + 0.5f);
  const bool low = a && pct <= FUEL_LOW_PCT;
  uint32_t fuelOn = pct <= FUEL_LOW_PCT ? C_RED_HOT : pct <= 30 ? C_AMBER : C_TEXT;
  if (low && blink) fuelOn = C_UNLIT_RED;
  const int blocks = (pct + 5) / 10;
  for (int i = 0; i < kFuelBlocks; i++) cells_[idx_.fuelb + i].want = a && i < blocks ? fuelOn : C_UNLIT;
  if (a) snprintf(v, sizeof v, "%3d", pct);
  else strcpy(v, "---");
  setField(idx_.fuel, "888", v, a ? fuelOn : dim);

  // --- odometer
  snprintf(v, sizeof v, "%6lu", (unsigned long)(d.odoKm > 999999 ? 999999 : d.odoKm));
  setField(idx_.odo, "888888", v, C_TEXT);

  // --- redraw what changed, one rectangle per group
  Rect dirty[G_COUNT];
  bool has[G_COUNT] = {};
  for (int i = 0; i < count_; i++) {
    Cell& c = cells_[i];
    if (c.want == c.cur) continue;
    c.cur = c.want;
    Rect& r = dirty[c.group];
    if (!has[c.group]) {
      r = {c.r.x, c.r.y, c.r.w, c.r.h};
      has[c.group] = true;
    } else {
      const int x1 = r.x + r.w > c.r.x + c.r.w ? r.x + r.w : c.r.x + c.r.w;
      const int y1 = r.y + r.h > c.r.y + c.r.h ? r.y + r.h : c.r.y + c.r.h;
      if (c.r.x < r.x) r.x = c.r.x;
      if (c.r.y < r.y) r.y = c.r.y;
      r.w = x1 - r.x;
      r.h = y1 - r.y;
    }
  }
  for (int g = 0; g < G_COUNT; g++) {
    if (has[g]) flush({dirty[g].x, dirty[g].y, dirty[g].w, dirty[g].h});
  }
}

// Compose and push one screen rectangle, tile by tile
void DashUi::flush(const Rect& r) {
  const Rect scr = {0, 0, kW, kH};
  const int x0 = r.x < scr.x ? scr.x : r.x, y0 = r.y < scr.y ? scr.y : r.y;
  const int x1 = r.x + r.w > kW ? kW : r.x + r.w, y1 = r.y + r.h > kH ? kH : r.y + r.h;

  const uint16_t* src = (const uint16_t*)bg_.getBuffer();
  uint16_t* dst = (uint16_t*)tile_.getBuffer();

  for (int ty = y0; ty < y1; ty += kTileH) {
    for (int tx = x0; tx < x1; tx += kTileW) {
      const int tw = x1 - tx < kTileW ? x1 - tx : kTileW;
      const int th = y1 - ty < kTileH ? y1 - ty : kTileH;

      for (int row = 0; row < th; row++) memcpy(dst + row * kTileW, src + (ty + row) * kW + tx, tw * sizeof(uint16_t));

      gOriginX = tx;
      gOriginY = ty;
      tile_.setClipRect(0, 0, tw, th);
      for (int i = 0; i < count_; i++) {
        const Cell& c = cells_[i];
        if (c.r.x < tx + tw && c.r.x + c.r.w > tx && c.r.y < ty + th && c.r.y + c.r.h > ty) drawCell(c);
      }
      tile_.clearClipRect();
      gOriginX = gOriginY = 0;

      out_->setClipRect(tx, ty, tw, th);
      tile_.pushSprite(out_, tx, ty);
      out_->clearClipRect();
    }
  }
}

void DashUi::drawCell(const Cell& c) {
  const char ch = (char)(c.cur & 0xFF);
  const uint32_t color = c.cur >> 8;
  switch (c.kind) {
    case K_PARA:
      aaPara(tile_, c.x, c.y, c.w, c.h, c.skew, c.cur, c.bg);
      break;
    case K_DIGIT:
      seg7::digit(tile_, c.x, c.y, c.h, ch, color, C_GHOST, c.bg);
      break;
    case K_DOT:
      seg7::dot(tile_, c.x, c.y, c.h, c.cur & 1, color, C_GHOST, c.bg);
      break;
    case K_GEAR:
      if (ch == 'N') seg7::letterN(tile_, c.x, c.y, c.h, color, c.bg);
      else seg7::digit(tile_, c.x, c.y, c.h, ch, color, C_GHOST, c.bg);
      break;
    case K_GEARLABEL:
      if (c.cur == 1) text(tile_, kLabelFont, "GEAR", c.r.x + c.r.w / 2, c.r.y + 4, C_DIM, lgfx::textdatum::top_center);
      else if (c.cur == 2) text(tile_, kLabelFont, "NO ECU", c.r.x + c.r.w / 2, c.r.y + 4, C_RED_HOT, lgfx::textdatum::top_center);
      break;
  }
}
