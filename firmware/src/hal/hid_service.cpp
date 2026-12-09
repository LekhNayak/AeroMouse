#include "hid_service.h"

namespace {

enum : uint8_t { RID_MOUSE = 1, RID_KEYBOARD = 2, RID_CONSUMER = 3 };

const uint8_t kReportMap[] = {
    // ---- Mouse, report ID 1: buttons(1) x y wheel pan (5 bytes) ----
    0x05, 0x01,        // Usage Page (Generic Desktop)
    0x09, 0x02,        // Usage (Mouse)
    0xA1, 0x01,        // Collection (Application)
    0x85, RID_MOUSE,   //   Report ID
    0x09, 0x01,        //   Usage (Pointer)
    0xA1, 0x00,        //   Collection (Physical)
    0x05, 0x09,        //     Usage Page (Button)
    0x19, 0x01,        //     Usage Minimum (1)
    0x29, 0x05,        //     Usage Maximum (5)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x95, 0x05,        //     Report Count (5)
    0x75, 0x01,        //     Report Size (1)
    0x81, 0x02,        //     Input (Data, Var, Abs)
    0x95, 0x01,        //     Report Count (1)
    0x75, 0x03,        //     Report Size (3)
    0x81, 0x01,        //     Input (Const) padding
    0x05, 0x01,        //     Usage Page (Generic Desktop)
    0x09, 0x30,        //     Usage (X)
    0x09, 0x31,        //     Usage (Y)
    0x09, 0x38,        //     Usage (Wheel)
    0x15, 0x81,        //     Logical Minimum (-127)
    0x25, 0x7F,        //     Logical Maximum (127)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x03,        //     Report Count (3)
    0x81, 0x06,        //     Input (Data, Var, Rel)
    0x05, 0x0C,        //     Usage Page (Consumer)
    0x0A, 0x38, 0x02,  //     Usage (AC Pan)
    0x15, 0x81,        //     Logical Minimum (-127)
    0x25, 0x7F,        //     Logical Maximum (127)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x81, 0x06,        //     Input (Data, Var, Rel)
    0xC0,              //   End Collection
    0xC0,              // End Collection

    // ---- Keyboard, report ID 2: modifiers, reserved, 6 keys (8 bytes) ----
    0x05, 0x01,          // Usage Page (Generic Desktop)
    0x09, 0x06,          // Usage (Keyboard)
    0xA1, 0x01,          // Collection (Application)
    0x85, RID_KEYBOARD,  //   Report ID
    0x05, 0x07,          //   Usage Page (Keyboard)
    0x19, 0xE0,          //   Usage Minimum (Left Control)
    0x29, 0xE7,          //   Usage Maximum (Right GUI)
    0x15, 0x00,          //   Logical Minimum (0)
    0x25, 0x01,          //   Logical Maximum (1)
    0x75, 0x01,          //   Report Size (1)
    0x95, 0x08,          //   Report Count (8)
    0x81, 0x02,          //   Input (Data, Var, Abs)
    0x95, 0x01,          //   Report Count (1)
    0x75, 0x08,          //   Report Size (8)
    0x81, 0x01,          //   Input (Const) reserved
    0x95, 0x06,          //   Report Count (6)
    0x75, 0x08,          //   Report Size (8)
    0x15, 0x00,          //   Logical Minimum (0)
    0x25, 0x65,          //   Logical Maximum (101)
    0x05, 0x07,          //   Usage Page (Keyboard)
    0x19, 0x00,          //   Usage Minimum (0)
    0x29, 0x65,          //   Usage Maximum (101)
    0x81, 0x00,          //   Input (Data, Array)
    0xC0,                // End Collection

    // ---- Consumer, report ID 3: one 16-bit usage (2 bytes) ----
    0x05, 0x0C,          // Usage Page (Consumer)
    0x09, 0x01,          // Usage (Consumer Control)
    0xA1, 0x01,          // Collection (Application)
    0x85, RID_CONSUMER,  //   Report ID
    0x15, 0x00,          //   Logical Minimum (0)
    0x26, 0xFF, 0x03,    //   Logical Maximum (1023)
    0x19, 0x00,          //   Usage Minimum (0)
    0x2A, 0xFF, 0x03,    //   Usage Maximum (1023)
    0x75, 0x10,          //   Report Size (16)
    0x95, 0x01,          //   Report Count (1)
    0x81, 0x00,          //   Input (Data, Array)
    0xC0,                // End Collection
};

struct __attribute__((packed)) KeyboardReport {
  uint8_t modifiers;
  uint8_t reserved;
  uint8_t keys[6];
};

static_assert(sizeof(aero::MouseReport) == 5, "mouse report must match the report map");
static_assert(sizeof(KeyboardReport) == 8, "keyboard report must match the report map");

}  // namespace

// Three input reports, no output or feature reports. Bluefruit gives input
// characteristic i the report ID i + 1, so the order here must be
// mouse, keyboard, consumer.
AeroHid::AeroHid() : BLEHidGeneric(3, 0, 0) {}

err_t AeroHid::begin() {
  uint16_t input_len[] = {sizeof(aero::MouseReport), sizeof(KeyboardReport), sizeof(uint16_t)};
  setReportLen(input_len, NULL, NULL);
  enableMouse(true);  // boot mouse characteristic, as HOGP expects for a mouse
  setReportMap(kReportMap, sizeof(kReportMap));
  return BLEHidGeneric::begin();
}

bool AeroHid::send(uint16_t conn_handle, const aero::HidReport& r) {
  switch (r.kind) {
    case aero::REPORT_MOUSE:
      return inputReport(conn_handle, RID_MOUSE, &r.mouse, sizeof(r.mouse));
    case aero::REPORT_KEYBOARD: {
      KeyboardReport k = {r.key.modifiers, 0, {r.key.key, 0, 0, 0, 0, 0}};
      return inputReport(conn_handle, RID_KEYBOARD, &k, sizeof(k));
    }
    case aero::REPORT_CONSUMER: {
      uint16_t usage = r.consumer;
      return inputReport(conn_handle, RID_CONSUMER, &usage, sizeof(usage));
    }
  }
  return false;
}
