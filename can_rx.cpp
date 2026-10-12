#include "can_rx.h"

#include <Arduino.h>
#include <driver/twai.h>

#include "config.h"
#include "odometer.h"

// rusEFI verbose CAN (rusEFI_CAN_verbose.dbc), base 0x200, little endian:
//   0x200  gear           byte 5
//   0x201  rpm            bytes 0..1, speed byte 6 (km/h)
//   0x203  coolant        byte 2 (-40), fuel level byte 7 (0.5 %)
//   0x204  battery        bytes 6..7 (0.001 V)
//   0x207  lambda 1       bytes 0..1 (0.0001)
// The ECU needs "canWriteEnabled" and "enableVerboseCanTx" switched on.

static portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
static struct {
  uint16_t rpm;
  uint16_t speed;
  int16_t coolant;
  float lambda;
  float vbat;
  int8_t gear;
  float fuel;
  uint32_t lastRxMs;
} raw = {0, 0, 0, 0, 0, -1, 0, 0};

static void decode(const twai_message_t& m, uint32_t now) {
  if (m.extd || m.rtr) return;
  const uint8_t* d = m.data;
  switch (m.identifier - CAN_BASE_ID) {
    case 0:
      if (m.data_length_code >= 6) {
        portENTER_CRITICAL(&lock);
        raw.gear = d[5] <= 9 ? (int8_t)d[5] : -1;
        portEXIT_CRITICAL(&lock);
      }
      break;
    case 1:
      if (m.data_length_code >= 7) {
        const uint16_t rpm = d[0] | d[1] << 8;
        const uint16_t speed = d[6];
        portENTER_CRITICAL(&lock);
        raw.rpm = rpm;
        raw.speed = speed;
        raw.lastRxMs = now;
        portEXIT_CRITICAL(&lock);
        odometerOnSpeed(now, speed);
      }
      break;
    case 3:
      if (m.data_length_code >= 8) {
        portENTER_CRITICAL(&lock);
        raw.coolant = (int16_t)d[2] - 40;
        raw.fuel = d[7] * 0.5f;
        portEXIT_CRITICAL(&lock);
      }
      break;
    case 4:
      if (m.data_length_code >= 8) {
        portENTER_CRITICAL(&lock);
        raw.vbat = (d[6] | d[7] << 8) * 0.001f;
        portEXIT_CRITICAL(&lock);
      }
      break;
    case 7:
      if (m.data_length_code >= 2) {
        portENTER_CRITICAL(&lock);
        raw.lambda = (d[0] | d[1] << 8) * 0.0001f;
        portEXIT_CRITICAL(&lock);
      }
      break;
  }
}

static bool canInstall(twai_mode_t mode) {
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT((gpio_num_t)CAN_PIN_TX, (gpio_num_t)CAN_PIN_RX, mode);
  g.rx_queue_len = 64;
  g.alerts_enabled = mode == TWAI_MODE_NORMAL ? (TWAI_ALERT_BUS_OFF | TWAI_ALERT_BUS_RECOVERED) : TWAI_ALERT_NONE;
  const twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
  const twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&g, &t, &f) != ESP_OK) return false;
  if (twai_start() != ESP_OK) {
    twai_driver_uninstall();
    return false;
  }
  return true;
}

static bool isEcuFrame(const twai_message_t& m) {
  return !m.extd && !m.rtr && m.identifier >= CAN_BASE_ID && m.identifier <= CAN_BASE_ID + 7;
}

static void canTask(void*) {
  // Phase 1: only listen. In listen-only mode the controller neither acknowledges frames nor sends anything,
  // so the dash does not take part in the bus until the ECU is up and talking.
  if (!canInstall(TWAI_MODE_LISTEN_ONLY)) {
    vTaskDelete(NULL);
    return;
  }
  const uint32_t listenStart = millis();
  while (millis() - listenStart < CAN_LISTEN_FIRST_MS) {
    twai_message_t m;
    if (twai_receive(&m, pdMS_TO_TICKS(20)) != ESP_OK) continue;
    decode(m, millis());
    if (isEcuFrame(m)) break;
  }

  // Phase 2: the ECU sends (or the listening time is over), so join the bus and acknowledge its frames
  twai_stop();
  twai_driver_uninstall();
  if (!canInstall(TWAI_MODE_NORMAL)) {
    vTaskDelete(NULL);
    return;
  }
#if DASH_STATS
  Serial.println("CAN: acknowledging frames now");
#endif

  for (;;) {
    twai_message_t m;
    if (twai_receive(&m, pdMS_TO_TICKS(20)) == ESP_OK) decode(m, millis());

    uint32_t alerts = 0;
    twai_read_alerts(&alerts, 0);
    if (alerts & TWAI_ALERT_BUS_OFF) twai_initiate_recovery();
    if (alerts & TWAI_ALERT_BUS_RECOVERED) twai_start();
  }
}

void canStart() {
  // 8 KB: the odometer is written to flash from this task
  xTaskCreatePinnedToCore(canTask, "can", 8 * 1024, NULL, 2, NULL, 0);
}

DashData canSnapshot(uint32_t nowMs) {
  DashData d;
  portENTER_CRITICAL(&lock);
  d.rpm = raw.rpm;
  d.speedKmh = raw.speed;
  d.coolantC = raw.coolant;
  d.afr = raw.lambda * STOICH_AFR;
  d.vbat = raw.vbat;
  d.gear = raw.gear;
  d.fuelPct = raw.fuel;
  d.alive = raw.lastRxMs != 0 && nowMs - raw.lastRxMs < ECU_TIMEOUT_MS;
  portEXIT_CRITICAL(&lock);
  return d;
}
