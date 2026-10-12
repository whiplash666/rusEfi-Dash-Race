#pragma once

// ---------------------------------------------------------------------------
// Dash tuning. Everything a rider is likely to want to change lives here.
// ---------------------------------------------------------------------------

// Tachometer scale (rpm)
#define RPM_MAX 12000      // end of the bar
#define RPM_GREEN_FROM 7500  // bar segments from here up to the redline are green (white below)
#define RPM_REDLINE 10000  // bar segments from here on are red
#define RPM_SHIFT 10000    // shift light: bar and gear flash from here on

// Coolant (deg C)
#define COOLANT_MIN_C 40    // left end of the gauge
#define COOLANT_MAX_C 130   // right end of the gauge
#define COOLANT_COLD_C 60   // below: gauge is blue
#define COOLANT_WARN_C 95   // amber
#define COOLANT_CRIT_C 105  // red and blinking

// Battery voltage (V)
#define VBAT_MIN_V 10.5f       // left end of the small gauge
#define VBAT_MAX_V 15.5f       // right end of the small gauge
#define VBAT_CRIT_LOW_V 11.5f  // below: red
#define VBAT_WARN_LOW_V 12.0f  // below: amber
#define VBAT_HIGH_V 15.0f      // above: red
#define VBAT_CHARGE_MIN_V 13.0f   // engine running and below this = not charging: red
#define VBAT_RUNNING_RPM 600      // from this rpm the engine counts as running

// Fuel (%)
#define FUEL_LOW_PCT 15  // red and blinking at or below

// AFR: the ECU sends lambda, AFR = lambda * STOICH_AFR (14.7 gasoline, 14.1 E10, 9.0 E85)
#define STOICH_AFR 14.7f
#define AFR_BAR_SPAN 4.0f  // the rich/lean bar shows STOICH_AFR +/- this much

// Odometer: this value (km) is loaded only when it differs from the one
// remembered in flash. Change it and flash again to restart the count.
#define ODO_START_KM 51326UL

// Odometer flash writes: when stopped after this many metres, and while riding after this many
#define ODO_SAVE_STOPPED_M 50
#define ODO_SAVE_RIDING_M 1000
// rusEFI sends the speed cut down to whole km/h, so half of it is added back
#define ODO_SPEED_BIAS_KMH 0.5f
// a longer gap between speed frames is not counted as distance
#define ODO_MAX_GAP_MS 500

// CAN (rusEFI "verbose" frames, 11 bit, base 0x200, 500 kbit/s)
#define CAN_PIN_TX 17
#define CAN_PIN_RX 18
#define CAN_BASE_ID 0x200
#define ECU_TIMEOUT_MS 1000  // no frames for this long = "NO ECU"
// After power-up the dash only listens (no acknowledging) until the first ECU frame arrives, but at most this long.
// Without an acknowledging node the ECU repeats one frame forever, so listening alone could wait for ever.
#define CAN_LISTEN_FIRST_MS 2000

// Start-up test of all indicators (ms). Gives the ECU time to boot before its data is shown.
#define STARTUP_TEST_MS 3000

// Debug helpers
#define DASH_DEMO 0   // 1 = ignore CAN and show moving fake values (bench test without the ECU)
#define DASH_STATS 0  // 1 = print frame times on the USB serial port every 2 s
