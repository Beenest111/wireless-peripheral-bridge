/*
 * Wireless Peripheral Bridge - ESP32-S3 version
 * ---------------------------------------------
 * Plug a wired USB device into the box:
 *   - keyboard / mouse  -> shows up on your PC or phone as a Bluetooth (BLE) keyboard/mouse
 *   - printer           -> shows up on your WiFi as a network printer (raw TCP port 9100)
 * Keyboard + mouse + printer can all be used at once through a powered USB hub.
 *
 * Board : any ESP32-S3 board with a native USB port (written for the ESP32-S3-DevKitC-1 N16R8 and its clones)
 * Core  : esp32 by Espressif 4.0.0 or newer (Arduino IDE > Boards Manager)
 * Tools : Board "ESP32S3 Dev Module", USB Mode "USB-OTG (TinyUSB)", USB CDC On Boot "Disabled",
 *         Partition Scheme "Huge APP (3MB No OTA/1MB SPIFFS)"
 * Logs  : Serial Monitor at 115200 on the board's COM/UART port (the native USB port is the host port)
 */

#include <Arduino.h>
#include <BLE.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <USBHost.h>
#include <USBHostHID.h>
#include <USBHostHIDKeyboard.h>
#include <USBHostHIDMouse.h>
#include "tusb.h"
#include "host/usbh_pvt.h"
#include "printer_desc.h"

// ----------------------------------------------------------------------------------- settings
#define DEVICE_NAME   "Wireless Bridge"   // Bluetooth name and WiFi hostname base
#define WIFI_SSID     "YOUR_WIFI_NAME"    // only needed for the printer feature
#define WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#define HOSTNAME      "wireless-bridge"   // printer address: wireless-bridge.local
#define PRINT_PORT    9100                // "RAW" / "HP JetDirect" port used by Windows, macOS, Linux
#define STATUS_LED    RGB_BUILTIN         // on-board RGB LED (GPIO48 on DevKitC-1 v1.0, 38 on v1.1)
#define MOUSE_INTERVAL_MS 8               // send mouse movement at most every 8 ms (BLE link pace)

#define LOG Serial0                       // UART0 = the "COM" USB port, works in every USB Mode

// --------------------------------------------------------------------- BLE HID report layout
// Report 1 = keyboard (8 bytes in, 1 byte LED out), Report 2 = mouse (5 buttons, 16-bit X/Y, wheel)
static const uint8_t kReportMap[] = {
  0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, 0x01,        // Generic Desktop / Keyboard / App / ID 1
  0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01,
  0x75, 0x01, 0x95, 0x08, 0x81, 0x02,                    //   8 modifier bits
  0x95, 0x01, 0x75, 0x08, 0x81, 0x01,                    //   reserved byte
  0x05, 0x08, 0x19, 0x01, 0x29, 0x05, 0x95, 0x05, 0x75, 0x01, 0x91, 0x02,  // 5 LED bits (output)
  0x95, 0x01, 0x75, 0x03, 0x91, 0x01,                    //   LED padding
  0x05, 0x07, 0x19, 0x00, 0x29, 0xE7, 0x15, 0x00, 0x26, 0xE7, 0x00,
  0x95, 0x06, 0x75, 0x08, 0x81, 0x00,                    //   6 key codes
  0xC0,
  0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x02,        // Generic Desktop / Mouse / App / ID 2
  0x09, 0x01, 0xA1, 0x00,                                //   Pointer / Physical
  0x05, 0x09, 0x19, 0x01, 0x29, 0x05, 0x15, 0x00, 0x25, 0x01,
  0x95, 0x05, 0x75, 0x01, 0x81, 0x02,                    //     5 buttons
  0x95, 0x01, 0x75, 0x03, 0x81, 0x01,                    //     padding
  0x05, 0x01, 0x09, 0x30, 0x09, 0x31, 0x16, 0x01, 0x80, 0x26, 0xFF, 0x7F,
  0x75, 0x10, 0x95, 0x02, 0x81, 0x06,                    //     X, Y: -32767..32767 relative
  0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95, 0x01, 0x81, 0x06,  // wheel
  0xC0, 0xC0,
};

