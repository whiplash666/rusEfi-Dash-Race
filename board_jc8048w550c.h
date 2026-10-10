#pragma once

// Guition JC8048W550C: ESP32-S3, 5" 800x480 RGB panel, 8 MB octal PSRAM.
// The touch controller is not used by the dash.

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>

#define LCD_PIN_BACKLIGHT 2

class LGFX_JC8048W550C : public lgfx::LGFX_Device {
  lgfx::Bus_RGB _bus;
  lgfx::Panel_RGB _panel;

 public:
  LGFX_JC8048W550C() {
    {
      auto cfg = _panel.config();
      cfg.memory_width = 800;
      cfg.memory_height = 480;
      cfg.panel_width = 800;
      cfg.panel_height = 480;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      _panel.config(cfg);
    }
    {
      auto cfg = _bus.config();
      cfg.panel = &_panel;

      cfg.pin_henable = 40;
      cfg.pin_vsync = 41;
      cfg.pin_hsync = 39;
      cfg.pin_pclk = 42;
      cfg.freq_write = 16000000;

      cfg.pin_d0 = 8;    // B0
      cfg.pin_d1 = 3;    // B1
      cfg.pin_d2 = 46;   // B2
      cfg.pin_d3 = 9;    // B3
      cfg.pin_d4 = 1;    // B4
      cfg.pin_d5 = 5;    // G0
      cfg.pin_d6 = 6;    // G1
      cfg.pin_d7 = 7;    // G2
      cfg.pin_d8 = 15;   // G3
      cfg.pin_d9 = 16;   // G4
      cfg.pin_d10 = 4;   // G5
      cfg.pin_d11 = 45;  // R0
      cfg.pin_d12 = 48;  // R1
      cfg.pin_d13 = 47;  // R2
      cfg.pin_d14 = 21;  // R3
      cfg.pin_d15 = 14;  // R4

      cfg.hsync_polarity = 0;
      cfg.hsync_front_porch = 8;
      cfg.hsync_pulse_width = 4;
      cfg.hsync_back_porch = 8;
      cfg.vsync_polarity = 0;
      cfg.vsync_front_porch = 8;
      cfg.vsync_pulse_width = 4;
      cfg.vsync_back_porch = 8;

      cfg.pclk_active_neg = 1;
      cfg.de_idle_high = 1;
      cfg.pclk_idle_high = 1;

      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    setPanel(&_panel);
  }
};
