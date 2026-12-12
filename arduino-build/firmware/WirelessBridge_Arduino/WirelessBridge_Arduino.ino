/*
 * Wireless Peripheral Bridge - Arduino version
 * --------------------------------------------
 * Wired USB keyboard / mouse  ->  USB Host Shield  ->  Arduino Uno  ->  RN-42 (HID firmware)  ->  Bluetooth
 * Works with Windows, macOS, Linux, Android and iOS as a normal Bluetooth keyboard + mouse.
 * (Printers are not supported on this version: an Uno has no WiFi and only 2 KB of RAM.)
 *
 * Board    : Arduino Uno R3 (or Nano / Pro Mini 5V with a mini USB Host Shield)
 * Libraries: "USB Host Shield Library 2.0" by Oleg Mazurov / Kristian Lauszus (Library Manager)
 * Bluetooth: RN-42 / RN-42-HID module, or an HC-05 re-flashed with RN-42 HID firmware
 *
 * FIRST TIME ONLY: set RN42_CONFIGURE to 1, upload, open Serial Monitor (115200) and wait for
 * "RN-42 configured". Then set it back to 0 and upload again.
 */

#include <hidboot.h>
#include <usbhub.h>
#include <SPI.h>
#include <SoftwareSerial.h>
#include "rn42_hid.h"

#define BT_TX_PIN 2            // D2 -> RN-42 RX (through the 1k/2k voltage divider)
#define BT_RX_PIN 3            // D3 <- RN-42 TX
#define BT_BAUD 115200         // RN-42 factory default
#define RN42_CONFIGURE 0       // 1 = write HID keyboard+mouse settings into the module once
#define BT_NAME "Wireless-Bridge"

SoftwareSerial bt(BT_RX_PIN, BT_TX_PIN);  // the USB Host Shield uses D9-D13, the USB port keeps Serial

// Keyboard: forward the raw 8-byte report, then let the library handle the Caps/Num Lock LEDs
class KeyboardForwarder : public KeyboardReportParser {
public:
  void Parse(USBHID *hid, bool isRptId, uint8_t len, uint8_t *buf) override {
    uint8_t report[8] = {0};
    memcpy(report, buf, len < 8 ? len : 8);
    uint8_t frame[11];
    bt.write(frame, rn42KeyboardFrame(report, frame));
    KeyboardReportParser::Parse(hid, isRptId, len, buf);
  }
};

// Mouse: forward buttons, X, Y (and wheel if the mouse sends it in boot mode)
class MouseForwarder : public HIDReportParser {
public:
  void Parse(USBHID *, bool, uint8_t len, uint8_t *buf) override {
    uint8_t frame[7];
    bt.write(frame, rn42MouseFrame(buf, len, frame));
  }
};

USB Usb;
USBHub Hub(&Usb);                                                    // lets you use a hub
HIDBoot<USB_HID_PROTOCOL_KEYBOARD | USB_HID_PROTOCOL_MOUSE> Combo(&Usb);  // keyboard with built-in touchpad
HIDBoot<USB_HID_PROTOCOL_KEYBOARD> Keyboard(&Usb);
HIDBoot<USB_HID_PROTOCOL_MOUSE> Mouse(&Usb);
KeyboardForwarder keyboardForwarder;
MouseForwarder mouseForwarder;

#if RN42_CONFIGURE
static void rn42Command(const char *cmd) {
  bt.print(cmd);
  bt.print('\r');
  delay(400);
}

static void configureRn42() {
  Serial.println(F("Configuring RN-42..."));
  delay(1500);           // module must be powered and NOT connected; must happen within 60 s of power-up
  bt.print(F("$$$"));    // enter command mode (no carriage return)
  delay(500);
  rn42Command("S~,6");             // HID profile
  rn42Command("SH,0230");          // keyboard + mouse combo descriptor
  rn42Command("SN," BT_NAME);      // Bluetooth name
  rn42Command("R,1");              // reboot to apply
  Serial.println(F("RN-42 configured. Set RN42_CONFIGURE to 0 and upload again."));
}
#endif

void setup() {
  Serial.begin(115200);
  bt.begin(BT_BAUD);
  Serial.println(F("Wireless Peripheral Bridge (Arduino)"));

#if RN42_CONFIGURE
  configureRn42();
#endif

  if (Usb.Init() == -1) {
    Serial.println(F("USB Host Shield not found - check the shield, its 5V power and pins D9/D10"));
    while (true) {}
  }
  Combo.SetReportParser(0, &keyboardForwarder);
  Combo.SetReportParser(1, &mouseForwarder);
  Keyboard.SetReportParser(0, &keyboardForwarder);
  Mouse.SetReportParser(0, &mouseForwarder);
  Serial.println(F("Ready - plug in a USB keyboard and/or mouse, then pair \"" BT_NAME "\""));
}

void loop() {
  Usb.Task();

  static uint8_t lastState = 0;
  uint8_t state = Usb.getUsbTaskState();
  if (state != lastState) {
    if (state == USB_STATE_RUNNING) Serial.println(F("USB device connected"));
    else if (lastState == USB_STATE_RUNNING) Serial.println(F("USB device removed"));
    lastState = state;
  }
}
