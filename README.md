# ESP8266 RC Car (Manual + Line Follower)

Wi-Fi RC car built with an **ESP8266 (NodeMCU)**, **MX1508** dual motor driver, and two DC motors. It supports:
- **Manual mode** (web remote control over Wi-Fi)
- **Line follower mode** (2 IR sensors)

![RC Car](car-photo.jpg)

## Features

- ESP8266 creates a Wi-Fi access point (`RC-CAR`)
- Mobile-friendly web control page (hold-to-move buttons)
- Independent drive and steering control (can drive + steer at the same time)
- Line follow mode toggle from the web page
- Speed slider (PWM)
- Safety timeout (motors stop if connection/commands stall in manual mode)

## Hardware

- ESP8266 NodeMCU (ESP-12E)
- MX1508 dual H-bridge motor driver
- 2x DC motors
  - Rear motor: forward/backward (2 wheels)
  - Front motor: left/right steering (2 wheels)
- 2x IR line sensors (digital output, e.g. TCRT5000)
- Battery for motors (within motor/driver rating, commonly 6–9V)
- Stable 5V supply for NodeMCU (VIN) with common ground

## Pinout (NodeMCU + MX1508 + Sensors)

| Module pin | NodeMCU | GPIO | Function |
|---|---|---|---|
| MX1508 IN1 (Motor A) | D1 | GPIO5 | Drive forward |
| MX1508 IN2 (Motor A) | D2 | GPIO4 | Drive backward |
| MX1508 IN3 (Motor B) | D5 | GPIO14 | Steer left |
| MX1508 IN4 (Motor B) | D6 | GPIO12 | Steer right |
| Left IR sensor OUT | D7 | GPIO13 | Left line sensor |
| Right IR sensor OUT | D0 | GPIO16 | Right line sensor |
| Sensor VCC | 3V3/5V (per sensor) | - | Sensor power |
| Sensor GND | GND | - | Common ground |
| MX1508 motor VCC | Battery + | - | Motor supply |
| MX1508 GND | Battery GND + ESP GND | - | Common ground |

> Notes:
> - Do **not** power motors from the ESP8266 3.3V pin.
> - Keep a common ground between ESP, MX1508, sensors, and battery.
> - If your sensor logic is inverted, change `LINE_DETECTED` in the code.

## How to Use

1. Flash `esp8266-rc-car.ino` to the ESP8266 (Arduino IDE / Arduino CLI, board: NodeMCU 1.0).
2. Power the car.
3. Connect your phone/laptop to Wi-Fi:
   - SSID: `RC-CAR`
   - Password: `12345678`
4. Open `http://192.168.4.1` in a browser.
5. Use **Manual** mode for remote control, or switch to **Line Follow** mode for automatic line tracking.

## Configuration

Edit these values in `esp8266-rc-car.ino`:

- `AP_SSID` / `AP_PASS` - Wi-Fi name and password
- `driveSpeed` / `steerSpeed` / `followSpeed` - PWM speed (0-1023)
- `SENSOR_LEFT` / `SENSOR_RIGHT` - sensor pins
- `LINE_DETECTED` - sensor value that means line detected (`LOW` or `HIGH`)
- `COMMAND_TIMEOUT_MS` - manual-mode safety stop timeout

## Files

- `esp8266-rc-car.ino` - ESP8266 firmware + embedded web UI
- `car-photo.jpg` - car photo