struct __attribute__((packed)) KeyboardReport { uint8_t mods, reserved, keys[6]; };
struct __attribute__((packed)) MouseReport { uint8_t buttons; int16_t x, y; int8_t wheel; };

static BLECharacteristic bleKeyboard, bleMouse, bleLeds;
static volatile bool bleConnected = false;

USBHostHIDKeyboard USBHostKeyboard;   // the core ships no instances; the sketch declares them
USBHostHIDMouse USBHostMouse;

// ------------------------------------------------------------------------- keyboard -> BLE
static void sendKeyboard(uint8_t mods, const uint8_t keys[6]) {
  if (!bleConnected) return;
  KeyboardReport r = {mods, 0, {0}};
  memcpy(r.keys, keys, 6);
  bleKeyboard.setValue((uint8_t *)&r, sizeof(r));
  bleKeyboard.notify();
}

static void onKeyboardReport(uint8_t mods, const uint8_t keys[6], void *) {
  sendKeyboard(mods, keys);           // every change, releases included, so no key gets stuck
  USBHostKeyboard.clear();
}

// ---------------------------------------------------------------------------- mouse -> BLE
// USB mice report up to 1000x/s, BLE carries ~100-130 reports/s: movement is summed and sent
// every MOUSE_INTERVAL_MS, button changes go out immediately so no click is lost.
static int32_t accX = 0, accY = 0, accWheel = 0;
static uint8_t mouseButtons = 0, sentButtons = 0;
static uint32_t lastMouseMs = 0;

static int32_t clampTo(int32_t v, int32_t lim) { return v > lim ? lim : (v < -lim ? -lim : v); }

static void sendMouse() {
  if (!bleConnected) { accX = accY = accWheel = 0; sentButtons = mouseButtons; return; }
  MouseReport r;
  r.buttons = mouseButtons;
  r.x = (int16_t)clampTo(accX, 32767);
  r.y = (int16_t)clampTo(accY, 32767);
  r.wheel = (int8_t)clampTo(accWheel, 127);
  accX -= r.x; accY -= r.y; accWheel -= r.wheel;   // keep any remainder for the next report
  bleMouse.setValue((uint8_t *)&r, sizeof(r));
  bleMouse.notify();
  sentButtons = mouseButtons;
  lastMouseMs = millis();
}

static void onMouseReport(int16_t x, int16_t y, uint8_t buttons, int8_t wheel, void *) {
  accX += x; accY += y; accWheel += wheel;
  mouseButtons = buttons & 0x1F;
  if (mouseButtons != sentButtons) sendMouse();
  USBHostMouse.clear();
}

static void flushMouse() {
  if ((accX || accY || accWheel) && millis() - lastMouseMs >= MOUSE_INTERVAL_MS) sendMouse();
}

// ------------------------------------------------------------- USB printer class driver
// TinyUSB has no printer *host* driver, so this small one claims class-7 interfaces and
// opens their bulk OUT pipe. TinyUSB calls these functions from its own host task.
static volatile uint8_t prnAddr = 0;      // USB address of the printer, 0 = none
static uint8_t prnEpOut = 0;
static volatile bool prnReady = false;    // configured and ready for data
static volatile bool prnBusy = false;     // a bulk transfer is in flight
static volatile bool prnFailed = false;
alignas(4) static uint8_t prnBuf[4096];   // internal RAM: the USB DMA cannot reach PSRAM
static volatile uint16_t prnLen = 0;
static uint16_t prnVid = 0, prnPid = 0;

static bool prnInit(void) { return true; }
static bool prnDeinit(void) { return true; }

static uint16_t prnOpen(uint8_t rhport, uint8_t daddr, const tusb_desc_interface_t *itf, uint16_t maxLen) {
  (void)rhport;
  if (prnAddr) return 0;                  // one printer at a time
  PrinterItf p = parsePrinterInterface((const uint8_t *)itf, maxLen);
  if (!p.epOutDesc || !tuh_edpt_open(daddr, (const tusb_desc_endpoint_t *)p.epOutDesc)) return 0;
  prnAddr = daddr;
  prnEpOut = p.epOutDesc[2];
  return p.consumed;
}

