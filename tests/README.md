# Tests

PC-side checks for the logic both firmwares rely on. They run on a computer, with no board attached:

- how the ESP32-S3 finds a printer's bulk OUT pipe in its USB descriptors (normal, bidirectional and broken descriptors)
- the exact RN-42 keyboard and mouse frames the Arduino sends

Run from this folder (needs `g++`):

```sh
g++ -std=c++17 -Wall -Wextra \
    -I../esp32s3-build/firmware/WirelessBridge_ESP32S3 \
    -I../arduino-build/firmware/WirelessBridge_Arduino \
    test_bridge.cpp -o test_bridge && ./test_bridge
```

Expected output: `all tests passed`.
