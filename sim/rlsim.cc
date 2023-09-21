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
#include "../lib/simconf.h"
#include "../lib/simlogs.h"
#include "../lib/myutils.h"
#include "../rl/gym.h"
#include <ns3/network-module.h>
#include <ns3/wifi-module.h>
#include <ns3/internet-module.h>
#include <ns3/flow-monitor-module.h>
#include <ns3/core-module.h>
#include <ns3/opengym-module.h>
#include <ns3/ns3-ai-module.h>

using namespace ns3;

using json = nlohmann::json;

NS_LOG_COMPONENT_DEFINE ("sim");

int
main (int argc, char **argv)
{
  json config = SetupJsonConfig();

  configLogs(config, "sim");
  configLogs(config, "simlogs");
  configLogs(config, "myutils"); 
  configLogs(config, "simconf");

  NS_LOG_INFO("INFO: Starting NS-3 Simulation configuration...");

  config = configCMD (argc, argv, config);

  json defaultValues = config["ns3Sim"]["defaultValues"];
  json configSim = config["ns3Sim"]["configSim"];

  RngSeedManager::SetSeed (defaultValues["simSeed"].get<double> ());
  RngSeedManager::SetRun (defaultValues["simRun"].get<double> ());

  double n_nodes = defaultValues["nodes"].get<double>();
  NodeContainer adhocNodes;

  adhocNodes.Create (n_nodes); // NODE 0 = TX ; NODE 1 = RX

  configMobility (config);
  
  WifiHelper wifi;
  wifi = configWifi (config, "None");

  YansWifiPhyHelper wifiPhy;
  
  wifiPhy = configWifiPhy(config, 5180);
  
  WifiMacHelper wifiMac;
  wifiMac = configWifiMac (config);
  
  NetDeviceContainer devices;

  for (int i = 0; i < n_nodes ; i++)
    devices.Add(wifi.Install(wifiPhy, wifiMac, adhocNodes.Get(i)));
  
  //if (configSim["genPCAP"].get<bool> ())
  //configPCAP (devices, wifiPhy1);
  
  InternetStackHelper internet;
  internet.Install (adhocNodes);

  Ipv4AddressHelper ipv4;
  ipv4.SetBase ("10.0.0.0", "255.255.255.0");
  
  Ipv4InterfaceContainer interfaces;
  interfaces = ipv4.Assign (devices);

  configApps (config, adhocNodes, interfaces);

  configMisc ();

  NS_LOG_INFO ("INFO: Starting NS-3 Simulation configuration... Ok!");
  
  Ptr<MyGymEnv> myGymEnv = nullptr;
  Ptr<OpenGymInterface> openGymInterface = nullptr;

  if (configSim["enableGym"].get<bool> ())
  {
    NS_LOG_INFO ("INFO: Starting Gym...");
    openGymInterface = CreateObject<OpenGymInterface> 
      (defaultValues["openGymPort"].get<double> ());
    myGymEnv = CreateObject<MyGymEnv> (config, config["ns3Sim"]["configSim"]["path"].get<std::string> ());
    myGymEnv->SetOpenGymInterface (openGymInterface);
    NS_LOG_INFO ("INFO: Starting Gym... Ok!");
  }

  Monitor(config, true);
  
  Ptr<FlowMonitor> flowMonitor;
  FlowMonitorHelper flowHelper;
  std::ostringstream flowmon_file;

  flowmon_file
      << config["ns3Sim"]["configSim"]["path"].get<std::string> ()
      << "/flowmonitor.xml"; // logs filenames for file generation (e.g., .pcap files, flowmonitor)
  if (configSim["enableFlowMonitor"].get<bool> ())
    flowMonitor = flowHelper.InstallAll ();

  NS_LOG_INFO ("INFO: Starting Simulation.");
  Simulator::Stop (Seconds (config["ns3Sim"]["defaultValues"]["simDuration"].get<double> ()));
  Simulator::Run ();
  NS_LOG_INFO ("INFO: Finishing Simulation.");
  Simulator::Destroy ();

  if (configSim["enableFlowMonitor"].get<bool> ())
    flowMonitor->SerializeToXmlFile (flowmon_file.str (), true, true);
  
  if (configSim["enableGym"].get<bool> ())
  {
    openGymInterface->NotifySimulationEnd (); 
  }

  return 0;
}
