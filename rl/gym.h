/* -*-  Mode: C++; c-file-style: "gnu"; indent-tabs-mode:nil; -*- */
/*
 * Copyright (c) 2018 Technische Universität Berlin
 * Copyright (c) 2023 INESC TEC
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation;
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * Author: Piotr Gawlowicz <gawlowicz@tkn.tu-berlin.de>
 * Author: Ruben Queiros <ruben.m.queiros@inesctec.pt>
 */

#ifndef MY_GYM_ENTITY_H
#define MY_GYM_ENTITY_H

#include "gym.h"
#include "../lib/json.hpp"
#include "ns3/core-module.h"
#include "ns3/log.h"
#include "ns3/node-list.h"
#include "ns3/nstime.h"
#include "ns3/object.h"
#include "ns3/opengym-module.h"
#include "ns3/wifi-module.h"
#include <iostream>
#include <sstream>

namespace ns3 {

using json = nlohmann::json;

class MyGymEnv : public OpenGymEnv
{
public:
  MyGymEnv (json jsonFile, std::string path);
  MyGymEnv ();
  virtual ~MyGymEnv ();
  static TypeId GetTypeId (void);
  virtual void DoDispose ();

  Ptr<OpenGymSpace> GetActionSpace ();
  Ptr<OpenGymSpace> GetObservationSpace ();
  
  bool ExecuteActions (Ptr<OpenGymDataContainer> action);
  Ptr<OpenGymDataContainer> GetObservation ();
  float GetReward ();
  bool GetGameOver ();

  std::string GetExtraInfo ();

private:
  void ScheduleNextStateRead ();
  void ResetAttributes();
  void MonitorRX (std::string context, Ptr<const Packet> packet, uint16_t channelFreqMhz,
                  WifiTxVector txVector, MpduInfo aMpdu, SignalNoiseDbm signalNoise,
                  uint16_t staId);
  void MonitorTX (std::string context, Ptr<const Packet> packet, uint16_t channelFreqMhz,
                  WifiTxVector txVector, MpduInfo aMpdu, uint16_t staId);
  void PosTracker (std::string context, Ptr<const MobilityModel> model);

  json config;
  Time decision_interval;
  std::vector<uint32_t> obShape;
  float avgDataRate, avgSNR, nSuccess, nAttempts;
  int snrCounter, rateCounter;
  uint32_t prevMcs;   // MCS chosen in the previous decision step
  std::ofstream snrlog;
};

} // namespace ns3

#endif // MY_GYM_ENTITY_H