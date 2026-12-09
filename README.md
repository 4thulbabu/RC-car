# ESP8266 Remote Control RC Car

Wi-Fi remote control car built with an **ESP8266 (NodeMCU)**, **MX1508** dual motor driver, and two DC motors. The ESP8266 hosts a web control page over its own Wi-Fi access point.

![RC Car](car-photo.jpg)

## Features

- ESP8266 creates a Wi-Fi access point (`RC-CAR`)
- Mobile-friendly web control page (hold-to-move buttons)
- Independent drive and steering control (can drive + steer at the same time)
- Speed slider (PWM)
- Safety timeout (motors stop if connection/commands stall)

## Hardware

- ESP8266 NodeMCU (ESP-12E)
- MX1508 dual H-bridge motor driver
- 2x DC motors
  - Rear motor: forward/backward (2 wheels)
  - Front motor: left/right steering (2 wheels)
- Battery for motors (within motor/driver rating, commonly 6–9V)
- Stable 5V supply for NodeMCU (VIN) with common ground

## Pinout (NodeMCU + MX1508)

| MX1508 pin | NodeMCU | GPIO | Function |
|---|---|---|---|
| IN1 (Motor A) | D1 | GPIO5 | Drive forward |
| IN2 (Motor A) | D2 | GPIO4 | Drive backward |
| IN3 (Motor B) | D5 | GPIO14 | Steer left |
| IN4 (Motor B) | D6 | GPIO12 | Steer right |
| VCC | Battery + | - | Motor supply |
| GND | Battery GND + ESP GND | - | Common ground |

> Do **not** power motors from the ESP8266 3.3V pin. Use a common ground between ESP, driver, and battery.

## How to Use

1. Flash `esp8266-rc-car.ino` to the ESP8266 (Arduino IDE / Arduino CLI, board: NodeMCU 1.0).
2. Power the car.
3. Connect your phone/laptop to Wi-Fi:
   - SSID: `RC-CAR`
   - Password: `12345678`
4. Open `http://192.168.4.1` in a browser.
5. Hold direction buttons to move, release to stop.

## Configuration

Edit these values in `esp8266-rc-car.ino`:

- `AP_SSID` / `AP_PASS` - Wi-Fi name and password
- `driveSpeed` / `steerSpeed` - PWM speed (0-1023)
- `COMMAND_TIMEOUT_MS` - safety stop timeout

## Files

- `esp8266-rc-car.ino` - ESP8266 firmware + embedded web UI
