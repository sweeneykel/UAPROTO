# Camera Analysis

An ESP32-S3 T-Camera application that samples four regions of a camera image and compares their average RGB values with prototype lookup ranges.

## Functionality

- Streams camera video over Wi-Fi with four numbered sampling guides.
- Captures all four regions from one frame using the encoder push button or the browser's **Take RGB sample** button.
- Displays RGB readings and lookup results in the browser; rotate the encoder to view squares 1–4 on the OLED, without wrapping at either end.
- Holds readings and results until the next successful sample or restart. Failed captures preserve the previous results.
- Uses the encoder LED to show green when ready, yellow for at least 10 seconds after sampling starts, and red if any region has no match.
- Supports encoder sampling and OLED results without an open browser. Missing encoder or OLED hardware does not stop the camera.

## Hardware

- LILYGO T-Camera S3 with OV2640 camera.
- SSD1306 OLED on the onboard I²C bus: SDA GPIO7, SCL GPIO6.
- SparkFun Qwiic Twist on the quick-connect: **SDA GPIO15, SCL GPIO16**, 3.3V and common GND. The encoder uses software I²C at address `0x3F`.

## Getting started

Open `camera_analysis_outline.ino` in Arduino IDE, configure Wi-Fi in `secrets.h`, and upload using the board settings that worked for `camera_demo`. Required libraries are XPowersLib and U8g2, alongside Arduino-ESP32.

Open Serial Monitor at **115200 baud** and visit the printed camera URL from a device on the same network.

Edit `camera_lookup_table.h` to adjust the per-square RGB ranges and result labels. Readings outside the configured ranges show `NO MATCH - code TBD`. These are prototype color comparisons; readings depend on lighting and camera settings.
