#pragma once
#ifndef FAN_H
#define FAN_H

#include <elapsedMillis.h>

#include "system.h"
#include "SettingLimits.h"
#include "Uptime.h"
#include "Network.h"

class CFan
{
  public:
    CFan(CNetwork& network);

    void Init();
    void Loop();
    void Reset();

    void MqttOnConnect();
    void MqttRequestRepublish() { m_bMqttRepublish = true; }; // Publish all values on next loop
    void LoadSettings();
    void FactoryReset();

    void SetOn(const bool bOn);
    void SetSpeed(const uint8_t iSpeed); // 0 = off, else on at the given speed (%)
    void SetMinDuty(const uint8_t iMinDuty);
    void SetMqttUpdateInterval(const uint8_t iInterval);

    bool IsOn() const { return m_bOn; };
    uint8_t GetSpeed() const { return m_iSpeed; };
    uint8_t GetMinDuty() const { return m_iMinDuty; };
    float GetDuty() const { return m_fDuty; }; // Actual PWM duty cycle (%)
    uint8_t GetMqttUpdateInterval() const { return m_iMqttUpdateInterval; };
    CUptime::uptime_t GetUpTime() const { return m_upTime.GetBreakdown(); };

  private:
    void MqttPublishDiscovery();
    void MqttPublishValues();
    void UpdateOutput();

    CNetwork& m_network;

    elapsedMillis m_mqttPublishTimer = 0;
    bool m_bMqttRepublish = false; // Publish all values, including the interval timed ones
    bool m_bPublishState = true;
    bool m_bPublishSettings = true;

    // Keep track of up-time
    CUptime m_upTime;

    bool m_bOn = false;
    uint8_t m_iSpeed = FAN_SPEED_DEFAULT; // %, last set speed (also kept while off)
    float m_fDuty = 0.0f; // %

    uint8_t m_iMinDuty = FAN_MIN_DUTY_DEFAULT; // %
    uint8_t m_iMqttUpdateInterval = MQTT_UPDATE_TIME_DEFAULT; // s
};
#endif // FAN_H
