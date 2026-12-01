#pragma once
#ifndef MQTT_TOPICS_H
#define MQTT_TOPICS_H

// Control topic items (Home Assistant fan entity: on/off + speed percentage)
#define MQTT_FAN                                "fan"
#define MQTT_FAN_SPEED                          "fan_speed"

// Status topic items
#define MQTT_FW_VERSION                         "firmware_version"
#define MQTT_FAN_DUTY                           "fan_duty"

// Diagnostic topic items
#define MQTT_FAN_MIN_DUTY                       "fan_min_duty"
#define MQTT_WIFI_SSID                          "wifi_ssid"
#define MQTT_WIFI_RSSI                          "wifi_rssi"
#define MQTT_WIFI_CHANNEL                       "wifi_channel"
#define MQTT_WIFI_CONN_TIME                     "wifi_conn_time"
#define MQTT_MAC_ADDRESS                        "mac_address"
#define MQTT_IP_ADDRESS                         "ip_address"
#define MQTT_IP_NETMASK                         "ip_netmask"
#define MQTT_UPDATE_INTERVAL                    "update_interval"
#define MQTT_UP_TIME                            "up_time"

// Home Assistant birth/last will topic (HA publishes "online" here after it (re)started)
#define MQTT_HA_STATUS_TOPIC                    "homeassistant/status"

#endif // MQTT_TOPICS_H
