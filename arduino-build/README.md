# Arduino build

A USB keyboard and/or mouse becomes a Bluetooth keyboard and mouse. The USB Host Shield reads the device, the Uno turns each report into an RN-42 "raw HID" frame, and the RN-42 sends it over Bluetooth. Printers are not supported on this build: an Uno has no WiFi and only 2 KB of RAM.

![Wiring, realistic view](circuit/arduino_wiring_realistic.png)

## Contents

1. [Parts](#1-parts)
2. [Why not a normal HC-05, HC-06 or HM-10?](#2-why-not-a-normal-hc-05-hc-06-or-hm-10)
3. [Wiring](#3-wiring)
4. [Install the software](#4-install-the-software)
5. [Configure the RN-42 (first time only)](#5-configure-the-rn-42-first-time-only)
6. [Upload and pair](#6-upload-and-pair)
7. [Print and assemble the case](#7-print-and-assemble-the-case)
8. [Troubleshooting](#8-troubleshooting)

## 1. Parts

| Part | Qty | Notes |
| --- | --- | --- |
| Arduino Uno R3 | 1 | |
| USB Host Shield 2.0 (MAX3421E chip) | 1 | Clones may need two solder jumpers bridged (step 3) |
| RN-42 or RN-42-HID Bluetooth module on a breakout, or an HC-05 re-flashed with RN-42 HID firmware | 1 | A normal HC-05 / HC-06 will **not** work (step 2) |
| Resistors 1 kΩ and 2 kΩ | 1 each | Voltage divider; two 1 kΩ in series also make 2 kΩ |
| Jumper wires | 5 | |
| 5 V power bank + USB-B cable | 1 | |
| M3 × 6 mm screws | 4 | Uno to the case standoffs |
| M3 × 8–10 mm self-tapping screws | 2 | Case lid |

## 2. Why not a normal HC-05, HC-06 or HM-10?

- **HC-05 / HC-06** only work as a wireless serial cable (SPP). The PC sees them as a COM port, not a keyboard, so the bytes you send never become key presses. iPhones do not show them at all.
- **HM-10 / AT-09 style BLE modules** are the same kind of serial pipe, and their firmware gives no control over the Bluetooth services a keyboard needs.
- **An HC-05 re-flashed with RN-42 HID firmware** does work: it uses the same commands as a real RN-42. Re-flashing needs a USB-to-SPI programmer, and a mistake can brick the module.

## 3. Wiring

Plug the USB Host Shield onto the Uno. Many clone shields ship with the **5V** and **3.3V** solder jumpers open: bridge them with solder.

The RN-42 runs on 3.3 V, so the Uno's 5 V transmit line goes through a voltage divider.

| Arduino pin | Through | RN-42 pin | Wire |
| --- | --- | --- | --- |
| 3.3V | | VDD (bare RN-42) | Orange |
| D2 (transmit) | R1 1 kΩ in series, R2 2 kΩ from UART_RX to GND | UART_RX | Blue |
| D3 (receive) | | UART_TX | Purple |
| GND | | GND | Black |

- Using an HC-05 breakout re-flashed with RN-42 HID firmware? Feed its VCC from **5V** instead (its board has its own 3.3 V regulator). Keep the divider.
- The shield itself uses D9–D13, so do not wire anything else to those pins.
- A bare RN-42 runs on 3.3 V only: never connect its pins straight to 5 V.

Schematic version of the same wiring:

![Wiring schematic](circuit/arduino_wiring.png)

## 4. Install the software

1. Install Arduino IDE 2.
2. **Library Manager:** install **USB Host Shield Library 2.0**.
3. **Tools → Board → Arduino Uno.**
4. Open `firmware/WirelessBridge_Arduino/WirelessBridge_Arduino.ino`. Keep `rn42_hid.h` in the same folder.

## 5. Configure the RN-42 (first time only)

1. Set `RN42_CONFIGURE` to `1` at the top of the sketch and upload.
2. Open the Serial Monitor at **115200** and wait for `RN-42 configured`.
3. Set `RN42_CONFIGURE` back to `0` and upload again.

This must run within 60 seconds of the RN-42 powering up, before anything pairs with it. The module keeps the settings after power-off. The sketch sends:

| Command | Meaning |
| --- | --- |
| `S~,6` | Switch to the HID (keyboard/mouse) profile |
| `SH,0230` | Act as a keyboard + mouse combo |
| `SN,Wireless-Bridge` | Bluetooth name |
| `R,1` | Reboot to apply |

## 6. Upload and pair

1. With `RN42_CONFIGURE` set to `0`, upload the sketch.
2. Plug in the keyboard and/or mouse (both at once through a hub). The Serial Monitor shows `USB device connected`.
3. Pair **Wireless-Bridge** from your PC or phone's Bluetooth settings. If it asks for a PIN, use **1234**, the RN-42 default.

The sketch forwards the simple "boot" reports every USB keyboard and mouse supports: letters, numbers, F-keys, arrows, clicks and movement. The scroll wheel works only on mice that send it in boot mode, and media keys such as volume are not forwarded.

## 7. Print and assemble the case

![Case](case/arduino_case_preview.png)

| File | Size (mm) |
| --- | --- |
| `case/arduino_case_base.stl` | 107 × 61 × 33 |
| `case/arduino_case_lid.stl` | 107 × 61 × 5 |

**Print settings:** PLA or PETG, 0.2 mm layers, 3 walls, 20% infill, no supports; the lid prints top-face down. To adjust the fit, open `case/arduino_case.scad` in [OpenSCAD](https://openscad.org), change the numbers at the top, press F6, then File → Export → STL.

**Assembly:**

1. Screw the Uno onto the 4 standoffs, with its USB-B and power jack in the left-wall openings.
2. Plug the shield on top. Its USB-A socket lines up with the long **KEYBOARD / MOUSE** slot.
3. Tape the RN-42 in the right-hand bay, antenna end away from the Uno.
4. Fit the lid. Its lip holds the left end; 2 screws hold the bay end.

## 8. Troubleshooting

| Symptom | Likely cause | Fix |
| --- | --- | --- |
| `USB Host Shield not found` | Shield jumpers open or no 5 V | Bridge the 5V and 3.3V jumpers; power from USB-B |
| Pairs, but no keys arrive | RN-42 not in HID mode, or RX wire wrong | Run step 5 again; check D2 → R1 → UART_RX |
| Missed or wrong keys | Software serial at 115200 is marginal | Add `rn42Command("SU,96");` before `R,1` in `configureRn42()`, run step 5, then set `BT_BAUD` to 9600 |
| "Wireless-Bridge" not in the Bluetooth list | Module still in serial (SPP) mode | Run step 5 again |
