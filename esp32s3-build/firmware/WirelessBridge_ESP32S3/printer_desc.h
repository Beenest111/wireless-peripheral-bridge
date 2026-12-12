// printer_desc.h - finds the bulk OUT pipe of a USB printer interface.
// Plain C++ with no Arduino/TinyUSB includes, so tests/test_bridge.cpp can run it on a PC.
#pragma once
#include <stdint.h>

struct PrinterItf {
  const uint8_t *epOutDesc;  // endpoint descriptor of the bulk OUT pipe, nullptr if none
  uint16_t consumed;         // bytes that belong to this interface (all alt settings + endpoints)
};

// itf: an interface descriptor inside a configuration descriptor.
// maxLen: bytes left in the configuration descriptor from itf onwards.
inline PrinterItf parsePrinterInterface(const uint8_t *itf, uint16_t maxLen) {
  PrinterItf r = {nullptr, 0};
  if (maxLen < 9 || itf[1] != 0x04 || itf[5] != 0x07) return r;  // not INTERFACE / not class Printer

  const uint8_t itfNum = itf[2];
  uint8_t alt = 0;
  uint16_t off = 0;
  while (off + 2 <= maxLen) {
    const uint8_t *d = itf + off;
    const uint8_t len = d[0], type = d[1];
    if (len < 2 || off + len > maxLen) break;  // malformed descriptor: stop here
    if (off > 0 && (type == 0x0B || (type == 0x04 && d[2] != itfNum))) break;  // next IAD / interface
    if (type == 0x04) {
      alt = d[3];
    } else if (type == 0x05 && alt == 0 && len >= 7 && !r.epOutDesc &&
               (d[3] & 0x03) == 0x02 && !(d[2] & 0x80)) {
      r.epOutDesc = d;  // first bulk OUT of alt setting 0 (we never switch alt settings)
    }
    off += len;
  }
  r.consumed = off;
  return r;
}