static bool prnSetConfig(uint8_t daddr, uint8_t itfNum) {
  tuh_vid_pid_get(daddr, &prnVid, &prnPid);
  prnReady = true;
  usbh_driver_set_config_complete(daddr, itfNum);
  return true;
}

static bool prnXferCb(uint8_t daddr, uint8_t ep, xfer_result_t result, uint32_t bytes) {
  (void)bytes;
  if (daddr == prnAddr && ep == prnEpOut) {
    prnFailed = (result != XFER_RESULT_SUCCESS);
    prnBusy = false;
  }
  return true;
}

static void prnClose(uint8_t daddr) {
  if (daddr != prnAddr) return;
  prnAddr = 0;
  prnReady = false;
  prnFailed = prnBusy;                    // abort a job that was mid-transfer
  prnBusy = false;
}

static const usbh_class_driver_t kPrinterDriver = {
  .name = "PRINTER",
  .init = prnInit,
  .deinit = prnDeinit,
  .open = prnOpen,
  .set_config = prnSetConfig,
  .xfer_cb = prnXferCb,
  .close = prnClose,
};

// TinyUSB asks the sketch for extra class drivers (weak default returns none).
extern "C" usbh_class_driver_t const *usbh_app_driver_get_cb(uint8_t *count) {
  *count = 1;
  return &kPrinterDriver;
}

// Runs inside the TinyUSB host task (tuh_* calls are not allowed from loop()).
static void prnStartTransfer(void *) {
  uint8_t a = prnAddr;
  if (a && usbh_edpt_claim(a, prnEpOut)) {
    if (usbh_edpt_xfer(a, prnEpOut, prnBuf, prnLen)) return;
    usbh_edpt_release(a, prnEpOut);
  }
  prnFailed = true;
  prnBusy = false;
}

// --------------------------------------------------------------- WiFi print server (port 9100)
static WiFiServer printServer(PRINT_PORT);
static WiFiClient printJob;
static bool wifiStarted = false, serverStarted = false;
static uint32_t jobBytes = 0;

