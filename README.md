# Wireless Peripheral Bridge

Make wired USB devices wireless. Plug a USB keyboard, mouse or printer into a small box:

- **Keyboard / mouse** show up on your PC or phone as a Bluetooth keyboard and mouse.
- **Printer** shows up on your WiFi as a network printer (raw TCP port 9100).

There are two separate builds. Each folder has its own code, circuit diagrams, 3D-printable case and step-by-step guide.

| | [ESP32-S3 build](esp32s3-build/) (recommended) | [Arduino build](arduino-build/) |
| --- | --- | --- |
| Keyboard + mouse | Bluetooth LE: Windows 10/11, macOS, Linux, Android, iOS | Bluetooth Classic HID: same systems |
| Printer | Yes, over WiFi (port 9100) | No: an Uno has no WiFi and 2 KB of RAM |
| Several devices at once | Yes, through a powered USB hub | Keyboard + mouse through a hub |
| Main parts | ESP32-S3 board + USB-A socket | Arduino Uno + USB Host Shield + RN-42 |
| Wiring | 4 wires, a fuse and a capacitor | Stacked shield, 4 wires, 2 resistors |
| Firmware size | 1.35 MB of 3 MB flash | 17.7 KB of 32 KB flash |

![ESP32-S3 build wiring](esp32s3-build/circuit/esp32s3_wiring_realistic.png)

## How it works

1. The ESP32-S3's native USB port acts as a USB **host**, like a PC's port, and reads the plugged-in device.
2. Keyboard and mouse reports are re-sent as Bluetooth LE HID reports. The PC's Caps/Num Lock state goes back to the keyboard LEDs.
3. When a printer is plugged in, the box joins your WiFi and listens on port 9100. Your PC's normal printer driver sends the job there, and the box passes the bytes to the printer's USB port.

The Arduino build does steps 1 and 2 with a USB Host Shield (MAX3421E) and an RN-42 Bluetooth HID module.

## Repository layout

```
esp32s3-build/
  README.md                         step-by-step guide for the ESP32-S3 build
  firmware/WirelessBridge_ESP32S3/  Arduino sketch (+ printer_desc.h)
  circuit/                          wiring diagrams: schematic + realistic view (SVG, PNG)
  case/                             OpenSCAD source, printable STL files, preview
arduino-build/
  README.md                         step-by-step guide for the Arduino build
  firmware/WirelessBridge_Arduino/  Arduino sketch (+ rn42_hid.h)
  circuit/                          wiring diagrams
  case/                             OpenSCAD source, printable STL files, preview
tests/
  test_bridge.cpp                   PC-side tests for the descriptor parser and RN-42 frames
```

## Quick start

- **ESP32-S3 build:** follow [esp32s3-build/README.md](esp32s3-build/README.md).
- **Arduino build:** follow [arduino-build/README.md](arduino-build/README.md).

## Project status

- Both sketches compile without warnings: ESP32-S3 with the `esp32` board package 4.0.0, Arduino on the Uno.
- The PC-side tests in [`tests/`](tests/) pass.
- The STL case files are closed solids, ready to slice.
- **Not yet tested on real hardware.** Start with one keyboard before adding a hub and a printer.

## Known limits

- One Bluetooth host and one printer at a time.
- Printers that need two-way communication with the PC may not print, such as some host-based HP LaserJets. Printers whose driver works on a Standard TCP/IP port usually do. Scanning is not supported.
- Phones cannot print through the box: it does not provide AirPrint or IPP.
- The print port has no password, so keep the box on a home network.
