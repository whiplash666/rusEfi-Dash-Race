// Aprilia racing dash: Guition JC8048W550C (ESP32-S3), data from a rusEFI Micro ECU over CAN.

#include "board_jc8048w550c.h"
#include "can_rx.h"
#include "config.h"
#include "dash_ui.h"
#include "odometer.h"
#include "splash.h"

static LGFX_JC8048W550C display;
static DashUi ui;

constexpr uint8_t kBacklight = 255;
constexpr uint32_t kFramePeriodMs = 33;

static void fadeBacklight(int from, int to, uint32_t ms) {
  constexpr int steps = 12;
  for (int i = 1; i <= steps; i++) {
    ledcWrite(LCD_PIN_BACKLIGHT, from + (to - from) * i / steps);
    delay(ms / steps);
  }
}

// Animated logo on a black screen, then the backlight fades out so the dash can be drawn unseen
static void playLogo() {
  Splash splash;
  if (!splash.begin()) return;  // not enough memory: just skip it
  ledcWrite(LCD_PIN_BACKLIGHT, kBacklight);
#if DASH_STATS
  uint32_t worstUs = 0;
#endif
  for (uint32_t t0 = millis(), t = 0; t < Splash::kDurationMs; t = millis() - t0) {
    const uint32_t f0 = micros();
    splash.draw(display, t);
#if DASH_STATS
    const uint32_t us = micros() - f0;
    if (us > worstUs) worstUs = us;
#endif
    const uint32_t spent = (micros() - f0) / 1000;
    if (spent < kFramePeriodMs) delay(kFramePeriodMs - spent);
  }
  splash.draw(display, Splash::kDurationMs);
#if DASH_STATS
  Serial.printf("splash: worst frame %lu us\n", (unsigned long)worstUs);
#endif
  fadeBacklight(kBacklight, 0, 250);
}

// Values for the start-up self test: every indicator sweeps over its whole range and back, the gear steps N..6
static DashData testData(uint32_t t) {
  const uint32_t total = STARTUP_TEST_MS;
  const float p = t >= total ? 1.0f : (float)t / total;
  const float f = p < 0.5f ? p * 2 : (1.0f - p) * 2;  // 0 -> 1 -> 0
  DashData d;
  d.alive = true;
  d.odoKm = odometerKm();
  d.rpm = (uint16_t)(f * f * RPM_MAX);
  d.speedKmh = (uint16_t)(f * 299);
  d.coolantC = (int16_t)(COOLANT_MIN_C + f * (COOLANT_MAX_C - COOLANT_MIN_C));
  d.afr = STOICH_AFR + (f * 2 - 1) * AFR_BAR_SPAN;
  d.fuelPct = f * 100;
  d.vbat = VBAT_MIN_V + f * (VBAT_MAX_V - VBAT_MIN_V);
  d.gear = (int8_t)(p * 7 > 6 ? 6 : p * 7);
  return d;
}

// The ECU needs a moment to boot, so nothing from CAN is shown until the test is over; frames are still
// received in the background, which means the real values appear the moment the test ends.
static void startupTest() {
  ui.update(testData(0), millis());
  fadeBacklight(0, kBacklight, 250);
  for (uint32_t t0 = millis(), t = 0; t < STARTUP_TEST_MS; t = millis() - t0) {
    ui.update(testData(t), millis());
    delay(kFramePeriodMs);
  }
}

void setup() {
#if DASH_STATS
  Serial.begin(115200);
#endif
  ledcAttach(LCD_PIN_BACKLIGHT, 1000, 8);
  ledcWrite(LCD_PIN_BACKLIGHT, 0);

  // Listen to the ECU from the very first moment, it boots while the logo plays
  odometerBegin();
  canStart();

  display.init();
  display.setColorDepth(16);
  display.fillScreen(0x000000u);

  playLogo();

  if (!ui.begin(&display)) {
    ledcWrite(LCD_PIN_BACKLIGHT, kBacklight);
    display.setTextColor(0xFF0000u);
    display.drawString("PSRAM: enable OPI PSRAM in board options", 20, 20);
    for (;;) delay(1000);
  }
  startupTest();
}

#if DASH_DEMO
// A ride up through the gears and back, looping every 24 s
static DashData demoData(uint32_t now) {
  const float t = (now % 24000) / 1000.0f;
  DashData d;
  d.alive = true;
  const int g = 1 + (int)(t / 4) % 6;
  const float ph = fmodf(t, 4.0f) / 4.0f;
  d.gear = g;
  d.rpm = (uint16_t)(3500 + ph * (RPM_MAX - 500 - 3500));  // climbs through redline and shift light in each gear
  d.speedKmh = (uint16_t)(g * 35 + ph * 30);
  d.coolantC = 60 + (int)(t * 2.5f);
  d.afr = 13.0f + ph * 3.0f;
  d.fuelPct = 100 - t * 3.5f;
  d.vbat = 12.4f + ph * 1.8f;
  return d;
}
#endif

void loop() {
  static uint32_t next = 0;
  const uint32_t now = millis();

#if DASH_DEMO
  DashData d = demoData(now);
#else
  DashData d = canSnapshot(now);
#endif
  d.odoKm = odometerKm();
#if DASH_STATS
  static uint32_t frames, sumUs, maxUs, lastPrint;
  const uint32_t t0 = micros();
  ui.update(d, now);
  const uint32_t us = micros() - t0;
  frames++;
  sumUs += us;
  if (us > maxUs) maxUs = us;
  if (now - lastPrint >= 2000) {
    Serial.printf("frames %lu, update avg %lu us, max %lu us, free heap %u, free psram %u\n", (unsigned long)frames,
                  (unsigned long)(sumUs / frames), (unsigned long)maxUs, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());
    frames = sumUs = maxUs = 0;
    lastPrint = now;
  }
#else
  ui.update(d, now);
#endif

  next += kFramePeriodMs;
  if ((int32_t)(next - millis()) > 0) {
    delay(next - millis());
  } else {
    next = millis();
  }
}
