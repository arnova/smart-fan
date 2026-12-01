#pragma once
#ifndef SYSTEM_H
#define SYSTEM_H

#include <Arduino.h>

// Version string:
#define MY_VERSION "1.00"

// Firmware version string
const char VER_STR_P[] PROGMEM = "Smart Fan Controller " MY_VERSION " - (C) 2026 Arno van Amersfoort (Arnova)";

// Misc. (home assistant) settings
#define DEFAULT_HOST_NAME                       "SmartFan"
#define DEVICE_MODEL                            "Smart Fan Controller"
#define MANUFACTURER                            "Arnova"

// Socket (network) terminal login password (serial terminal doesn't require login). Uncomment to enable
//#define TERMINAL_PASSWORD                       "changeme"

// Enable below for additional wifi / mqtt debug messages
#define WIFI_DEBUG
//#define MQTT_DEBUG

// Settle time after (re)connecting/subscribing: lets the broker resend retained setters (before we publish our own)
// and HA discover new entities (before we publish their values)
#define MQTT_SETTLE_TIME_MS                     5000  // ms

// Socket server port. Uncomment to disable
#define SOCKET_SERVER_PORT                      8000

// UART/socket settings
#define BAUD_RATE                               115200

// Fan PWM output. 4-pin PC fans (Intel spec) expect 25 kHz
#define FAN_PWM_FREQUENCY                       25000 // Hz
#define FAN_PWM_RESOLUTION                      10    // Bits. Note: ESP32 max. 11 bits @ 25 kHz
#define FAN_PWM_RANGE                           ((1 << FAN_PWM_RESOLUTION) - 1) // Max. PWM value (100% duty cycle)
#define FAN_PWM_CHANNEL                         0     // ESP32 (Arduino core 2.x) LEDC channel

// Uncomment when the PWM output is inverted by the hardware, e.g. when driving the fan's PWM input
// through an (open-drain) NPN transistor or N-channel MOSFET
//#define FAN_PWM_INVERTED

// GPIO pin numbers
#define STATUS_LED 2        // Onboard LED (GPIO2 / D4 on NodeMCUv2)
#ifdef ESP32
#define FAN_PWM_OUTPUT 25   // Fan PWM output (GPIO25 on ESP32-DevKit)
#else
#define FAN_PWM_OUTPUT 5    // Fan PWM output (GPIO5 / D1 on NodeMCUv2)
#endif

#endif // SYSTEM_H
