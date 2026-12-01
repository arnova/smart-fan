# ESP Smart Fan Controller

Simple firmware to control the speed of a fan using PWM from an ESP8266 (NodeMCU v2) or ESP32 (ESP32-DevKit) using MQTT, targeted to be used with **Home Assistant**. It is a stripped-down version of the [PV-Boiler](https://github.com/arnova/pvboiler) controller firmware.

## Features

- Home Assistant (MQTT discovery) support: the fan shows up as a native HA `fan` entity (on/off + speed percentage)
- 25 kHz PWM output (configurable in `include/system.h`)
- Configurable minimum duty cycle (speed 1-100% maps to min. duty-100% duty cycle, so the fan doesn't stall at low speeds)
- Configuration via USB serial connection or network terminal connection (port 8000)
- OTA updates (via PlatformIO)

## Hardware

The fan PWM output is `GPIO5` (`D1` on the NodeMCU v2) or `GPIO25` (ESP32-DevKit). For other boards, modify the GPIO definitions in `include/system.h`.

### Default: 5 V 3-pin fan (powered from USB)

By default a 5 V 3-pin fan is used (pinout: black = GND, red = +5 V, yellow = Tach (not used)), so the fan and the ESP board can both be powered from a single USB supply.

> **Note:** Never connect the fan directly to the GPIO PWM output! A GPIO pin only provides 3.3 V and a few mA (~12 mA max.), while a fan needs 5 V and typically 50-300 mA. The GPIO PWM output must drive a (small) N-channel MOSFET, which switches the fan on and off.

![Wiring of a 5 V 3-pin fan](pictures/fan_wiring.svg)

- Connect the fan's +5 V (red) to the board's `VIN`/`5V` pin (the USB 5 V).
- Switch the fan's ground (black) with a small N-channel MOSFET (T1, low-side), e.g. a BS170 (TO-92): source to GND, drain to the fan's black wire, gate to the PWM output through a ~100 Ω resistor (R1), plus a ~100 kΩ pull-down (R2) from gate to GND so the fan stays off while the ESP boots. BS170 pinout (flat side facing you, leads down): D, G, S.
- Note that the BS170 isn't a true logic-level MOSFET (gate threshold 0.8-3 V), so with the ESP's 3.3 V gate drive it's only suited for small fans (up to ~150 mA). For bigger fans use a logic-level MOSFET that fully switches on at 3.3 V, e.g. an AO3400 or IRLML2502 (SMD).
- Place a flyback diode (D1, e.g. 1N4148 or 1N5819) across the fan: cathode to +5 V, anode to the fan's black wire.
- Make sure the USB supply can deliver the fan's current on top of the ESP's (~250 mA during WiFi transmission). On most boards the USB 5 V passes through a protection diode on its way to `VIN`, which also limits the available current (typically ~500 mA-1 A).
- 3-pin fans need a higher duty cycle to keep running than PWM fans: set the minimum duty cycle with the `minduty`-command, e.g. to 30-40%. Since the fan's supply is switched, it stops completely when switched off.

### Alternative: 12 V 4-pin PWM (PC) fan

4-pin PC fan pinout: 1 = GND, 2 = +12 V, 3 = Tach, 4 = PWM.

- Power the fan from a 12 V supply and the ESP board from the same supply via a 12 V → 5 V buck converter (to `VIN`/`5V`). Connect all grounds together.
- Connect the fan's PWM input to the PWM output. The fan has its own pull-up (to max. 5 V) on its PWM input, so preferably drive it through an open-drain stage: an NPN transistor (e.g. BC547 with 1 kΩ base resistor) or a small N-channel MOSFET (e.g. 2N7002) with its collector/drain on the fan's PWM pin. This inverts the signal, so enable `FAN_PWM_INVERTED` in `include/system.h`.
- Most 4-pin fans keep spinning at a minimum speed at 0% duty cycle. To stop such a fan completely you'd need to switch its 12 V supply (not supported by this firmware).

## First Time Use

1. Flash the firmware using the USB serial connection with one of the `usb-xxxxx` PlatformIO-environments: `pio run -e usb-esp8266 -t upload` (or `usb-esp32`). You may need to customize `board` in `platformio.ini` for your specific ESP board first.
2. After the initial flash, future firmware updates can be done over-the-air (OTA): `pio run -e ota-esp8266 -t upload` (or `ota-esp32`). You may need to substitute the controller's IP address for `smartfan.local` in `upload_port` in case mDNS is not available in your network.
3. Connect to the terminal interface, either via the USB connection (115200 baud) or a socket connection to the device's IP at port 8000, using a terminal program (e.g. PuTTY). The network terminal is plain-text and also gives access to the stored WiFi and MQTT credentials, so only use it on a network you trust.
4. In the command terminal, `help` (+ `Enter`) will show all available commands. Initially, these operations must be performed:
   - Reset all settings to default with the `factoryreset`-command.
   - Set your WiFi network SSID with the `ssid`-command and its password with the `pass`-command.
   - Set your MQTT server IP with the `serverip`-command, and its username/password with the `mqttuser`/`mqttpass`-commands (may be empty).
   - Set the minimum duty cycle of your fan with the `minduty`-command (default 20%, which is usually too low for 3-pin fans: try 30-40%).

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
