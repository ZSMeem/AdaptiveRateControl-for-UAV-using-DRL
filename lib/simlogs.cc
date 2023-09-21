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


#include "simlogs.h"
#include "myutils.h"
#include "json.hpp"
#include <ns3/log.h>
#include <ns3/mobility-model.h>
#include <ns3/constant-velocity-mobility-model.h>
#include <ns3/node.h>
#include <ns3/node-container.h>
#include <ns3/vector.h>
#include "ns3/core-module.h"

namespace ns3
{
  NS_LOG_COMPONENT_DEFINE("simlogs");
  using json = nlohmann::json;

  

  std::string
  Positions()
  {
    std::stringstream ss;
    NodeContainer c = NodeContainer::GetGlobal();
    
    for (uint32_t i = 0; i < c.GetN(); i++) //log nodes position
    {
      Ptr<MobilityModel> mobility = c.Get(i)->GetObject<MobilityModel>();
      Vector pos = mobility->GetPosition();
      ss << ";" << pos.x << ";" << pos.y << ";" << pos.z;
      NS_LOG_DEBUG("Node "<< i << " position: \t" << pos.x << "\t" << pos.y << "\t" << pos.z);
    }
    return ss.str();
  }

  std::string
  Distances()
  {
    std::stringstream ss;
    NodeContainer c = NodeContainer::GetGlobal();
   
    for (uint32_t i = 0; i < c.GetN() - 1; i++) //log distances between FGW and other nodes
    {
      //FGW is assumed to be the last node id
      double dist = calculateDistanceBetweenNodes(c.Get(i), c.Get(c.GetN()-1));
      ss << ";" << dist;
      NS_LOG_DEBUG("Node "<< i << " distance to FGW: \t" << dist);
    }
    
    return ss.str();    
  }

  std::string
  Throughputs(double rxByteCounter, double oldRxByteCounter, double frequency)
  {
    std::stringstream ss;
    
    double throughput = ((rxByteCounter - oldRxByteCounter) * 8) / (1e6 * frequency);

    ss << throughput;

    return ss.str();
  }

  void
  configPCAP (json config, NetDeviceContainer netDevices, YansWifiPhyHelper wifiPhy)
  {
    NS_LOG_INFO ("INFO: Configuring PCAP files...");
    
    std::ostringstream fileBK, fileFAP, fileFGW;
    std::string path = config["ns3Sim"]["configSim"]["path"].get<std::string> ();

    fileBK << path << "/bkh.pcap";
    fileFAP << path << "/fap.pcap";
    fileFGW << path << "/fgw.pcap";

    wifiPhy.EnablePcap (fileBK.str (), netDevices.Get (0));
    wifiPhy.EnablePcap (fileFAP.str (), netDevices.Get (1));
    wifiPhy.EnablePcap (fileFGW.str (), netDevices.Get (2));
    
    NS_LOG_INFO ("INFO: Configuring PCAP files... Ok!");
  }

  void
  configLogs (json config, const char* component)
  {
    NS_LOG_INFO("INFO: Configuring logs for " << component <<" ...");
    //TODO currently, it assumes same debug level for every component.
    json logLevels = config["ns3Sim"]["logLevels"];
    //LogComponentEnable("MinstrelHtWifiManager", LOG_LEVEL_DEBUG);
    if (logLevels["ERROR"].get<bool> ())
      LogComponentEnable(component, LOG_ERROR);
    if (logLevels["WARN"].get<bool> ())
      LogComponentEnable(component, LOG_WARN);
    if (logLevels["INFO"].get<bool> ()){
      LogComponentEnable(component, LOG_INFO);
    }
    if (logLevels["DEBUG"].get<bool> ())
      LogComponentEnable(component, LOG_DEBUG);

    NS_LOG_INFO("INFO: Configuring logs for " << component <<" ... Ok!");
  }

} // namespace ns3