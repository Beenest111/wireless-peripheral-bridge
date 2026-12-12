// Host-side checks for the pure logic used by both firmwares.
// Build & run from this folder:
//   g++ -std=c++17 -Wall -Wextra -I../esp32s3-build/firmware/WirelessBridge_ESP32S3
//       -I../arduino-build/firmware/WirelessBridge_Arduino test_bridge.cpp -o test_bridge && ./test_bridge
#include <cassert>
#include <cstdio>
#include <cstring>
#include "printer_desc.h"
#include "rn42_hid.h"

int main() {
  // Bidirectional printer: interface 0 with two alt settings, then a vendor interface 1
  const uint8_t bidir[] = {
    9, 0x04, 0, 0, 2, 0x07, 0x01, 0x02, 0,   // itf 0 alt 0, Printer, bidirectional
    7, 0x05, 0x01, 0x02, 64, 0, 0,           //   EP1 OUT bulk
    7, 0x05, 0x82, 0x02, 64, 0, 0,           //   EP2 IN  bulk
    9, 0x04, 0, 1, 2, 0x07, 0x01, 0x03, 0,   // itf 0 alt 1 (IEEE 1284.4)
    7, 0x05, 0x03, 0x02, 64, 0, 0,           //   EP3 OUT bulk (must be ignored: alt 1)
    7, 0x05, 0x84, 0x02, 64, 0, 0,
    9, 0x04, 1, 0, 1, 0xFF, 0x00, 0x00, 0,   // itf 1, vendor (not ours)
    7, 0x05, 0x05, 0x02, 64, 0, 0,
  };
  PrinterItf p = parsePrinterInterface(bidir, sizeof(bidir));
  assert(p.epOutDesc && p.epOutDesc[2] == 0x01);
  assert(p.consumed == 46);                  // both alt settings, stops before interface 1

  // Unidirectional printer listing its IN endpoint first
  const uint8_t inFirst[] = {
    9, 0x04, 0, 0, 2, 0x07, 0x01, 0x01, 0,
    7, 0x05, 0x81, 0x02, 64, 0, 0,
    7, 0x05, 0x02, 0x02, 64, 0, 0,
  };
  p = parsePrinterInterface(inFirst, sizeof(inFirst));
  assert(p.epOutDesc && p.epOutDesc[2] == 0x02 && p.consumed == sizeof(inFirst));

  // HID keyboard interface: not a printer
  const uint8_t hid[] = {9, 0x04, 0, 0, 1, 0x03, 0x01, 0x01, 0, 7, 0x05, 0x81, 0x03, 8, 0, 10};
  p = parsePrinterInterface(hid, sizeof(hid));
  assert(!p.epOutDesc && p.consumed == 0);

  // Printer whose only OUT endpoint is interrupt, not bulk: no usable pipe
  const uint8_t intOut[] = {9, 0x04, 0, 0, 1, 0x07, 0x01, 0x01, 0, 7, 0x05, 0x01, 0x03, 8, 0, 10};
  p = parsePrinterInterface(intOut, sizeof(intOut));
  assert(!p.epOutDesc);

  // Malformed: zero-length descriptor must not loop forever; truncated buffer must not overread
  const uint8_t bad[] = {9, 0x04, 0, 0, 1, 0x07, 0x01, 0x01, 0, 0, 0x05, 0x01, 0x02};
  p = parsePrinterInterface(bad, sizeof(bad));
  assert(!p.epOutDesc && p.consumed == 9);
  p = parsePrinterInterface(inFirst, 12);    // endpoint cut off mid-descriptor
  assert(!p.epOutDesc && p.consumed == 9);
  p = parsePrinterInterface(inFirst, 5);     // shorter than an interface descriptor
  assert(!p.epOutDesc && p.consumed == 0);

  // RN-42 keyboard frame: Left Shift + 'h' + 'i'
  const uint8_t kb[8] = {0x02, 0x00, 0x0B, 0x0C, 0, 0, 0, 0};
  uint8_t f[11];
  assert(rn42KeyboardFrame(kb, f) == 11);
  const uint8_t kbWant[11] = {0xFD, 9, 0x01, 0x02, 0, 0x0B, 0x0C, 0, 0, 0, 0};
  assert(memcmp(f, kbWant, 11) == 0);

  // RN-42 mouse frames: 3-byte boot report (no wheel) and 4-byte report with wheel
  const uint8_t m3[3] = {0x01, 0xFB, 0x05};  // left button, x=-5, y=+5
  uint8_t mf[7];
  assert(rn42MouseFrame(m3, 3, mf) == 7);
  const uint8_t m3Want[7] = {0xFD, 5, 0x02, 0x01, 0xFB, 0x05, 0};
  assert(memcmp(mf, m3Want, 7) == 0);
  const uint8_t m4[4] = {0x00, 0x01, 0x00, 0xFF};
  rn42MouseFrame(m4, 4, mf);
  assert(mf[6] == 0xFF);

  std::puts("all tests passed");
  return 0;
}
