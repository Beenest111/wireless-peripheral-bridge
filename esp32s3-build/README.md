# ESP32-S3 build

One ESP32-S3 box: a USB keyboard or mouse becomes a Bluetooth LE keyboard/mouse, and a USB printer becomes a WiFi printer. Keyboard, mouse and printer can all work at once through a powered USB hub.

![Wiring, realistic view](circuit/esp32s3_wiring_realistic.png)

## Contents

1. [Parts](#1-parts)
2. [Prepare the board](#2-prepare-the-board)
3. [Wiring](#3-wiring)
4. [Install the software](#4-install-the-software)
5. [Configure and upload](#5-configure-and-upload)
6. [Pair the keyboard and mouse](#6-pair-the-keyboard-and-mouse)
7. [Set up the printer](#7-set-up-the-printer)
8. [Print and assemble the case](#8-print-and-assemble-the-case)
9. [Status LED](#9-status-led)
10. [Troubleshooting](#10-troubleshooting)

## 1. Parts

| Part | Qty | Notes |
| --- | --- | --- |
| ESP32-S3-DevKitC-1 board (N16R8 or N8R2) with two USB ports | 1 | Must be an **S3**: the S2 has no Bluetooth, and the C3 and original ESP32 cannot act as a USB host |
| USB-A female breakout board | 1 | Or a USB-C OTG adapter (no-solder option, step 3) |
| PTC resettable fuse, 500 mA | 1 | Protects the board from a shorted cable |
| Electrolytic capacitor, 100 µF, 10 V or higher | 1 | Stops the board resetting when you plug a device in |
| Hook-up wire: red, white, green, black (about 10 cm each) | 4 | |
| 5 V USB charger or power bank (2 A or more) + USB-C cable | 1 | |
| Powered USB hub | optional | Keyboard, mouse and printer together |
| M3 × 8–10 mm self-tapping screws | 4 | Case lid |
| Double-sided foam tape, hot glue | | Hold the board and breakout in the case |

## 2. Prepare the board

Most N16R8 clones (YD-ESP32-S3 and similar) have three solder pads marked **IN-OUT**, **USB-OTG** and **RGB**, all open.

- **IN-OUT: bridge it with solder.** While it is open, the 5V pin gives only about 2 V when the board runs from USB, and your keyboard gets no power.
- **RGB: bridge it**, or the status LED stays dark.
- **USB-OTG: leave it open**, unless you use the no-solder option in step 3.

Once IN-OUT is bridged, never feed a second power supply into the 5V pin.

## 3. Wiring

Four wires connect the board's native USB pins to a USB-A socket. Power goes into the board's **COM** port, which also carries the Serial Monitor. Leave the board's port marked **USB** empty: its pins are the ones wired to the socket.

| ESP32-S3 pin | Through | USB-A breakout pin | Wire |
| --- | --- | --- | --- |
| 5V (left header, 2nd pin from the USB end) | F1: 500 mA PTC fuse | VBUS / VCC | Red |
| GPIO19 (USB D−) | | D− | White |
| GPIO20 (USB D+) | | D+ | Green |
| GND | | GND | Black |

1. Solder the four wires to the 5V, GND, GPIO19 and GPIO20 header pins. Plug-on jumper wires also work, but then raise `pcb_z` in the case file to 22.
2. Put the fuse in the red wire.
3. Solder C1 (100 µF) across the breakout's VCC and GND pins: long leg (+) to VCC, striped side (−) to GND.
4. Keep the white and green wires 10 cm or shorter and twist them together.
5. Before powering up, check with a multimeter that VCC and GND are not shorted.

**No-solder option:** skip the breakout. Plug a USB-C OTG adapter into the board's **USB** port and bridge the **USB-OTG** pad, so that port gets 5 V. Power still goes into the COM port. You lose the fuse and capacitor protection.

Schematic version of the same wiring:

![Wiring schematic](circuit/esp32s3_wiring.png)

## 4. Install the software

The sketch needs the `esp32` board package **4.0.0 or newer** and no extra libraries: its USB host, Bluetooth and WiFi code all come with the board package. Older 3.x packages will not compile it.

1. Install Arduino IDE 2.
2. **File → Preferences → Additional boards manager URLs:** add
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. **Boards Manager:** install **esp32 by Espressif Systems**, version 4.0.0 or newer.

## 5. Configure and upload

1. Open `firmware/WirelessBridge_ESP32S3/WirelessBridge_ESP32S3.ino`. Keep `printer_desc.h` in the same folder.
2. For the printer feature, set `WIFI_SSID` and `WIFI_PASSWORD` near the top of the sketch. Use a 2.4 GHz network: the ESP32-S3 has no 5 GHz radio.
3. Set the **Tools** menu:

   | Setting | Value | Why |
   | --- | --- | --- |
   | Board | ESP32S3 Dev Module | Matches the DevKitC-1 and its clones |
   | USB Mode | USB-OTG (TinyUSB) | The USB host needs the OTG controller |
   | USB CDC On Boot | Disabled | With CDC enabled, the OTG port is taken and the host cannot start |
   | Partition Scheme | Huge APP (3MB No OTA/1MB SPIFFS) | The firmware is 1.35 MB; the default slot holds 1.2 MB |

4. Connect the board's **COM** port to your PC, choose its port and press **Upload**. If the upload fails, hold **BOOT**, tap **RST**, release **BOOT** and try again.
5. Open the Serial Monitor at **115200**. You should see `[ble] advertising` and `[usb] host ready`.

Settings at the top of the sketch:

| Setting | Default | What it does |
| --- | --- | --- |
| `DEVICE_NAME` | Wireless Bridge | Name in the Bluetooth list |
| `WIFI_SSID`, `WIFI_PASSWORD` | placeholders | Your WiFi, for the printer |
| `HOSTNAME` | wireless-bridge | Printer address `wireless-bridge.local` |
| `PRINT_PORT` | 9100 | Raw printing port |
| `STATUS_LED` | RGB_BUILTIN (GPIO48) | Use 38 on a DevKitC-1 v1.1 |
| `MOUSE_INTERVAL_MS` | 8 | How often mouse movement is sent over Bluetooth |

## 6. Pair the keyboard and mouse

Pair once and the box reconnects by itself every time it powers up. No PIN is needed.

1. Power the box through the COM port. The LED blinks blue.
2. Plug the keyboard or mouse into the USB-A socket (both at once through a hub). The Serial Monitor shows `[usb] keyboard connected` or `[usb] mouse connected`.
3. Pair **Wireless Bridge** from your device:
   - Windows 10/11: Settings → Bluetooth & devices → Add device → Bluetooth
   - macOS: System Settings → Bluetooth
   - Android: Settings → Connected devices → Pair new device
   - iPhone/iPad: Settings → Bluetooth
4. The LED turns solid blue. Type and move the mouse.

The box connects to one PC or phone at a time. To switch, remove **Wireless Bridge** from the first device's Bluetooth list, then pair the second. Caps Lock and Num Lock lights follow the PC. Unplugging the keyboard releases every held key.

## 7. Set up the printer

The box turns a USB printer into a raw network printer on port 9100, the kind called *HP JetDirect* or *AppSocket*. Your computer still uses the printer's own driver; the box only carries the bytes.

1. Install the printer's normal driver on your computer.
2. Make sure `WIFI_SSID` and `WIFI_PASSWORD` are set and uploaded.
3. Plug the printer's USB cable into the box (or the hub) and switch the printer on. The LED goes yellow, then purple.
4. Read the address in the Serial Monitor: `[printer] ready: add a TCP/IP printer at 192.168.x.x`. `wireless-bridge.local` also works.
5. In your router, reserve that IP address for the box (DHCP reservation).
6. Add the printer:
   - **Windows 10/11:** Settings → Bluetooth & devices → Printers & scanners → Add device → **Add manually** → *Add a printer using an IP address or hostname* → Device type **TCP/IP Device** → enter the IP → untick *Query the printer* → pick the driver. Then check **Printer properties → Ports → Configure Port**: protocol **Raw**, port **9100**.
   - **macOS:** System Settings → Printers & Scanners → Add Printer → **IP** tab → Address = the IP, Protocol = **HP Jetdirect – Socket** → *Use: Select Software* → the driver.
   - **Linux (CUPS):** add a network printer of type **AppSocket/HP JetDirect** with URI `socket://<IP>:9100`.
7. Print a test page. The Serial Monitor shows `job from …`, then `job done, N bytes`.

Phones cannot print through the box: they need AirPrint or IPP. Jobs from several computers queue up and print one after another.

## 8. Print and assemble the case

![Case](case/esp32s3_case_preview.png)

| File | Size (mm) |
| --- | --- |
| `case/esp32s3_case_base.stl` | 107 × 45 × 28 |
| `case/esp32s3_case_lid.stl` | 107 × 45 × 5 |

**Print settings:** PLA or PETG, 0.2 mm layers, 3 walls, 20% infill, no supports. Print each part the way it sits in the file; the lid prints top-face down. Print the lid in white or natural PLA so the LED shows through its thin window.

**Adjusting the fit:** open `case/esp32s3_case.scad` in [OpenSCAD](https://openscad.org) and change the numbers at the top. The likely ones are `board_l` (62.7 mm for the official DevKitC-1, about 69 mm for most clones) and `pcb_z` (room under the board for wires). Press F6, then File → Export → STL.

**Assembly:**

1. Stick foam tape on the rib. Push the board down so its USB ports sit in the **POWER** opening.
2. Set the USB-A breakout on the shelf, socket through the **DEVICES** opening, and fix it with hot glue.
3. Flip the lid over its long edge so the LED window sits over the POWER end. Fix it with 4 screws.

## 9. Status LED

| Colour | Meaning |
| --- | --- |
| Blinking blue | Waiting for a Bluetooth connection |
| Blue | Paired with a PC or phone |
| Yellow | Printer plugged in, joining WiFi |
| Purple | Printer online |
| Green | Printing |
| Red | USB host failed to start |

## 10. Troubleshooting

| Symptom | Likely cause | Fix |
| --- | --- | --- |
| Compile error about `USBHost.h`, `BLE.h` or `BLEHIDDevice` | Board package older than 4.0.0 | Update **esp32 by Espressif Systems** |
| "Sketch too big" | Default partition holds 1.2 MB | Partition Scheme → **Huge APP** |
| LED red, `[usb] host start FAILED` | USB Mode or CDC On Boot set wrong | USB Mode **USB-OTG (TinyUSB)**, USB CDC On Boot **Disabled** |
| Serial Monitor stays blank | Cable is in the **USB** port | Use the **COM** port |
| Keyboard or mouse never shows as connected | IN-OUT pad open, no 5 V at the socket, or D+/D− swapped | Bridge IN-OUT; measure 5 V at VBUS; swap the white and green wires |
| Board restarts when you plug something in | Start-up current surge | Fit C1 (100 µF), or use a powered hub |
| Paired, but nothing types | Old pairing left on the PC | Remove **Wireless Bridge** and pair again |
| Stuck on yellow with a printer plugged in | Wrong WiFi details, or a 5 GHz network | Use a 2.4 GHz network and re-upload |
| Print job sent, nothing prints | Printer needs two-way communication, or port not Raw 9100 | Check the port settings; some host-based printers are not supported |

Gaming mice reporting 1000 times a second are paced to about 125 Bluetooth reports a second. Movement between reports is added up, but it feels less smooth than the cable.