static void servicePrinter() {
  if (!prnReady) {
    if (printJob) { printJob.stop(); LOG.println("[printer] unplugged, job dropped"); }
    return;
  }
  if (!wifiStarted) {                     // WiFi starts only when a printer is plugged in
    wifiStarted = true;
    LOG.printf("[printer] connected, joining WiFi \"%s\"\n", WIFI_SSID);
    WiFi.setHostname(HOSTNAME);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
  if (WiFi.status() != WL_CONNECTED) return;
  if (!serverStarted) {
    serverStarted = true;
    printServer.begin();
    if (MDNS.begin(HOSTNAME)) MDNS.addService("pdl-datastream", "tcp", PRINT_PORT);
    LOG.printf("[printer] ready: add a TCP/IP printer at %s (or %s.local), port %d\n",
               WiFi.localIP().toString().c_str(), HOSTNAME, PRINT_PORT);
  }

  if (!printJob) {
    printJob = printServer.accept();
    if (printJob) { jobBytes = 0; LOG.printf("[printer] job from %s\n", printJob.remoteIP().toString().c_str()); }
    return;
  }
  if (prnBusy) return;                    // printer still swallowing the last chunk (or out of paper)
  if (prnFailed) {
    LOG.println("[printer] USB transfer failed, job aborted");
    prnFailed = false;
    printJob.stop();
    return;
  }
  int n = printJob.available() ? printJob.read(prnBuf, sizeof(prnBuf)) : 0;
  if (n > 0) {
    prnLen = n;
    jobBytes += n;
    prnBusy = true;
    usbh_defer_func(prnStartTransfer, nullptr, false);
  } else if (!printJob.connected()) {
    LOG.printf("[printer] job done, %lu bytes\n", (unsigned long)jobBytes);
    printJob.stop();
  }
}

// ------------------------------------------------------------------------------ status LED
// blue blink = waiting for Bluetooth, blue = paired, yellow = printer joining WiFi,
// purple = printer online, green = printing, red = USB host failed
static bool usbOk = false;

static void serviceLed() {
  static uint32_t last = 0;
  if (millis() - last < 200) return;
  last = millis();
  uint8_t r = 0, g = 0, b = 0;
  bool blinkOn = (millis() / 500) % 2;
  if (!usbOk) r = 40;
  else if (printJob) g = 40;
  else if (prnReady && WiFi.status() == WL_CONNECTED) { r = 25; b = 40; }
  else if (prnReady) { r = 40; g = 30; }
  else if (bleConnected) b = 40;
  else if (blinkOn) b = 40;
  rgbLedWrite(STATUS_LED, r, g, b);
}

// ----------------------------------------------------------------------------------- setup
void setup() {
  LOG.begin(115200);
  LOG.println("\nWireless Peripheral Bridge (ESP32-S3)");

  // Bluetooth LE HID: one device that is both a keyboard and a mouse
  if (!BLE.begin(DEVICE_NAME)) LOG.println("[ble] init failed");
  BLESecurity sec = BLE.getSecurity();
  sec.setIOCapability(BLEIOCapability::NoInputNoOutput);   // "Just Works" pairing, no PIN
  sec.setAuthenticationMode(true, false, true);             // bond, no MITM, secure connections
  BLEServer server = BLE.createServer();
  server.onConnect([](BLEServer, const BLEConnInfo &) { bleConnected = true; LOG.println("[ble] connected"); });
  server.onDisconnect([](BLEServer, const BLEConnInfo &, uint8_t) {
    bleConnected = false;
    LOG.println("[ble] disconnected, advertising again");
    BLE.startAdvertising();
  });
  BLEHIDDevice hid(server);
  hid.manufacturer("DIY");
  hid.pnp(0x02, 0x303A, 0x8100, 0x0100);   // USB-IF vendor source, Espressif VID, any PID
  hid.hidInfo(0x00, 0x01);
  hid.reportMap(kReportMap, sizeof(kReportMap));
  hid.setBatteryLevel(100);
  bleKeyboard = hid.inputReport(1);
  bleMouse = hid.inputReport(2);
  bleLeds = hid.outputReport(1);
  bleLeds.onWrite([](BLECharacteristic &c, const BLEConnInfo &) {
    size_t n = 0;
    const uint8_t *v = c.getValue(&n);
    if (n) USBHostKeyboard.setLeds(v[0] & 0x07);   // Caps/Num/Scroll lock from the PC
  });
  server.start();
  BLEAdvertising adv = BLE.getAdvertising();
  adv.setAppearance(BLE_APPEARANCE_HID_KEYBOARD);
  adv.setScanResponse(true);
  adv.start();
  LOG.println("[ble] advertising - pair \"" DEVICE_NAME "\" from Bluetooth settings");

  // USB host: register handlers before begin() so devices already plugged in are claimed
  USBHostKeyboard.registerWithHost();
  USBHostKeyboard.setNotifyOnChangeOnly(true);
  USBHostKeyboard.setLockHandling(false);    // lock LEDs follow the PC instead
  USBHostKeyboard.setReportCallback(onKeyboardReport, nullptr);
  USBHostMouse.registerWithHost();
  USBHostMouse.setReportCallback(onMouseReport, nullptr);
  usbOk = USBHost.begin();
  LOG.println(usbOk ? "[usb] host ready - plug in a keyboard, mouse or printer"
                    : "[usb] host start FAILED - check Tools > USB Mode");
}

// ------------------------------------------------------------------------------------ loop
void loop() {
  USBHost.task();                            // runs the keyboard/mouse callbacks above

  static bool kbWas = false, mouseWas = false, prnWas = false;
  bool kb = USBHostKeyboard.mounted(), mouse = USBHostMouse.mounted();
  if (kb != kbWas) {
    LOG.println(kb ? "[usb] keyboard connected" : "[usb] keyboard removed");
    if (!kb) { static const uint8_t none[6] = {0}; sendKeyboard(0, none); }  // release all keys
    kbWas = kb;
  }
  if (mouse != mouseWas) {
    LOG.println(mouse ? "[usb] mouse connected" : "[usb] mouse removed");
    mouseWas = mouse;
  }
  if (prnReady != prnWas) {
    if (prnReady) LOG.printf("[usb] printer connected (VID %04X PID %04X)\n", prnVid, prnPid);
    else LOG.println("[usb] printer removed");
    prnWas = prnReady;
  }

  flushMouse();
  servicePrinter();
  serviceLed();
  delay(1);
}
