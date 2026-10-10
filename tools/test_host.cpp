// Host tests: incremental redraw equals a full redraw, odometer maths.
#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include "../dash_ui.h"
#include "../odometer_core.h"

static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL: " __VA_ARGS__); printf("\n"); fails++; } } while (0)

static bool same(lgfx::LGFX_Sprite& a, lgfx::LGFX_Sprite& b) {
  return !memcmp(a.getBuffer(), b.getBuffer(), 800 * 480 * 2);
}

int main() {
  // 1. incremental updates give the same picture as drawing the final state from scratch
  static lgfx::LGFX_Sprite s1, s2;
  for (auto* s : {&s1, &s2}) { s->setColorDepth(16); s->createSprite(800, 480); }
  static DashUi u1, u2;
  u1.begin(&s1); u2.begin(&s2);
  DashData d; d.alive = true; d.gear = 0; d.coolantC = 60; d.fuelPct = 50; d.afr = 14.7f;
  uint32_t now = 0;
  for (int i = 0; i < 400; i++) {
    now += 33;
    d.rpm = (uint16_t)(7000 + 7000 * sin(i * 0.07));
    d.speedKmh = i % 250;
    d.gear = 1 + (i / 60) % 6;
    d.coolantC = 50 + i / 5;
    d.afr = 11.0f + (i % 70) / 10.0f;
    d.fuelPct = 100 - i / 4;
    d.odoKm = 1000 + i;
    d.vbat = 10.0f + (i % 60) / 10.0f;
    d.alive = i < 380;
    u1.update(d, now);
  }
  u2.update(d, now);  // fresh UI, one frame
  CHECK(same(s1, s2), "incremental redraw differs from full redraw");

  // 2. odometer: 100 km/h for 36 s = 1 km (+0.5 km/h bias)
  OdometerCore o; o.begin(5000000);
  for (uint32_t t = 0; t <= 36000; t += 20) o.onSpeed(t, 100);
  double km = (o.meters() - 5000000) / 1000.0;
  CHECK(fabs(km - 1.0 * 100.5 / 100) < 0.01, "odometer distance %.4f km", km);
  // a long gap is not counted
  uint64_t before = o.meters();
  o.onSpeed(36000 + 5000, 100);
  CHECK(o.meters() == before, "gap counted");
  // save when stopped after 50 m, and only then
  OdometerCore p; p.begin(0);
  bool saved = false;
  for (uint32_t t = 0; t < 200000 && !saved; t += 20) saved = p.onSpeed(t, 36);  // ~10 m/s
  CHECK(saved && p.meters() >= 1000 && p.meters() < 1020, "riding save at %llu m", (unsigned long long)p.meters());
  p.takeForSave();
  OdometerCore q; q.begin(0);
  bool early = false;
  for (uint32_t t = 0; t < 2000; t += 20) early |= q.onSpeed(t, 36);   // 20 m, riding
  CHECK(!early, "saved too early");
  bool stopSave = q.onSpeed(2020, 0);
  CHECK(!stopSave, "saved with only %llu m", (unsigned long long)q.meters());
  for (uint32_t t = 2040; t < 6000; t += 20) q.onSpeed(t, 36);
  CHECK(q.onSpeed(6020, 0), "no save when stopped after >50 m");

  printf(fails ? "%d FAILED\n" : "all ok\n", fails);
  return fails != 0;
}
