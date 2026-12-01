/*
  ESP Smart Fan - ESP Controlled PWM Fan
  Last update: December 1, 2026
  (C) Copyright 2026 by Arno van Amersfoort
  Email                 : a r n o DOT v a n DOT a m e r s f o o r t AT g m a i l DOT c o m
                          (note: you must remove all spaces and substitute the @ and the . at the proper locations!)
  ----------------------------------------------------------------------------------------------------------------------
  This program is free software; you can redistribute it and/or
  modify it under the terms of the GNU General Public License
  version 2 as published by the Free Software Foundation.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
  ----------------------------------------------------------------------------------------------------------------------
*/

#include <Arduino.h>
#include <EEPROM.h>

#include "Terminal.h"
#include "util.h"
#include "App.h"
#include "system.h"
#include "SettingLimits.h"
#include "EepromLayout.h"
#include "MqttTopics.h"

// Application global instance
CApp g_app;


void MqttCallback(char* topic, byte *payload, const unsigned int length)
{
#ifdef MQTT_DEBUG
  CTerminal::println("-------new message from broker-----");
  CTerminal::print("topic: ");
  CTerminal::println(topic);
  CTerminal::print("data: ");
  for (unsigned int i = 0; i < length; i++)
  {
    CTerminal::print((char) payload[i]);
  }
  CTerminal::println("");
#endif

  int32_t iVal;
  const bool bValidInt = bytes_to_int32(payload, length, &iVal);

  if (STRIEQUALS(topic, MQTT_HA_STATUS_TOPIC))
  {
    // Home Assistant (re)started: it lost our (non-retained) states so republish them
    if (length == 6 && strncasecmp((const char*) payload, "online", 6) == 0)
    {
      g_app.MqttRequestRepublish();
    }
    return;
  }

  // Use the MQTT client's hostname: it's what we subscribed with (a changed hostname only applies after MQTT reinit)
  const char* strHostName = g_app.GetNetwork().GetMqttClient().GetHostName();
  const size_t iLen = strlen(strHostName);
  if (strncmp(topic, strHostName, iLen) != 0 ||
      strlen(topic) < iLen + 2)
  {
    return; // Hostname mismatch or length too small
  }

  // Get rid of host prefix
  char* subTopic = topic + iLen;

  if (STRIEQUALS(subTopic, "/" MQTT_FAN "/set"))
  {
    if (bValidInt && (iVal == 0 || iVal == 1))
    {
      g_app.GetFan().SetOn(iVal == 1);
    }
    else
    {
      CMqttClient::PrintDataError();
    }

    return;
  }

  if (STRIEQUALS(subTopic, "/" MQTT_FAN_SPEED "/set"))
  {
    if (bValidInt && iVal >= 0 && iVal <= FAN_SPEED_MAX)
    {
      g_app.GetFan().SetSpeed(iVal);
    }
    else
    {
      CMqttClient::PrintDataError();
    }

    return;
  }
}


void setup()
{
  EEPROM.begin(EEPROM_MAX_SIZE); // Reserve room for eeprom settings

  randomSeed(micros());

  // Outputs
#ifdef STATUS_LED
  pinMode(STATUS_LED, OUTPUT);
#endif

  pinMode(FAN_PWM_OUTPUT, OUTPUT);

  TERM_SERIAL.begin(BAUD_RATE);
  TERM_SERIAL.setTimeout(2000);

  // Init g_app instance
  g_app.Init();

  // Setup the MQTT client callback
  g_app.GetNetwork().GetMqttClient().setCallback(MqttCallback);

  // Allow the hardware to sort itself out
  delay(1500);

  // Have the terminal start with a newline
  CTerminal::println("");

  // Print out version info
  CTerminal::println(FPSTR(VER_STR_P));
}


void loop()
{
  g_app.Loop();
}
