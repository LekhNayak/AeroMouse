// Aero Mouse v1 firmware: XIAO nRF52840 Sense, Adafruit Bluefruit stack.
//
// Every 5 ms: read the five electrode pins and the on-board IMU, step the
// logic core (src/core, the same code aero_sim tests on a PC), then send its
// HID reports, play its haptic cue and update the BLE Battery Level.
// The battery is read once a second from the MAX17048.
//
// Serial (115200): "batt" prints voltage and percent, "imu" prints a few
// seconds of roll/yaw/pitch for checking the IMU mounting, "help".
#include <Arduino.h>
#include <LSM6DS3.h>
#include <Wire.h>
#include <bluefruit.h>

#include "core/aero_core.h"
#include "core/haptic_map.h"
#include "hal/fuel_gauge.h"
#include "hal/haptics.h"
#include "hal/hid_service.h"
#include "hal/oled.h"
#include "hal/pins.h"

#ifndef AERO_CHARGE_CURRENT_MA
#define AERO_CHARGE_CURRENT_MA 100
#endif

namespace {

const uint32_t kTickUs = 5000;            // 200 Hz sensor loop
const uint32_t kBatteryPeriodMs = 1000;   // MAX17048 updates about once a second
const uint32_t kSleepAlertMs = 900;       // let the sleep cue finish

aero::AeroCore core;
LSM6DS3 imu(I2C_MODE, 0x6A);
FuelGauge gauge;
Haptics haptics;
Oled oled;
AeroHid hid;
BLEDis bledis;
BLEBas blebas;

volatile uint16_t g_conn = BLE_CONN_HANDLE_INVALID;
bool g_imu_ok = false;
uint32_t g_next_tick_us = 0;
uint32_t g_next_batt_ms = 0;
uint32_t g_imu_print_until = 0;
char g_line[32];
uint8_t g_line_len = 0;

void onConnect(uint16_t conn_handle) { g_conn = conn_handle; }

void onDisconnect(uint16_t conn_handle, uint8_t reason) {
  (void)conn_handle;
  (void)reason;
  g_conn = BLE_CONN_HANDLE_INVALID;
}

void setupCharging() {
  // P0.13 low = 100 mA, high = 50 mA. Verify on your board revision (R9).
  pinMode(pins::CHARGE_HICHG, OUTPUT);
  digitalWrite(pins::CHARGE_HICHG, AERO_CHARGE_CURRENT_MA >= 100 ? LOW : HIGH);
}

void setupImu() {
  imu.settings.gyroRange = 1000;        // dps
  imu.settings.gyroSampleRate = 416;    // Hz
  imu.settings.accelRange = 4;          // g
  imu.settings.accelSampleRate = 416;
  g_imu_ok = imu.begin() == 0;
}

void setupBle() {
  Bluefruit.begin();
  Bluefruit.setTxPower(4);
  Bluefruit.setName("Aero Mouse");
  Bluefruit.Periph.setConnectCallback(onConnect);
  Bluefruit.Periph.setDisconnectCallback(onDisconnect);
  Bluefruit.Periph.setConnInterval(6, 12);  // request 7.5-15 ms (R5), 1.25 ms units

  bledis.setManufacturer("Aero Mouse");
  bledis.setModel("Aero Mouse v1 glove");
  bledis.begin();

  blebas.begin();
  blebas.write(100);

  hid.begin();

  // Bonding: Bluefruit pairs as "Just Works" (no display, no keyboard) and
  // stores bonds in flash, so the glove reconnects after a reboot (R1).
  Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE);
  Bluefruit.Advertising.addTxPower();
  Bluefruit.Advertising.addAppearance(BLE_APPEARANCE_HID_MOUSE);  // 0x03C2
  Bluefruit.Advertising.addService(hid);
  Bluefruit.Advertising.addName();
  Bluefruit.Advertising.restartOnDisconnect(true);
  Bluefruit.Advertising.setInterval(32, 244);  // fast, then slow (0.625 ms units)
  Bluefruit.Advertising.setFastTimeout(30);
  Bluefruit.Advertising.start(0);
}

uint8_t readContacts() {
  uint8_t bits = 0;
  for (uint8_t i = 0; i < aero::PAD_COUNT; ++i)
    if (digitalRead(pins::kPadPins[i]) == LOW) bits |= (uint8_t)(1u << i);
  return bits;
}

bool usbPresent() {
  uint32_t status = 0;
  sd_power_usbregstatus_get(&status);  // SoftDevice-safe read of POWER->USBREGSTATUS
  return (status & POWER_USBREGSTATUS_VBUSDETECT_Msk) != 0;
}

