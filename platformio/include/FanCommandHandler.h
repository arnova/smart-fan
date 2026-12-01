#pragma once
#ifndef FAN_COMMAND_HANDLER_H
#define FAN_COMMAND_HANDLER_H

#include "CommandHandler.h"
#include "CommandParser.h"

// Forward declare
class CFan;
class CNetwork;

class CFanCommandHandler : public CCommandHandler
{
  public:
    CFanCommandHandler(CFan& fan, CNetwork& network) : m_fan(fan), m_network(network) {};

    result_code_t ProcessCommand(char *strCommand);

  private:
    CFan& m_fan;
    CNetwork& m_network;

    result_code_t CmdShowVersion(const char *strArgs);
    result_code_t CmdShowFWVersion(const char *strArgs);
    result_code_t CmdShowHelp(const char *strArgs);

    result_code_t CmdInfo(const char *strArgs);
    result_code_t CmdStatus(const char *strArgs);
    result_code_t CmdUpTime(const char *strArgs);
    result_code_t CmdReset(const char *strArgs);
    result_code_t CmdReboot(const char *strArgs);
    result_code_t CmdFactoryReset(const char *strArgs);

    result_code_t CmdSetHostName(const char *strArgs);
    result_code_t CmdSetIpAddress(const char *strArgs);
    result_code_t CmdSetNetMask(const char *strArgs);
    result_code_t CmdSetWifiSsid(const char *strArgs);
    result_code_t CmdSetWifiPassword(const char *strArgs);

    result_code_t CmdSetMqttIpAddress(const char *strArgs);
    result_code_t CmdSetMqttUser(const char *strArgs);
    result_code_t CmdSetMqttPassword(const char *strArgs);
    result_code_t CmdSetMqttUpdateInterval(const char *strArgs);
    result_code_t CmdRestartNet(const char *strArgs);

    result_code_t CmdSetFanOnOff(const char *strArgs);
    result_code_t CmdSetFanSpeed(const char *strArgs);
    result_code_t CmdSetFanMinDuty(const char *strArgs);
};
#endif // FAN_COMMAND_HANDLER_H
