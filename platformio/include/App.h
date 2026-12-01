#pragma once
#ifndef APP_H
#define APP_H

#include <elapsedMillis.h>

#include "system.h"
#include "Network.h"
#include "Fan.h"
#include "FanCommandHandler.h"
#include "Terminal.h"

class CApp
{
  public:
    CApp();

    void Init();
    void Loop();

    bool CommandHandler();
    void HandleNetwork();

    CNetwork& GetNetwork() { return m_network; };
    CFan& GetFan() { return m_fan; };

    void MqttRequestRepublish() { m_bMqttRepublish = true; m_mqttRepublishTimer = 0; };

  private:
    CNetwork m_network;
    CFan m_fan;
    bool m_bMqttRepublish = false;
    elapsedMillis m_mqttRepublishTimer = 0;
    CFanCommandHandler m_commandHandler;
    CTerminal m_terminal;

    elapsedMillis m_ledTimer = 0;
};
#endif // APP_H
