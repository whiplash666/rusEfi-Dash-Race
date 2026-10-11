// Host-side preview of the start-up logo: writes raw frames, build_preview.sh turns them into PNG and GIF.
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <chrono>
#include <cstdio>
#include "../splash.h"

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

int main(int argc, char** argv) {
  const char* dir = argc > 1 ? argv[1] : ".";
  static lgfx::LGFX_Sprite screen;
  screen.setColorDepth(16);
  screen.createSprite(800, 480);
  screen.fillScreen(0x000000u);

  Splash splash;
  if (!splash.begin()) { puts("begin failed"); return 1; }

  double worst = 0, sum = 0;
  int frames = 0, saved = 0;
  for (uint32_t t = 0; t <= Splash::kDurationMs; t += 33) {
    auto t0 = std::chrono::steady_clock::now();
    splash.draw(screen, t);
    double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    sum += ms; frames++; if (ms > worst) worst = ms;
    for (uint32_t st : {0u, 600u, 1100u, 1500u, 1600u, 2000u, 2600u, 3400u}) {
      if (t <= st && st < t + 33) {
        char sp[256];
        snprintf(sp, sizeof sp, "%s/still_%04u.rgb", dir, (unsigned)st);
        dump(screen, sp);
      }
    }
    if (frames % 2 == 1) {
      char path[256];
      snprintf(path, sizeof path, "%s/frame_%03d.rgb", dir, saved++);
      dump(screen, path);
    }
  }
  splash.draw(screen, Splash::kDurationMs);
  char path[256];
  snprintf(path, sizeof path, "%s/final.rgb", dir);
  dump(screen, path);
  printf("%d frames, avg %.2f ms, worst %.2f ms on this PC\n", frames, sum / frames, worst);
  return 0;
}