void enterDeepSleep() {
  oled.showSleeping();
  delay(kSleepAlertMs);
  oled.off();
  haptics.standby();
  if (g_conn != BLE_CONN_HANDLE_INVALID) Bluefruit.disconnect(g_conn);
  Bluefruit.Advertising.stop();
  if (g_imu_ok) {
    imu.writeRegister(LSM6DS3_ACC_GYRO_CTRL1_XL, 0x00);  // accel power-down
    imu.writeRegister(LSM6DS3_ACC_GYRO_CTRL2_G, 0x00);   // gyro power-down
  }
#if defined(PIN_LSM6DS3TR_C_POWER)
  digitalWrite(PIN_LSM6DS3TR_C_POWER, LOW);
#endif
  Serial.println("deep sleep; touch thumb to index to wake");
  Serial.flush();
  // System OFF; thumb + index (D0 pulled low) wakes the glove with a reset.
  systemOff(pins::INDEX_PAD, LOW);
}

void printBattery() {
  float pct = 0, volts = 0;
  if (gauge.read(&pct, &volts))
    Serial.printf("battery: %.3f V, %.1f %% (%s)\n", volts, pct, gauge.source());
  else
    Serial.println("battery: no reading");
}

void pollSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;
    if (c != '\n') {
      if (g_line_len < sizeof(g_line) - 1) g_line[g_line_len++] = c;
      continue;
    }
    g_line[g_line_len] = 0;
    g_line_len = 0;
    if (!strcmp(g_line, "batt")) {
      printBattery();
    } else if (!strcmp(g_line, "imu")) {
      g_imu_print_until = millis() + 5000;
    } else if (g_line[0]) {
      Serial.println("commands: batt, imu, help");
    }
  }
}

void tick() {
  aero::CoreInput in;
  memset(&in, 0, sizeof(in));
  in.t_ms = millis();
  in.contacts = readContacts();
  if (g_imu_ok) {
    in.gyro_dps = imu_mount::remap(imu.readFloatGyroX(), imu.readFloatGyroY(), imu.readFloatGyroZ());
    in.accel_g = imu_mount::remap(imu.readFloatAccelX(), imu.readFloatAccelY(), imu.readFloatAccelZ());
  } else {
    in.accel_g.z = 1.0f;  // no IMU: the core sees a still hand
  }
  in.connected = g_conn != BLE_CONN_HANDLE_INVALID;
  in.usb_present = usbPresent();

  if ((int32_t)(in.t_ms - g_next_batt_ms) >= 0) {
    g_next_batt_ms = in.t_ms + kBatteryPeriodMs;
    float pct, volts;
    if (gauge.read(&pct, &volts)) {
      in.battery.valid = true;
      in.battery.percent = pct;
      in.battery.volts = volts;
    }
  }

  aero::Output out;
  core.step(in, out);

  if (in.connected)
    for (uint8_t i = 0; i < out.report_count; ++i) hid.send(g_conn, out.reports[i]);

  if (out.haptic != aero::HapticEvent::None)
    haptics.play(aero::hapticSequence(out.haptic, out.haptic_arg));

  if (out.battery_level_due) {
    blebas.write(out.battery_level);
    if (in.connected) blebas.notify(out.battery_level);
  }

  if ((int32_t)(in.t_ms - g_imu_print_until) < 0 && in.t_ms % 100 == 0) {
    const aero::MotionPipeline& m = core.motion();
    Serial.printf("roll %6.1f  yaw %7.1f  pitch %7.1f dps  bias z %5.2f  %s\n", m.rollDeg(),
                  m.yawRate(), m.pitchRate(), m.bias().z, m.calibrated() ? "" : "(calibrating)");
  }

  if (out.enter_deep_sleep) {
    enterDeepSleep();
    return;
  }
  oled.update(out, in.t_ms);  // last: reports and haptics have already gone out
}

}  // namespace

void setup() {
  Serial.begin(115200);
  for (uint8_t i = 0; i < aero::PAD_COUNT; ++i) pinMode(pins::kPadPins[i], INPUT_PULLUP);
  setupCharging();

  Wire.begin();  // D4 SDA, D5 SCL
  Wire.setClock(400000);
  gauge.begin(Wire);
  if (haptics.begin(Wire, pins::HAPTIC_EN)) {
#if defined(AERO_LRA_RATED_V) && defined(AERO_LRA_CLAMP_V)
    haptics.autoCalibrate(AERO_LRA_RATED_V, AERO_LRA_CLAMP_V);
#endif
  }
  oled.begin(Wire);
  setupImu();
  setupBle();

  Serial.printf("Aero Mouse v1: IMU %s, fuel gauge %s, haptics %s, screen %s\n",
                g_imu_ok ? "ok" : "MISSING", gauge.source(),
                haptics.present() ? "DRV2605L" : "MISSING", oled.present() ? "SSD1306" : "none");
  g_next_tick_us = micros();
  g_next_batt_ms = millis();
}

void loop() {
  pollSerial();
  uint32_t now = micros();
  int32_t wait = (int32_t)(g_next_tick_us - now);
  if (wait > 0) {
    if (wait > 1500) delay((uint32_t)wait / 1000 - 1);  // sleeps the CPU (FreeRTOS)
    return;
  }
  g_next_tick_us += kTickUs;
  if ((int32_t)(now - g_next_tick_us) > 50000) g_next_tick_us = now + kTickUs;  // resync after a stall
  tick();
}
