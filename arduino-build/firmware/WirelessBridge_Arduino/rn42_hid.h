// rn42_hid.h - builds RN-42 "raw HID report" frames (RN-HID user guide, raw mode 0xFD).
// Plain C++ with no Arduino includes, so tests/test_bridge.cpp can run it on a PC.
#pragma once
#include <stdint.h>

// USB boot keyboard report (8 bytes: mods, reserved, 6 keys) -> 11-byte RN-42 frame
inline uint8_t rn42KeyboardFrame(const uint8_t *usb, uint8_t out[11]) {
  out[0] = 0xFD; out[1] = 9; out[2] = 0x01;  // start, length, keyboard
  out[3] = usb[0]; out[4] = 0;               // modifiers, reserved
  for (uint8_t i = 0; i < 6; i++) out[5 + i] = usb[2 + i];
  return 11;
}

// USB boot mouse report (buttons, x, y[, wheel]) -> 7-byte RN-42 frame
inline uint8_t rn42MouseFrame(const uint8_t *usb, uint8_t len, uint8_t out[7]) {
  out[0] = 0xFD; out[1] = 5; out[2] = 0x02;  // start, length, mouse
  out[3] = len > 0 ? usb[0] : 0;             // buttons
  out[4] = len > 1 ? usb[1] : 0;             // x
  out[5] = len > 2 ? usb[2] : 0;             // y
  out[6] = len > 3 ? usb[3] : 0;             // wheel (only if the mouse sends a 4th byte)
  return 7;
}
