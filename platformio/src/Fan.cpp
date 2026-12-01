/*
  Fan Class
  (C) Copyright 2026

  Written by       : Arno van Amersfoort
  Dependencies     : elapsedMillis Network MqttClient EepromSettings Uptime
  Initial date     : December 1, 2026
  Last modified    : December 1, 2026
*/

#include "Fan.h"
#include "util.h"
#include "EepromSettings.h"
#include "EepromLayout.h"
#include "MqttTopics.h"


CFan::CFan(CNetwork& network) : m_network(network)
{
}


void CFan::Init()
{
#ifdef ESP8266
  analogWriteRange(FAN_PWM_RANGE);
  analogWriteFreq(FAN_PWM_FREQUENCY);
#elif ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(FAN_PWM_OUTPUT, FAN_PWM_FREQUENCY, FAN_PWM_RESOLUTION);
#else
  ledcSetup(FAN_PWM_CHANNEL, FAN_PWM_FREQUENCY, FAN_PWM_RESOLUTION);
  ledcAttachPin(FAN_PWM_OUTPUT, FAN_PWM_CHANNEL);
#endif

  Reset();
}


void CFan::LoadSettings()
{
  CEepromSettings::Load(EEPROM_FAN_MIN_DUTY, m_iMinDuty, FAN_MIN_DUTY_MIN, FAN_MIN_DUTY_MAX, FAN_MIN_DUTY_DEFAULT);
  CEepromSettings::Load(EEPROM_MQTT_INTERVAL, m_iMqttUpdateInterval, MQTT_UPDATE_TIME_MIN, MQTT_UPDATE_TIME_MAX, MQTT_UPDATE_TIME_DEFAULT);

  m_bPublishSettings = true;
}


void CFan::Reset()
{
  m_bOn = false;
  m_iSpeed = FAN_SPEED_DEFAULT;

  LoadSettings();

  UpdateOutput();
}


void CFan::FactoryReset()
{
  // Erase all controller settings (network settings are stored before these). LoadSettings() then falls back to defaults
  CEepromSettings::Erase(EEPROM_FAN_MIN_DUTY, EEPROM_MAX_SIZE - EEPROM_FAN_MIN_DUTY);

  // Reset controller (also reloads settings)
  Reset();
}


void CFan::SetOn(const bool bOn)
{
  m_bOn = bOn;

  UpdateOutput();
}


void CFan::SetSpeed(const uint8_t iSpeed)
{
  // Speed 0 turns the fan off, but keeps the last speed for when it's turned on again
  if (iSpeed == 0)
  {
    m_bOn = false;
  }
  else
  {
    m_iSpeed = (iSpeed > FAN_SPEED_MAX) ? FAN_SPEED_MAX : iSpeed;
    m_bOn = true;
  }

  UpdateOutput();
}


void CFan::SetMinDuty(const uint8_t iMinDuty)
{
  if (CEepromSettings::Store(EEPROM_FAN_MIN_DUTY, m_iMinDuty, iMinDuty))
  {
    m_bPublishSettings = true;
    UpdateOutput();
  }
}


void CFan::SetMqttUpdateInterval(const uint8_t iInterval)
{
  if (CEepromSettings::Store(EEPROM_MQTT_INTERVAL, m_iMqttUpdateInterval, iInterval))
  {
    m_bPublishSettings = true;
  }
}


void CFan::UpdateOutput()
{
  // Map speed 1-100% to min. duty-100% duty cycle
  m_fDuty = m_bOn ? m_iMinDuty + ((100.0f - m_iMinDuty) * m_iSpeed) / 100.0f : 0.0f;

  uint32_t iPwmValue = lroundf((m_fDuty * FAN_PWM_RANGE) / 100.0f);
#ifdef FAN_PWM_INVERTED
  iPwmValue = FAN_PWM_RANGE - iPwmValue;
#endif

#ifdef ESP8266
  analogWrite(FAN_PWM_OUTPUT, iPwmValue);
#elif ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(FAN_PWM_OUTPUT, iPwmValue);
#else
  ledcWrite(FAN_PWM_CHANNEL, iPwmValue);
#endif

  m_bPublishState = true;
}


