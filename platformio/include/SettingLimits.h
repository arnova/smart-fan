#pragma once
#ifndef SETTING_LIMITS_H
#define SETTING_LIMITS_H

// Fan speed (percentage as set by the user / Home Assistant)
#define FAN_SPEED_DEFAULT                       100   // %
#define FAN_SPEED_MIN                           1     // %
#define FAN_SPEED_MAX                           100   // %

// Minimum PWM duty cycle when running: speed 1-100% is mapped to this-100% duty cycle,
// as most fans stall (or don't start) below a certain duty cycle
#define FAN_MIN_DUTY_DEFAULT                    20    // %
#define FAN_MIN_DUTY_MIN                        0     // %
#define FAN_MIN_DUTY_MAX                        99    // %

#define MQTT_UPDATE_TIME_DEFAULT                10    // Seconds
#define MQTT_UPDATE_TIME_MIN                    1     // Seconds
#define MQTT_UPDATE_TIME_MAX                    254   // Seconds

#endif // SETTING_LIMITS_H
