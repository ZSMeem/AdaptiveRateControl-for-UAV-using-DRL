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

#include "gym.h"
#include "../lib/json.hpp"
#include "../lib/simlogs.h"

#include "utilgym.h"
#include "math.h"
#include "ns3/core-module.h"
#include "ns3/log.h"
#include "ns3/minstrel-ht-wifi-manager.h"
#include "ns3/node-list.h"
#include "ns3/object.h"
#include "ns3/packet.h"
#include "ns3/random-variable-stream.h"
#include "ns3/seq-ts-size-header.h"
#include "ns3/simulator.h"
#include "ns3/wifi-mac.h"
#include "ns3/wifi-module.h"
#include "ns3/wifi-phy.h"
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <unistd.h>
#include <regex>

int msrx0=0, msrx1=0, mstx0=0, mstx1=0;

std::regex firstdigit("\\d+");

namespace ns3 {

using json = nlohmann::json;
using namespace std;
NS_LOG_COMPONENT_DEFINE ("MyGymEnv");
NS_OBJECT_ENSURE_REGISTERED (MyGymEnv);

MyGymEnv::MyGymEnv (json config, std::string path)
{
  configLogs(config, "MyGymEnv"); // TODO pass loglevel json instead of whole json config
  configLogs(config, "utilgym");

  NS_LOG_INFO("INFO: Constructing MyGymEnv...");

  NS_ABORT_MSG_IF(config["ns3Sim"]["configSim"]["raAlg"].get<std::string>() != "drl",
   "ERROR: MyGymEnv requires <drl> Rate Adaptation Algorithm. Algorithm used: <" 
   << config["ns3Sim"]["configSim"]["raAlg"].get<std::string>() << ">");
  
  this->config = config;
  
  this->decision_interval = Seconds (config["Gym"]["decisionInterval"].get<double> ());
  Simulator::Schedule (Seconds (2.1), &MyGymEnv::ScheduleNextStateRead, this);
  this->obShape = {4,};  // [SNR, packet_loss_rate, previous_MCS, distance]

  this->avgDataRate = 0;
  this->nSuccess = 0;
  this->nAttempts = 0;

  this->avgSNR = 0;
  this->snrCounter = 0;
  this->prevMcs = 0;

  ReqCheck(config);

  Config::Connect ("/NodeList/1/DeviceList/*/$ns3::WifiNetDevice/Phy/MonitorSnifferRx",
                   MakeCallback (&MyGymEnv::MonitorRX, this));
  Config::Connect ("/NodeList/0/DeviceList/*/$ns3::WifiNetDevice/Phy/MonitorSnifferTx",
                   MakeCallback (&MyGymEnv::MonitorTX, this));

  NS_LOG_INFO ("INFO: Constructing MyGymEnv... Ok!");
}

void
MyGymEnv::ScheduleNextStateRead ()
{ 
  NS_LOG_FUNCTION (this);
  Simulator::Schedule (decision_interval, &MyGymEnv::ScheduleNextStateRead, this);
  Notify ();
}

Ptr<OpenGymSpace>
MyGymEnv::GetActionSpace ()
{
  Ptr<OpenGymDiscreteSpace> actionSpace = CreateObject<OpenGymDiscreteSpace>(DefineDiscreteActionSpace(this->config));
  return actionSpace;
}

Ptr<OpenGymSpace>
MyGymEnv::GetObservationSpace ()
{ 
  NS_LOG_INFO ("INFO: Defining Observation Space...");
  Ptr<OpenGymBoxSpace> observationSpace = CreateObject<OpenGymBoxSpace> (0, 1, this->obShape, TypeNameGet<float> ());
  NS_LOG_INFO ("INFO: Defining Observation Space... Ok!");
  return observationSpace;
}

bool
MyGymEnv::ExecuteActions (Ptr<OpenGymDataContainer> action)
{
  NS_LOG_DEBUG("DEBUG: Action ID: " << action);
  // Record chosen MCS so GetObservation can include it as previous_MCS next step
  Ptr<OpenGymDiscreteContainer> discrete = DynamicCast<OpenGymDiscreteContainer>(action);
  this->prevMcs = discrete->GetValue();
  ApplyAction(this->config, action);
  return true;
}

Ptr<OpenGymDataContainer>
MyGymEnv::GetObservation ()
{
  Ptr<OpenGymBoxContainer<float>> box = CreateObject<OpenGymBoxContainer<float>> (this->obShape);
  box->AddValue(CalcSnrObservation(this->config, this->nSuccess, this->avgSNR));
  box->AddValue(CalcPacketLossObservation(this->nSuccess, this->nAttempts));
  box->AddValue(CalcMcsObservation(this->prevMcs));
  box->AddValue(CalcDistanceObservation());
  return box;
}

float
MyGymEnv::GetReward ()
{
  float reward = CalculateReward(this->config,
                                this->nSuccess,
                                this->nAttempts,
                                this->avgDataRate);

  NS_LOG_DEBUG("DEBUG: Reward value: " << reward << "\n");
  return reward;
}

bool
MyGymEnv::GetGameOver ()
{ 
  ResetAttributes();
  return CheckGameOver(this->config);
}

std::string
MyGymEnv::GetExtraInfo ()
{ 
  // Define extra info. Optional
  std::string myInfo = "testInfo";
  myInfo += "|123";
  return myInfo;
}

void
MyGymEnv::ResetAttributes ()
{
  this->nAttempts = 0;
  this->nSuccess = 0;
  this->avgSNR = 0;
  this->snrCounter = 0;
  this->avgDataRate = 0;
  this->rateCounter = 0;
}

void
MyGymEnv::MonitorRX (std::string context, Ptr<const Packet> packet, uint16_t channelFreqMhz,
                     WifiTxVector txVector, MpduInfo aMpdu, SignalNoiseDbm signalNoise,
                     uint16_t staId)
{
  this->nSuccess++; 
  this->snrCounter++; 
  double snr_value = signalNoise.signal - signalNoise.noise;
  snr_value = pow (10, snr_value / 10);
  this->avgSNR = (this->avgSNR * (this->snrCounter - 1)/ this->snrCounter) + 
                (snr_value/ this->snrCounter);
  
  NS_LOG_DEBUG ("RX Current Values - Suc: " << this->nSuccess << 
                " | Snr: " << this->avgSNR << 
                " | sCo: " << this->snrCounter);
  
  smatch substring; 
  std::regex_search(context, substring, firstdigit);
  if(substring[0] == "0")
    msrx0++;
  else if(substring[0] == "1")
    msrx1++;
}

void
MyGymEnv::MonitorTX (std::string context, Ptr<const Packet> packet, uint16_t channelFreqMhz,
                     WifiTxVector txVector, MpduInfo aMpdu, uint16_t staId)
{
  WifiMode wifi = txVector.GetMode ();
  uint64_t datarate=0;

  if (this->config["Gym"]["version"] == "drl-la" || config["Gym"]["version"] == "mydrl-la")
    datarate = wifi.GetDataRate (txVector.GetChannelWidth (), 
                                txVector.GetGuardInterval (),
                                txVector.GetNss ());
  else if (this->config["Gym"]["version"] == "dara")
    datarate = wifi.GetDataRate(txVector.GetChannelWidth());

  this->rateCounter++;
  this->avgDataRate = (this->avgDataRate * (rateCounter - 1)/ rateCounter) + (datarate/ rateCounter);
  this->nAttempts++;
  
  NS_LOG_DEBUG ("TX Current Values - Att: " << this->nAttempts << 
              " | aDR: " << this->avgDataRate/1e6 << 
              " | lastDR: " << datarate);

  smatch substring; 
  std::regex_search(context, substring, firstdigit);
  if(substring[0] == "0")
    mstx0++;
  else if(substring[0] == "1")
    mstx1++;
   
}

TypeId
MyGymEnv::GetTypeId (void)
{
  static TypeId tid = TypeId ("MyGymEnv")
                          .SetParent<OpenGymEnv> ()
                          .SetGroupName ("OpenGym")
                          .AddConstructor<MyGymEnv> ();
  return tid;
}
void
MyGymEnv::DoDispose ()
{
}
MyGymEnv::~MyGymEnv ()
{
} // destructor
MyGymEnv::MyGymEnv ()
{
} // og constructor

} // namespace ns3