void CFan::MqttPublishDiscovery()
{
  CMqttClient& mqttClient = m_network.GetMqttClient();

  // Publish HA discovery config and subscribe to control (setter) topics
  mqttClient.PublishFanConfig(MQTT_FAN, MQTT_FAN_SPEED);
  mqttClient.PublishSensorConfig(MQTT_FAN_DUTY, "%", "", "measurement");

  // Diagnostic
  mqttClient.PublishSensorConfig(MQTT_FAN_MIN_DUTY, "%", "", "", true);
  mqttClient.PublishSensorConfig(MQTT_WIFI_SSID, "", "", "", true);
  mqttClient.PublishSensorConfig(MQTT_WIFI_RSSI, "dBm", "signal_strength", "measurement", true);
  mqttClient.PublishSensorConfig(MQTT_WIFI_CHANNEL, "", "", "", true);
  mqttClient.PublishSensorConfig(MQTT_WIFI_CONN_TIME, "", "", "", true);
  mqttClient.PublishSensorConfig(MQTT_MAC_ADDRESS, "", "", "", true);
  mqttClient.PublishSensorConfig(MQTT_IP_ADDRESS, "", "", "", true);
  mqttClient.PublishSensorConfig(MQTT_IP_NETMASK, "", "", "", true);
  mqttClient.PublishSensorConfig(MQTT_UPDATE_INTERVAL, "s", "", "", true);
  mqttClient.PublishSensorConfig(MQTT_UP_TIME, "", "", "", true);
}


void CFan::MqttOnConnect()
{
  MqttPublishDiscovery();
}


void CFan::MqttPublishValues()
{
  if (!m_network.IsMqttConnected())
    return;

  CMqttClient& mqttClient = m_network.GetMqttClient();

  // Publish our f/w version. Note: Static so only published on request
  if (m_bMqttRepublish)
  {
    mqttClient.PublishMessage(MQTT_FW_VERSION, MY_VERSION);
  }

  if (m_bPublishSettings || m_bMqttRepublish)
  {
    m_bPublishSettings = false;

    mqttClient.PublishUInt(MQTT_FAN_MIN_DUTY, m_iMinDuty);
    mqttClient.PublishUInt(MQTT_UPDATE_INTERVAL, m_iMqttUpdateInterval);
  }

  // Fan state is published directly when changed so Home Assistant responds quickly
  if (m_bPublishState || m_bMqttRepublish)
  {
    m_bPublishState = false;

    mqttClient.PublishBool(MQTT_FAN, m_bOn);
    mqttClient.PublishUInt(MQTT_FAN_SPEED, m_iSpeed);
    mqttClient.PublishFloat(MQTT_FAN_DUTY, m_fDuty, 1);
  }

  // Publish these MQTT values when timer expires (and connected)
  if (m_mqttPublishTimer > m_iMqttUpdateInterval * 1000 || m_bMqttRepublish)
  {
    m_mqttPublishTimer = 0;

    // Publish uptime. Note: Always published since it changes every interval
    const CUptime::uptime_t upTime = GetUpTime();
    char strBuf[24]; // Enough room for "65535d 23:59:59"
    snprintf(strBuf, sizeof(strBuf), "%ud %02u:%02u:%02u", upTime.iDays, upTime.iHours, upTime.iMinutes, upTime.iSeconds);
    mqttClient.PublishMessage(MQTT_UP_TIME, strBuf);

    // Publish time since the last WiFi (re)connect. Note: Always published since it changes every interval
    const CUptime::uptime_t wifiConnTime = m_network.GetWifiConnTime();
    snprintf(strBuf, sizeof(strBuf), "%ud %02u:%02u:%02u", wifiConnTime.iDays, wifiConnTime.iHours, wifiConnTime.iMinutes, wifiConnTime.iSeconds);
    mqttClient.PublishMessage(MQTT_WIFI_CONN_TIME, strBuf);

    // Publish WiFi signal strength. Note: Always published since it fluctuates continuously
    mqttClient.PublishInt(MQTT_WIFI_RSSI, WiFi.RSSI());
  }

  m_bMqttRepublish = false;
}


void CFan::Loop()
{
  // Update uptime
  m_upTime.Update();

  // Publish (changed) values directly
  MqttPublishValues();
}
