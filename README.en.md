# Tilt 2048 | MicroPython

[繁體中文](README.md)

**Project date: 2023/01/12** · Final project for a hands-on Python IoT course

Play 2048 by tilting the controller instead of using a keyboard. The ESP8266 runs the game, tracks the score, and updates the OLED. The ESP32 reads the MPU6050, sends tilt directions over GPIO, and receives the final score from the ESP8266 over the local network. Wi-Fi credentials in this repository are placeholders.

## System architecture

![System architecture and game flow for Tilt 2048](docs/architecture.en.png)

[View the SVG diagram](docs/architecture.en.svg)

The ESP32 reads the MPU6050 over I²C and sends the direction to the ESP8266 over three GPIO lines. The ESP8266 drives the SSD1306 over I²C. At game over, it signals the ESP32 over a separate GPIO line, then sends the score in an HTTP request over Wi-Fi.

## Firmware entry points

- [`esp8266/main.py`](esp8266/main.py): Game logic, SSD1306 display, direction input, and score submission. Originally `ESP8266/main013.py`.
- [`esp32/main.py`](esp32/main.py): MPU6050 readings, direction detection, and the HTTP score receiver. Originally `ESP32/main004.py`. The sensor code is included, so no separate `mpu6050.py` is needed.

## Parts and wiring

You'll need an ESP8266, an ESP32, a 128×64 I²C SSD1306 OLED, an MPU6050, jumper wires, and two USB cables. The numbers below are **GPIO numbers**, not the `D` labels on some boards. Disconnect power before wiring, connect the boards to a common ground, and use 3.3 V logic. If each board is powered over USB, do not tie their power outputs together.

- **ESP8266 → SSD1306:** GPIO4 → SDA, GPIO5 → SCL. Default OLED address: `0x3C`.
- **ESP32 → MPU6050:** GPIO21 → SDA, GPIO22 → SCL. Sensor address: `0x68` (connect AD0 to GND if the module exposes it).
- **ESP32 → ESP8266:** GPIO19 → GPIO14 (direction valid), GPIO18 → GPIO12 (high bit), GPIO5 → GPIO13 (low bit). When the valid line is high, `00` means forward/up, `01` left, `10` backward/down, and `11` right.
- **ESP8266 → ESP32:** GPIO0 → GPIO34 (game-over signal). GPIO0 is also an ESP8266 boot strap pin, so do not let external wiring pull it low during reset.
- Connect each module's VCC to its board's 3.3 V supply after checking that the module supports it. Connect both modules to ground.

## Setup and upload

1. Install compatible MicroPython firmware on each board. Both boards need `urequests`; the ESP8266 also needs `ssd1306`. If the modules are missing, connect one board at a time and use [mpremote](https://docs.micropython.org/en/latest/reference/mpremote.html): run `mpremote mip install urequests` on each board and `mpremote mip install ssd1306` on the ESP8266.
2. Copy each `main.py` **outside the Git working tree** before editing. Replace `"YOUR_WIFI_SSID"` and `"YOUR_WIFI_PASSWORD"` in both copies with the credentials for the same trusted Wi-Fi network. In the ESP8266 copy, replace `192.0.2.10` with the ESP32's LAN IP address. You can find it in your router's DHCP client list. Do not commit files containing real credentials.
3. Connect each board in turn. From the directory containing that board's configured copy, run `mpremote fs cp main.py :main.py`, then restart the board. If both boards are connected, select the correct serial port with `mpremote connect` before uploading.

## How to play

1. When the ESP8266 connects to Wi-Fi, the OLED shows the welcome screen. Tilt backward twice to start, then tilt in any of the four directions to move the tiles.
2. When no tiles can move or merge, the ESP8266 signals the ESP32 on GPIO0 and sends `GET /?score=<score>` to the ESP32 on TCP port 80.
3. At the game-over screen, tilt forward twice to return to the welcome screen.

The original project sent score notifications through IFTTT and LINE Notify. The webhook key is not included, and the firmware does not call the webhook by default. The local score endpoint is unencrypted and unauthenticated; do not forward port 80 to the internet.

## Hardware demo

The [photo gallery](docs/photos/README.md) shows the hardware, startup screen, tilt controls, and final score.

[<img src="docs/photos/01-hardware-and-connection.jpg" width="220" alt="Hardware and startup screen">](docs/photos/README.md)
[<img src="docs/photos/04-gameplay.jpg" width="220" alt="The 4×4 board during a game">](docs/photos/README.md)
[<img src="docs/photos/10-game-over.jpg" width="220" alt="Game-over screen and score">](docs/photos/README.md)

![Original IFTTT and LINE Notify message showing a score of 7920](docs/photos/11-ifttt-line-notify.jpg)
