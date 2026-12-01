# ESP Smart Fan Controller

Simple firmware to control a standard 12 V PWM (4-pin PC) fan from an ESP8266 (NodeMCU v2) or ESP32 (ESP32-DevKit) using MQTT, targeted to be used with **Home Assistant**. It is a stripped-down version of the [PV-Boiler](https://github.com/arnova/pvboiler) controller firmware.

## Features

- Home Assistant (MQTT discovery) support: the fan shows up as a native HA `fan` entity (on/off + speed percentage)
- 25 kHz PWM output (configurable in `include/system.h`)
- Configurable minimum duty cycle (speed 1-100% maps to min. duty-100% duty cycle, so the fan doesn't stall at low speeds)
- Configuration via USB serial connection or network terminal connection (port 8000)
- OTA updates (via PlatformIO)

## Hardware

4-pin PC fan pinout: 1 = GND, 2 = +12 V, 3 = Tach, 4 = PWM.

- Power the fan from a 12 V supply and the ESP board from the same supply via a 12 V → 5 V buck converter (to `VIN`/`5V`). Connect all grounds together.
- Connect the fan's PWM input to `GPIO5` (`D1` on the NodeMCU v2) or `GPIO25` (ESP32-DevKit). For other boards, modify the GPIO definitions in `include/system.h`. The fan has its own pull-up (to max. 5 V) on its PWM input, so preferably drive it through an open-drain stage: an NPN transistor (e.g. BC547 with 1 kΩ base resistor) or a small N-channel MOSFET (e.g. 2N7002) with its collector/drain on the fan's PWM pin. This inverts the signal, so enable `FAN_PWM_INVERTED` in `include/system.h`.
- Most 4-pin fans keep spinning at a minimum speed at 0% duty cycle. To stop such a fan completely you'd need to switch its 12 V supply (not supported by this firmware).
- 3-pin fans (no PWM input) can be driven by a logic-level N-channel MOSFET in the fan's ground lead (with a flyback diode across the fan). Lower `FAN_PWM_FREQUENCY` in that case, depending on your MOSFET/driver.

## First Time Use

1. Flash the firmware using the USB serial connection with one of the `usb-xxxxx` PlatformIO-environments: `pio run -e usb-esp8266 -t upload` (or `usb-esp32`). You may need to customize `board` in `platformio.ini` for your specific ESP board first.
2. After the initial flash, future firmware updates can be done over-the-air (OTA): `pio run -e ota-esp8266 -t upload` (or `ota-esp32`). You may need to substitute the controller's IP address for `smartfan.local` in `upload_port` in case mDNS is not available in your network.
3. Connect to the terminal interface, either via the USB connection (115200 baud) or a socket connection to the device's IP at port 8000, using a terminal program (e.g. PuTTY). The network terminal is plain-text and also gives access to the stored WiFi and MQTT credentials, so only use it on a network you trust.
4. In the command terminal, `help` (+ `Enter`) will show all available commands. Initially, these operations must be performed:
   - Reset all settings to default with the `factoryreset`-command.
   - Set your WiFi network SSID with the `ssid`-command and its password with the `pass`-command.
   - Set your MQTT server IP with the `serverip`-command, and its username/password with the `mqttuser`/`mqttpass`-commands (may be empty).
   - Optionally set the minimum duty cycle of your fan with the `minduty`-command (default 20%).

## MQTT topics

With the default hostname (`SmartFan`):

| Topic                     | Description                                          |
|---------------------------|------------------------------------------------------|
| `SmartFan/fan/set`        | Switch fan on (`1`) or off (`0`)                     |
| `SmartFan/fan_speed/set`  | Set speed to 1-100% (also switches on), `0` = off    |
| `SmartFan/fan`            | Fan state (`1`/`0`)                                  |
| `SmartFan/fan_speed`      | Fan speed (%)                                        |
| `SmartFan/fan_duty`       | Actual PWM duty cycle (%)                            |
| `SmartFan/status`         | Availability (`online`/`offline`)                    |

Home Assistant publishes its commands retained, so the fan restores its last state after a reboot (as soon as it's connected to the MQTT broker).
