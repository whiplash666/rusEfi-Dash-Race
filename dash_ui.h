#pragma once

#ifndef LGFX_USE_V1
#define LGFX_USE_V1
#endif
#include <LovyanGFX.hpp>

#include "dash_data.h"

// Racing style dash for an 800x480 screen.
//
// The static background lives in a PSRAM sprite. The picture is split into small "cells" (one bar segment, one
// digit, ...). Each frame only the cells whose state changed are redrawn: the area under them is copied from the
// background into a small tile buffer in internal RAM, every cell touching the tile is drawn there, and the tile is
// pushed to `out`. PSRAM is slow and the panel scan-out already eats most of its bandwidth, so touching it as
// little as possible is what keeps the frame rate up.
class DashUi {
 public:
  bool begin(lgfx::LovyanGFX* out);
  void update(const DashData& d, uint32_t nowMs);
  void invalidate();  // redraw every cell on the next update

 private:
  struct Rect {
    int x, y, w, h;
  };
  enum Kind : uint8_t { K_PARA, K_DIGIT, K_DOT, K_GEAR, K_GEARLABEL };
  enum Group : uint8_t { G_BAR, G_RPM, G_ECT, G_ECTG, G_VBAT, G_VBATG, G_GEAR, G_AFR, G_AFRG, G_SPEED, G_FUEL, G_FUELB, G_ODO, G_COUNT };
  struct Cell {
    Rect r;  // bounding box on screen
    Kind kind;
    uint8_t group;
    float x, y, w, h, skew;
    uint32_t bg;
    uint32_t cur, want;
  };
  struct Index {
    int bar, rpm, ect, ectg, vbat, vbatg, gear, label, afr, afrg, afrMark, speed, fuel, fuelb, odo;
  };

  static constexpr int kMaxCells = 200;
  static constexpr int kTileW = 256;
  static constexpr int kTileH = 240;

  void drawStatic();
  void buildCells();
  int add(Kind kind, uint8_t group, float x, float y, float w, float h, float skew, uint32_t bg);
  int addField(uint8_t group, const char* tmpl, float rightX, float y, float h);
  void setField(int first, const char* tmpl, const char* val, uint32_t color);
  void flush(const Rect& r);
  void drawCell(const Cell& c);

  lgfx::LovyanGFX* out_ = nullptr;
  lgfx::LGFX_Sprite tile_;  // internal RAM
  lgfx::LGFX_Sprite bg_;    // PSRAM
  Cell cells_[kMaxCells];
  int count_ = 0;
  Index idx_{};
};
