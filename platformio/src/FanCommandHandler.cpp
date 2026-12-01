/*
  Fan Command Handler Class
  (C) Copyright 2026

  Written by       : Arno van Amersfoort
  Dependencies     : CommandHandler CommandParser Fan Network Terminal util
  Initial date     : December 1, 2026
  Last modified    : December 1, 2026
*/

#include "FanCommandHandler.h"
#include "Uptime.h"
#include "Terminal.h"
#include "Fan.h"
#include "util.h"
#include "Network.h"
#include "system.h"
#include "SettingLimits.h"

#include <string.h>

const char HELP_STR_P[] PROGMEM = "\r\n"
                                  "help                   : This screen\r\n"
                                  "!                      : Repeat previous command\r\n"
                                  "ver                    : Show device version\r\n"
                                  "fw                     : Show firmware version (number only)\r\n"
                                  "reset                  : Reset controller\r\n"
                                  "reboot                 : Reboot controller\r\n"
                                  "info                   : Show device info\r\n"
                                  "status                 : Show device status\r\n"
                                  "uptime                 : Show device uptime\r\n"
                                  "echo [e]               : Set terminal local echo to [e] (\"on\" or \"off\")\r\n"
                                  "fan [e]                : Switch fan [e] (\"on\" or \"off\")\r\n"
                                  "speed [p]              : Set fan speed to [p] percent (0 = off, " STRINGIZE(FAN_SPEED_MIN) "-" STRINGIZE(FAN_SPEED_MAX) " = on)\r\n"
                                  "minduty [d]            : Set fan minimum PWM duty cycle to [d] percent (" STRINGIZE(FAN_MIN_DUTY_MIN) "-" STRINGIZE(FAN_MIN_DUTY_MAX) ")\r\n"
                                  "hostname [h]           : Set hostname to [h] (requires reboot)\r\n"
                                  "ssid [s]               : Set WiFi SSID to [s]\r\n"
                                  "pass [w]               : Set WiFi password to [w]\r\n"
                                  "ipaddr [ip]            : Set [ip] (\"dhcp\" for DHCP) for device IP address\r\n"
                                  "netmask [mask]         : Set [mask] for device IP netmask\r\n"
                                  "serverip [ip]          : Set MQTT server IP address to [ip]\r\n"
                                  "mqttuser [u]           : Set MQTT server user to [u] (may be empty)\r\n"
                                  "mqttpass [p]           : Set MQTT server password to [p] (may be empty)\r\n"
                                  "mqttinterval [s]       : Set MQTT update interval to [s] seconds\r\n"
                                  "restartnet             : Restart network (after eg. WiFi/IP settings changes)\r\n"
                                  "factoryreset           : Reset all (stored) settings to factory defaults (except network)\r\n"
                                  ;

