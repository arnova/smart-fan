#pragma once
#ifndef EEPROM_LAYOUT_H
#define EEPROM_LAYOUT_H

#include <Arduino.h>

#include "EepromSettings.h"

// EEPROM byte sizes
#define EEPROM_MAX_SIZE         512
#define CHECKSUM_SIZE           2
#define RESERVED_SIZE           100
#define WIFI_SSID_MAX_SIZE      32
#define WIFI_PASSWORD_MAX_SIZE  64
#define HOST_NAME_MAX_SIZE      32
#define MQTT_USER_MAX_SIZE      32
#define MQTT_PASSWORD_MAX_SIZE  64
#define FAN_MIN_DUTY_SIZE       1
#define MQTT_INTERVAL_SIZE      1

// EEPROM locations
// NOTE: Erased EEPROM (0xFF) must always be invalid for controller settings (EEPROM_FAN_MIN_DUTY and up),
//       as CFan::FactoryReset() relies on LoadSettings() falling back to defaults for erased values
#define EEPROM_CHECKSUM              0                                                              // 0
#define EEPROM_WIFI_SSID             (EEPROM_CHECKSUM + CHECKSUM_SIZE)                              // 2
#define EEPROM_WIFI_PASSWORD         (EEPROM_WIFI_SSID + WIFI_SSID_MAX_SIZE + 1)                    // 35
#define EEPROM_IP_ADDR               (EEPROM_WIFI_PASSWORD + WIFI_PASSWORD_MAX_SIZE + 1)            // 100
#define EEPROM_IP_NETMASK            (EEPROM_IP_ADDR + EEPROM_IP_SIZE)                              // 104
#define EEPROM_MQTT_IP_ADDR          (EEPROM_IP_NETMASK + EEPROM_IP_SIZE)                           // 108
#define EEPROM_MQTT_USER             (EEPROM_MQTT_IP_ADDR + EEPROM_IP_SIZE)                         // 112
#define EEPROM_MQTT_PASSWORD         (EEPROM_MQTT_USER + MQTT_USER_MAX_SIZE + 1)                    // 145
#define EEPROM_HOST_NAME             (EEPROM_MQTT_PASSWORD + MQTT_PASSWORD_MAX_SIZE + 1)            // 210
#define EEPROM_RESERVED              (EEPROM_HOST_NAME + HOST_NAME_MAX_SIZE + 1)                    // 243
#define EEPROM_FAN_MIN_DUTY          (EEPROM_RESERVED + RESERVED_SIZE)                              // 343
#define EEPROM_MQTT_INTERVAL         (EEPROM_FAN_MIN_DUTY + FAN_MIN_DUTY_SIZE)                      // 344
#define EEPROM_END                   (EEPROM_MQTT_INTERVAL + MQTT_INTERVAL_SIZE)                    // 345

static_assert(EEPROM_END <= EEPROM_MAX_SIZE, "EEPROM layout exceeds EEPROM_MAX_SIZE");

#endif // EEPROM_LAYOUT_H
