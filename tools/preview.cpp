// Host-side preview: renders the dash into PNG-ready raw files, no hardware needed.
// Build with tools/build_preview.sh
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <cstdio>
#include <cstdlib>
#include "../dash_ui.h"
#include "../config.h"

static void dump(lgfx::LGFX_Sprite& s, const char* path) {
  FILE* f = fopen(path, "wb");
  for (int y = 0; y < s.height(); y++)
    for (int x = 0; x < s.width(); x++) {
      uint32_t p = s.readPixel(x, y);  // raw RGB565
      uint8_t rgb[3] = {(uint8_t)(((p >> 11) & 31) * 255 / 31), (uint8_t)(((p >> 5) & 63) * 255 / 63), (uint8_t)((p & 31) * 255 / 31)};
      fwrite(rgb, 1, 3, f);
    }
  fclose(f);
}

struct Scene { const char* name; DashData d; uint32_t now; };

int main(int argc, char** argv) {
  const char* dir = argc > 1 ? argv[1] : ".";
  static lgfx::LGFX_Sprite screen;
  screen.setColorDepth(16);
  screen.createSprite(800, 480);
  static DashUi ui;
  if (!ui.begin(&screen)) { puts("begin failed"); return 1; }

  auto mk = [](bool alive, int rpm, int spd, int clt, float afr, int gear, float fuel, uint32_t odo) {
    DashData d; d.alive = alive; d.rpm = rpm; d.speedKmh = spd; d.coolantC = clt; d.afr = afr; d.gear = gear; d.fuelPct = fuel; d.odoKm = odo; return d; };
  Scene scenes[] = {
    {"idle",   mk(true,  1350,   0,  58, 14.7f, 0, 100, 12345), 0},
    {"cruise", mk(true,  6850, 112,  92, 14.4f, 4,  62, 12388), 0},
    {"attack", mk(true,  9300, 187,  98, 12.6f, 3,  38, 12391), 0},
    {"shift",  mk(true, 11700, 231, 100, 12.2f, 5,  12, 12399), 70},
    {"hot",    mk(true,  4200,  60, 118, 16.4f, 2,  8,  99999), 0},
    {"noecu",  mk(false,    0,   0,   0,   0.f, -1, 0,  12345), 0},
  };
  for (auto& s : scenes) {
    ui.invalidate();
    ui.update(s.d, s.now);
    char path[256];
    snprintf(path, sizeof path, "%s/%s.rgb", dir, s.name);
    dump(screen, path);
    printf("wrote %s\n", path);
  }
  return 0;
}
