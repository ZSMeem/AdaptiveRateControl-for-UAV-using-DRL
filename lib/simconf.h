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


#include "json.hpp"

#include <ns3/wifi-module.h>
#include <ns3/mobility-module.h>
#include <ns3/internet-module.h>

namespace ns3
{

  using json = nlohmann::json;

  /**
  * @brief Configures the mobility model for each node throughout the simulation. 
  * @param config the json object that contains config values. 
  * @param nodes the node container to install the applications. 
  * @param interfaces the ipv4 interface container to retrief the IPv4 addresses. 
  */
  void configApps(json config, NodeContainer nodes, Ipv4InterfaceContainer interfaces);

  /**
  * @brief Configures the mobility model for each node throughout the simulation. 
  * @param config the json object that contains config values. 
  */
  void configMobility(json config);

  /**
  * @brief Configures the initial nodes position according to the json config file. 
  * @warning this function does not configure or install any mobility model.
  * @param config the json object that contains config values.
  * @return The configured mobilityhelper. 
  */
  MobilityHelper configInitPosition(json config);

  /**
  * @brief Configures WiFi parameters such as standard and Rate Adaptation Algorithm. 
  * @param config the json object that contains config values. 
  * @return The configured WifiHelper. 
  */
  WifiHelper configWifi(json config, std::string raAlg);

  /**
  * @brief Configures multiple WiFi Phy parameters. 
  * @param config the json object that contains config values. 
  * @param freqMHz The configured channel frequency. 
  * @return The configured YansWifiPhyHelper. 
  */
  YansWifiPhyHelper configWifiPhy(json config, int freqMHz);

  /**
  * @brief Configures AdHocWiFiMac default parameters and enables/disables Frame Aggregation. 
  * @param config the json object that contains config values. 
  * @return The configured WifiMacHelper. 
  */
  WifiMacHelper configWifiMac(json config);

  /**
  * @brief Sets RSSI Threshold for preamble detection and configures ARP to expire for longer periods (default is 120sec). 
  * @warning Function must be called only after everything is installed.
  */
  void configMisc();

  /**
  * @brief Configures the relay routes when we have a 3 node network. 
  * @param config the json object that contains config values. 
  * @warning Function aborts if node number is not 3.
  */
  void configRelayRoutes(json config);
  
} // namespace ns3