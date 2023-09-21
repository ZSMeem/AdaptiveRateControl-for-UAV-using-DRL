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

#pragma once

#include <string>
#include "json.hpp"
#include <ns3/wifi-module.h>
#include <ns3/core-module.h>


namespace ns3
{

  using json = nlohmann::json;

  /**
  * @brief Outputs the nodes positions, sorted by ID.
  * @return A String containing every node position in a .csv format
  */
  std::string Positions();

  /**
  * @brief Outputs the distance between each node ID and the FGW, sorted by ID.
  * @warning The FGW is assumed to be the last node ID
  * @return A String containing every node distance to the FGW in a .csv format
  */
  std::string Distances();

  /**
  * @brief Outputs the link throughputs, sorted by receiver ID.
  * @return A String containing every node position in a .csv format
  */
  std::string Throughputs(double rxByteCounter, double oldRxByteCounter, double frequency);

  /**
  * @brief Configures the .pcap file generation.
  * @warning Function must be adapted if scenario changes
  */
  void configPCAP(json config, NetDeviceContainer netDevices, YansWifiPhyHelper wifiPhy);

  /**
   * @brief Configures the logging levels based on the values in a JSON config file. 
   * @param config - the json object that contains the loglevel value. 
   * @param component - The component to log. 
   */
  void configLogs(json config, const char *component);

} // namespace ns3