// Show copyright + firmware version
result_code_t CFanCommandHandler::CmdShowVersion(const char *strArgs)
{
  result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
    return result;

  CTerminal::println(FPSTR(VER_STR_P));

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdShowFWVersion(const char *strArgs)
{
  result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
    return result;

  CTerminal::println(MY_VERSION);

  return pack_result_code(ERR_CODE_OK);
}


// Show help screen
result_code_t CFanCommandHandler::CmdShowHelp(const char *strArgs)
{
  const result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
    return result;

  CTerminal::println(FPSTR(HELP_STR_P));

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdSetHostName(const char *strArgs)
{
  if (strArgs == NULL || !*strArgs)
    return pack_result_code(ERR_CODE_ARG_MISSING, ARG_INT32_NUM1);

  if (strlen(strArgs) > HOST_NAME_MAX_SIZE)
  {
    result_code_t resultCode = pack_result_code(ERR_CODE_ARG_STR_MAX, ARG_INT32_NUM1);
    return store_arg1_int32(resultCode, HOST_NAME_MAX_SIZE);
  }

  if (!CNetwork::IsValidHostName(strArgs))
    return pack_result_code(ERR_CODE_ARG_VAL, ARG_INT32_NUM1);

  m_network.SetHostName(strArgs);

  return pack_result_code(ERR_CODE_OK_AFTER_RESTART);
}


result_code_t CFanCommandHandler::CmdSetIpAddress(const char *strArgs)
{
  if (strArgs == NULL || !*strArgs)
    return pack_result_code(ERR_CODE_ARG_MISSING, ARG_INT32_NUM1);

  uint8_t ipAddress[4] = { 0 };

  if (!STRIEQUALS(strArgs, "dhcp"))
  {
    const result_code_t result = parse_ipv4_arg(strArgs, ipAddress);
    if (result.code != ERR_CODE_OK)
      return pack_result_code(ERR_CODE_INVALID_IPV4);
  }

  m_network.SetIpAddr(ipAddress);

  return pack_result_code(ERR_CODE_OK_AFTER_RESTART);
}


result_code_t CFanCommandHandler::CmdSetNetMask(const char *strArgs)
{
  if (strArgs == NULL || !*strArgs)
    return pack_result_code(ERR_CODE_ARG_MISSING, ARG_INT32_NUM1);

  uint8_t ipAddress[4];
  const result_code_t result = parse_ipv4_arg(strArgs, ipAddress);
  if (result.code != ERR_CODE_OK)
    return pack_result_code(ERR_CODE_INVALID_IPV4);

  m_network.SetNetMask(ipAddress);

  return pack_result_code(ERR_CODE_OK_AFTER_RESTART);
}


result_code_t CFanCommandHandler::CmdSetMqttIpAddress(const char *strArgs)
{
  if (strArgs == NULL || !*strArgs)
    return pack_result_code(ERR_CODE_ARG_MISSING, ARG_INT32_NUM1);

  uint8_t ipAddress[4];
  const result_code_t result = parse_ipv4_arg(strArgs, ipAddress);
  if (result.code != ERR_CODE_OK)
    return pack_result_code(ERR_CODE_INVALID_IPV4);

  m_network.SetMqttServerIp(ipAddress);

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdSetMqttUpdateInterval(const char *strArgs)
{
  int32_t iInterval;
  const result_code_t result = parse_decimal_arg(strArgs, MQTT_UPDATE_TIME_MIN, MQTT_UPDATE_TIME_MAX, &iInterval);
  if (result.code != ERR_CODE_OK)
    return result;

  m_fan.SetMqttUpdateInterval(iInterval);

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdSetWifiSsid(const char *strArgs)
{
  if (strArgs == NULL || !*strArgs)
    return pack_result_code(ERR_CODE_ARG_MISSING, ARG_INT32_NUM1);

  if (strlen(strArgs) > WIFI_SSID_MAX_SIZE)
  {
    result_code_t resultCode = pack_result_code(ERR_CODE_ARG_STR_MAX, ARG_INT32_NUM1);
    return store_arg1_int32(resultCode, WIFI_SSID_MAX_SIZE);
  }

  m_network.SetWifiSsid(strArgs);

  return pack_result_code(ERR_CODE_OK_AFTER_RESTART);
}


result_code_t CFanCommandHandler::CmdSetWifiPassword(const char *strArgs)
{
  if (strArgs && strlen(strArgs) > WIFI_PASSWORD_MAX_SIZE)
  {
    result_code_t resultCode = pack_result_code(ERR_CODE_ARG_STR_MAX, ARG_INT32_NUM1);
    return store_arg1_int32(resultCode, WIFI_PASSWORD_MAX_SIZE);
  }

  m_network.SetWifiPassword((strArgs == NULL) ? "" : strArgs);

  return pack_result_code(ERR_CODE_OK_AFTER_RESTART);
}


result_code_t CFanCommandHandler::CmdSetMqttUser(const char *strArgs)
{
  if (strArgs && strlen(strArgs) > MQTT_USER_MAX_SIZE)
  {
    result_code_t resultCode = pack_result_code(ERR_CODE_ARG_STR_MAX, ARG_INT32_NUM1);
    return store_arg1_int32(resultCode, MQTT_USER_MAX_SIZE);
  }

  m_network.SetMqttUser((strArgs == NULL) ? "" : strArgs);

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdSetMqttPassword(const char *strArgs)
{
  if (strArgs && strlen(strArgs) > MQTT_PASSWORD_MAX_SIZE)
  {
    result_code_t resultCode = pack_result_code(ERR_CODE_ARG_STR_MAX, ARG_INT32_NUM1);
    return store_arg1_int32(resultCode, MQTT_PASSWORD_MAX_SIZE);
  }

  m_network.SetMqttPassword((strArgs == NULL) ? "" : strArgs);

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdRestartNet(const char *strArgs)
{
  const result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
    return result;

  // Output result before restarting, else it's lost on a socket (terminal) connection
  CTerminal::println("OK");

  delay(3000); // Delay to make sure network socket processing is done

  m_network.InitWifi(true);

  return pack_result_code(ERR_CODE_OK_NULL); // Result already printed
}


result_code_t CFanCommandHandler::CmdUpTime(const char *strArgs)
{
  const result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
    return result;

  // Publish uptime
  const CUptime::uptime_t upTime = m_fan.GetUpTime();
  char strTemp[24];
  snprintf(strTemp, sizeof(strTemp), "%ud %02u:%02u:%02u", upTime.iDays, upTime.iHours, upTime.iMinutes, upTime.iSeconds);
  CTerminal::println(strTemp);

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdReset(const char *strArgs)
{
  const result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
    return result;

  m_fan.Reset();
  m_fan.MqttRequestRepublish(); // Publish all values directly instead of waiting for the update interval

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdReboot(const char *strArgs)
{
  const result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
    return result;

  // Clean disconnect so we report offline
  m_network.GetMqttClient().ServerDisconnect();

  CTerminal::println("OK");

  delay(3000); // Delay to make sure network socket processing is done

  ESP.restart();

  // In principle anything from here on is not executed

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdFactoryReset(const char *strArgs)
{
  const result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
    return result;

  m_fan.FactoryReset();
  m_fan.MqttRequestRepublish(); // Publish all values directly instead of waiting for the update interval

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdInfo(const char *strArgs)
{
  const result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
  {
    return result;
  }

  PrintItemValue("host_name", m_network.GetHostName());
  PrintItemValue(" wifi_ssid", m_network.GetWifiSsid());

  PrintItemSecret(" wifi_pass", m_network.GetWifiPassword());

  PrintItemIp(" ip", m_network.GetIpAddr());
  PrintItemIp(" netmask", m_network.GetNetMask());
  PrintItemIp(" mqtt_server", m_network.GetMqttIpAddr());

  const char* strMqttUser = m_network.GetMqttUser();
  PrintItemValue(" mqtt_user", (strlen(strMqttUser) == 0) ? "(empty)" : strMqttUser);

  PrintItemSecret(" mqtt_password", m_network.GetMqttPassword());

  CTerminal::println("");

  PrintItemValue("fan_min_duty", m_fan.GetMinDuty(), "%");
  PrintItemValue(" mqtt_update_interval", m_fan.GetMqttUpdateInterval(), "s");

  CTerminal::println("");
  CTerminal::println("");

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdStatus(const char *strArgs)
{
  const result_code_t result = check_arguments(strArgs, ARG_INT32_NONE);
  if (result.code != ERR_CODE_OK)
  {
    return result;
  }

  PrintItemValue("wifi_conn", m_network.IsConnected());
  PrintItemValue(" mqtt_conn", m_network.IsMqttConnected());
  PrintItemIp(" wifi_ip", WiFi.localIP());
  PrintItemIp(" wifi_subnet", WiFi.subnetMask());

  if (m_network.IsConnected())
  {
    PrintItemValue(" wifi_rssi", static_cast<long>(WiFi.RSSI()), "dBm");
  }
  else
  {
    PrintItemValue(" wifi_rssi", "n/a");
  }

  CTerminal::println("");

  PrintItemValue("wifi_mac", WiFi.macAddress().c_str());
  if (m_network.IsConnected())
  {
    PrintItemValue(" wifi_channel", static_cast<long>(WiFi.channel()));

    const CUptime::uptime_t wifiConnTime = m_network.GetWifiConnTime();
    char strTemp[24];
    snprintf(strTemp, sizeof(strTemp), "%ud %02u:%02u:%02u", wifiConnTime.iDays, wifiConnTime.iHours, wifiConnTime.iMinutes, wifiConnTime.iSeconds);
    PrintItemValue(" wifi_conn_time", strTemp);
  }
  else
  {
    PrintItemValue(" wifi_channel", "n/a");
    PrintItemValue(" wifi_conn_time", "n/a");
  }

  CTerminal::println("");

  PrintItemValue("fan", m_fan.IsOn() ? "on" : "off");
  PrintItemValue(" speed", m_fan.GetSpeed(), "%");
  PrintItemValue(" duty", m_fan.GetDuty(), 1, "%");

  CTerminal::println("");
  CTerminal::println("");

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdSetFanOnOff(const char *strArgs)
{
  bool bOnOff;
  const result_code_t result = parse_bool_arg(strArgs, &bOnOff);
  if (result.code != ERR_CODE_OK)
  {
    return result;
  }

  m_fan.SetOn(bOnOff);

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdSetFanSpeed(const char *strArgs)
{
  int32_t iSpeed;
  const result_code_t result = parse_decimal_arg(strArgs, 0, FAN_SPEED_MAX, &iSpeed);
  if (result.code != ERR_CODE_OK)
  {
    return result;
  }

  m_fan.SetSpeed(iSpeed);

  return pack_result_code(ERR_CODE_OK);
}


result_code_t CFanCommandHandler::CmdSetFanMinDuty(const char *strArgs)
{
  int32_t iMinDuty;
  const result_code_t result = parse_decimal_arg(strArgs, FAN_MIN_DUTY_MIN, FAN_MIN_DUTY_MAX, &iMinDuty);
  if (result.code != ERR_CODE_OK)
  {
    return result;
  }

  m_fan.SetMinDuty(iMinDuty);

  return pack_result_code(ERR_CODE_OK);
}


// Process provided string command
result_code_t CFanCommandHandler::ProcessCommand(char *strCommand)
{
  // Trim strCommand to remove leading/trailing space \n \r
  strtrim(strCommand, " \r\n");

  // Preinit return value
  result_code_t result = pack_result_code(ERR_CODE_CMD_UNKNOWN);

  // Split into strCommand & arguments
  char *strArgs = strsplit(strCommand, " "); // strArgs may be NULL, but is handled by the functions called below
  if (strArgs)
  {
    strtrimleft(strArgs, " "); // Trim any leading spaces
  }

  // Our command interpreter:
  if (STRIEQUALS(strCommand, "ver"))
  {
    result = CmdShowVersion(strArgs);
  }
  else if (STRIEQUALS(strCommand, "fw") || STRIEQUALS(strCommand, "fwv"))
  {
    result = CmdShowFWVersion(strArgs);
  }
  else if (STRIEQUALS(strCommand, "help") || STRIEQUALS(strCommand, "?"))
  {
    result = CmdShowHelp(strArgs);
  }
  else if (STRIEQUALS(strCommand, "reboot"))
  {
    result = CmdReboot(strArgs);
  }
  else if (STRIEQUALS(strCommand, "reset"))
  {
    result = CmdReset(strArgs);
  }
  else if (STRIEQUALS(strCommand, "factoryreset"))
  {
    result = CmdFactoryReset(strArgs);
  }
  else if (STRIEQUALS(strCommand, "info"))
  {
    result = CmdInfo(strArgs);
  }
  else if (STRIEQUALS(strCommand, "status"))
  {
    result = CmdStatus(strArgs);
  }
  else if (STRIEQUALS(strCommand, "uptime"))
  {
    result = CmdUpTime(strArgs);
  }
  else if (STRIEQUALS(strCommand, "echo"))
  {
    result = CmdEchoOnOff(strArgs);
  }
  else if (STRIEQUALS(strCommand, "fan"))
  {
    result = CmdSetFanOnOff(strArgs);
  }
  else if (STRIEQUALS(strCommand, "speed"))
  {
    result = CmdSetFanSpeed(strArgs);
  }
  else if (STRIEQUALS(strCommand, "minduty"))
  {
    result = CmdSetFanMinDuty(strArgs);
  }
  else if (STRIEQUALS(strCommand, "hostname") || STRIEQUALS(strCommand, "name"))
  {
    result = CmdSetHostName(strArgs);
  }
  else if (STRIEQUALS(strCommand, "ssid") || STRIEQUALS(strCommand, "wssid") || STRIEQUALS(strCommand, "wifissid"))
  {
    result = CmdSetWifiSsid(strArgs);
  }
  else if (STRIEQUALS(strCommand, "pass") || STRIEQUALS(strCommand, "wpass") || STRIEQUALS(strCommand, "wifipass"))
  {
    result = CmdSetWifiPassword(strArgs);
  }
  else if (STRIEQUALS(strCommand, "ipaddr") || STRIEQUALS(strCommand, "ip"))
  {
    result = CmdSetIpAddress(strArgs);
  }
  else if (STRIEQUALS(strCommand, "netmask"))
  {
    result = CmdSetNetMask(strArgs);
  }
  else if (STRIEQUALS(strCommand, "serverip") || STRIEQUALS(strCommand, "mqttip"))
  {
    result = CmdSetMqttIpAddress(strArgs);
  }
  else if (STRIEQUALS(strCommand, "mqttuser") || STRIEQUALS(strCommand, "muser"))
  {
    result = CmdSetMqttUser(strArgs);
  }
  else if (STRIEQUALS(strCommand, "mqttpass") || STRIEQUALS(strCommand, "mpass"))
  {
    result = CmdSetMqttPassword(strArgs);
  }
  else if (STRIEQUALS(strCommand, "mqttint") || STRIEQUALS(strCommand, "mqttinterval") || STRIEQUALS(strCommand, "minterval"))
  {
    result = CmdSetMqttUpdateInterval(strArgs);
  }
  else if (STRIEQUALS(strCommand, "restartnet"))
  {
    result = CmdRestartNet(strArgs);
  }

  return result;
}
