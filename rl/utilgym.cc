//Copyright (C) 2023, INESC TEC
//This file is part of RateRL https://gitlab.inesctec.pt/pub/ctm-win/raterl.
//
//RateRL is free software: you can redistribute it and/or modify
//it under the terms of the GNU General Public License as published by
//the Free Software Foundation, either version 3 of the License, or
//(at your option) any later version.
//
//RateRL is distributed in the hope that it will be useful,
//but WITHOUT ANY WARRANTY; without even the implied warranty of
//MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//GNU General Public License for more details.
//
//You should have received a copy of the GNU General Public License
//along with RateRL.  If not, see <http://www.gnu.org/licenses/>.

#include "../lib/json.hpp"
#include "utilgym.h"
#include <ns3/network-module.h>
#include <ns3/wifi-module.h>

#include <ns3/log.h>
#include <ns3/core-module.h>

namespace ns3
{
  NS_LOG_COMPONENT_DEFINE("utilgym");
  using json = nlohmann::json;

  void
  ApplyAction(json config, Ptr<OpenGymDataContainer> action)
  {
    if (config["Gym"]["version"] == "dara")
    {
      Ptr<OpenGymDiscreteContainer> discrete = DynamicCast<OpenGymDiscreteContainer> (action);
      uint32_t dataRateId = discrete->GetValue ();
      std::vector<std::string> dataRates = config["ns3Sim"]["configSim"]["htDataRates"];
      std::string dataRateVal = dataRates.at (dataRateId);
      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/DataMode",
                   StringValue (dataRateVal));
      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/ControlMode",
                   StringValue (dataRateVal));
    }
    else if (config["Gym"]["version"] == "mydrl-la")
    {
      Ptr<OpenGymDiscreteContainer> discrete = DynamicCast<OpenGymDiscreteContainer> (action);
      uint32_t mcs=0, cb=0; 
      uint32_t actionId = discrete->GetValue ();
      
      std::vector<std::string> dataRates = config["ns3Sim"]["configSim"]["vhtDataRates"];
      
      if (actionId < 9)
      {
        mcs = actionId;
        cb = 20;
      }
      else if (actionId >= 9 && actionId < 19)
      {
        mcs = actionId - 9;
        cb = 40;
      }
      else if (actionId >= 19 && actionId < 29)
      {
        mcs = actionId - 19;
        cb = 80;
      }
      else if (actionId >= 29 && actionId < 39)
      {
        mcs = actionId - 29;
        cb = 160;
      }
      NS_LOG_DEBUG ("DEBUG: ACTION is | " << cb << " MHz CB | " << mcs << " MCS");
      std::string dataRateVal = dataRates.at (mcs);

      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/DataMode",
                   StringValue (dataRateVal));
      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/ControlMode",
                   StringValue (dataRateVal));
      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/ChannelBandwidth",
                   UintegerValue (cb));
      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/GuardInterval",
                   UintegerValue (400)); //we cannot simulate a scenario where 800ns of GI is better.
  }
  else if (config["Gym"]["version"] == "drl-la")
    { // heber
      Ptr<OpenGymTupleContainer> tuple = DynamicCast<OpenGymTupleContainer> (action);
      uint32_t dataRateId = (DynamicCast<OpenGymDiscreteContainer> (tuple->Get (0)))->GetValue ();
      uint32_t guardIntervalId =
          (DynamicCast<OpenGymDiscreteContainer> (tuple->Get (1)))->GetValue ();
      uint32_t channelBandwidthId =
          (DynamicCast<OpenGymDiscreteContainer> (tuple->Get (2)))->GetValue ();

      std::vector<std::string> dataRates = config["ns3Sim"]["configSim"]["vhtDataRates"];
      std::vector<uint32_t> guardInterval = config["ns3Sim"]["configSim"]["GuardInterval"];
      std::vector<uint32_t> channelBandwidth = config["ns3Sim"]["configSim"]["ChannelBandwidth"];

      std::string dataRateVal = dataRates.at (dataRateId);
      uint32_t guardIntervalVal = guardInterval.at (guardIntervalId);
      uint32_t channelBandwidthVal = channelBandwidth.at (channelBandwidthId);

      NS_LOG_DEBUG ("DEBUG: ACTION is | " << guardIntervalVal << " GI | " << channelBandwidthVal << " CB | " << dataRateVal << " DataRate ");

      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/DataMode",
                   StringValue (dataRateVal));
      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/ControlMode",
                   StringValue (dataRateVal));
      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/GuardInterval",
                   UintegerValue (guardIntervalVal));
      Config::Set ("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/"
                   "RemoteStationManager/$ns3::MyWifiManager/ChannelBandwidth",
                   UintegerValue (channelBandwidthVal));
    }
  else if (config["Gym"]["version"] == "dara-to")
    {//tiago oliveira
      Ptr<OpenGymDiscreteContainer> discrete = DynamicCast<OpenGymDiscreteContainer>(action);
      
      //TO effort to make a multi dimensional action space -- bug reported : TODO: check!
      /*Ptr<OpenGymTupleContainer> discrete = DynamicCast<OpenGymTupleContainer>(action);
      uint32_t dataRateId = (DynamicCast<OpenGymDiscreteContainer>(discrete->Get(0)))->GetValue();
      uint32_t positionOptionsID = (DynamicCast<OpenGymDiscreteContainer>(discrete->Get(1)))->GetValue();*/

      uint32_t dataRateId = discrete->GetValue(); // first, the dataRateId contains the codificated value
      uint32_t posId = 0;

      while(dataRateId > 7){
        dataRateId = dataRateId - 8;
        posId = posId + 1;
      }
      double testdrive = Simulator::Now().GetSeconds();
      std::cout << "|SimTime: " << testdrive << "; |Action| DataRateId: " << dataRateId << "; PositionId: " << posId << "\n";

      std::vector<std::string> dataRates = config["ns3Sim"]["configSim"]["htDataRates"];
      std::vector<uint32_t> positionOptions = config["ns3Sim"]["configSim"]["PositionOptions"];
      
      std::string dataRateVal = dataRates.at(dataRateId);
      uint32_t posUpdate = positionOptions.at(posId);

      Config::Set("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/RemoteStationManager/$ns3::MyWifiManager/DataMode", StringValue (dataRateVal));
      Config::Set("/NodeList/0/DeviceList/0/$ns3::WifiNetDevice/RemoteStationManager/$ns3::MyWifiManager/ControlMode", StringValue (dataRateVal));
      
      if(posUpdate != 0){
        Vector CurrPos = NodeList::GetNode(2)->GetObject<MobilityModel>()->GetPosition();
        if(posUpdate == 1) NodeList::GetNode(2)->GetObject<MobilityModel>()->SetPosition(Vector (CurrPos.x + config["ns3Sim"]["configSim"]["PositionIncrement"].get<double>(), CurrPos.y, CurrPos.z));
        else NodeList::GetNode(2)->GetObject<MobilityModel>()->SetPosition(Vector (CurrPos.x - config["ns3Sim"]["configSim"]["PositionIncrement"].get<double>(), CurrPos.y, CurrPos.z));
      }
    }
  }

  float
  CalcDistanceObservation()
  {
    double maxDist = 1000; // TODO Hardcoded . depends on scenario
    NodeContainer c = NodeContainer::GetGlobal();
    double dist = CalculateDistance(c.Get(0)->GetObject<MobilityModel>()->GetPosition(),
                                    c.Get(1)->GetObject<MobilityModel>()->GetPosition());
    return dist / maxDist;
  }

  float
  CalcPacketLossObservation(float nSuccess, float nAttempts)
  {
    if (nAttempts == 0)
      return 0.0f;
    float lossRate = 1.0f - (nSuccess / nAttempts);
    // clamp to [0,1] defensively
    return std::max(0.0f, std::min(1.0f, lossRate));
  }

  float
  CalcMcsObservation(uint32_t prevMcs)
  {
    const float maxMcs = 7.0f;  // HT MCS 0–7
    return static_cast<float>(prevMcs) / maxMcs;
  }

  float
  CalcSnrObservation(json config, float nFrameSuc, float avgSNR)
  {
    float snr;

    if (nFrameSuc == 0)
    {
      snr = 0;
      NS_LOG_DEBUG("DEBUG: SNR is 0 due to no successfully transmitted frames.");
    }
    else
      snr = 10 * log10 (avgSNR); //linear -> dB conversion
    
    snr = round (snr) / 100; //normalization

    NS_LOG_DEBUG("DEBUG: SNR Observation: " << snr);
    return snr;
  }
  
  float
  CalculateReward(json config, float nFrameSuc, float nFrameAtt, float avgDR)
  {
    NS_LOG_DEBUG("nSuc: " << nFrameSuc << " | nAtt: " << nFrameAtt << " | aDR: " << avgDR/1e6);
    if (nFrameSuc == 0)
      return -1; // reward=0
    
    float maxRate=0;

    float fsr = nFrameSuc / nFrameAtt; 

    if (config["Gym"]["version"] == "dara")
      maxRate = 65; // Mega

    else if (config["Gym"]["version"] == "drl-la" || config["Gym"]["version"] == "mydrl-la")
    {
      double bw = config["ns3Sim"]["defaultValues"]["channelBW"].get<double>();

      if (bw == 20) maxRate = 86.7;
      else if (bw == 40) maxRate = 200;
      else if (bw == 80) maxRate = 433.3;
      else if (bw == 160) maxRate = 866.7;
    }

    float reward = ((avgDR / 1e6) * fsr) / maxRate;
    return reward;
  }

  bool
  CheckGameOver(json config)
  {
    // Define game over condition
    bool isGameOver = false;
    //a static variable declared within a function scope will be created and 
    // initialized once for all non-recursive calls to that function.
    float gameover_steps = config["ns3Sim"]["defaultValues"]["simDuration"].get<double> () * 10 - 21;
    static float stepCounter = 0.0; 
    stepCounter += 1;
    if (stepCounter >= gameover_steps)
      {
        isGameOver = true;
      }
    return isGameOver;
  }

  uint32_t
  DefineDiscreteActionSpace (json config)
  {
    std::string version = config["Gym"]["version"].get<std::string>();
    NS_LOG_INFO("INFO: Defining " << version << " Action Space...");
    uint32_t numRates = 0;
    
    if (version == "dara")
      numRates = config["ns3Sim"]["configSim"]["htDataRates"].size();

    else if (version == "mydrl-la")//drl-la but converting multi-discrete action space to discrete.      
      numRates = config["ns3Sim"]["configSim"]["vhtDataRates"].size () * 
                config["ns3Sim"]["configSim"]["ChannelBandwidth"].size () - 1;
    
    else if (version == "dara-to")
      numRates = config["ns3Sim"]["configSim"]["htDataRates"].size() * 
                config["ns3Sim"]["configSim"]["PositionOptions"].size();

    NS_LOG_INFO ("INFO: Defining " << version << " Action Space... Ok!");
    return numRates;
  }

  void
  ReqCheck (json config)
  { 
    if(config["Gym"]["version"] == "dara")
    {
      assert(config["ns3Sim"]["configSim"]["wifiStandard"].get<std::string> () == "n");
    }
    else if(config["Gym"]["version"] == "drl-la" || config["Gym"]["version"] == "mydrl-la")
    {
      assert(config["ns3Sim"]["configSim"]["wifiStandard"].get<std::string> () == "ac"); 
    }
  }

} // namespace ns3