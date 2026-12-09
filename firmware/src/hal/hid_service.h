// HID over GATT (0x1812) with the spec's report IDs:
//   1 mouse (5 buttons, X, Y, wheel, AC pan)   2 keyboard   3 consumer
// Windows caches this report map: after changing it, remove the device in
// Bluetooth settings and pair again.
#pragma once
#include <bluefruit.h>

#include "../core/types.h"

class AeroHid : public BLEHidGeneric {
 public:
  AeroHid();
  err_t begin() override;
  bool send(uint16_t conn_handle, const aero::HidReport& report);
};
