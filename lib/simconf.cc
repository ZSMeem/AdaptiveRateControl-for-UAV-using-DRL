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


#include "simconf.h"
#include "myutils.h"
#include "json.hpp"
#include <ns3/log.h>
#include <ns3/wifi-module.h>
#include <ns3/core-module.h>
#include <ns3/internet-module.h>
#include <ns3/applications-module.h>
#include <ns3/mobility-module.h>

namespace ns3
{
  NS_LOG_COMPONENT_DEFINE("simconf");
  using json = nlohmann::json;
  
  void
  configApps (json config, NodeContainer nodes, Ipv4InterfaceContainer interfaces)
  {
    NS_LOG_INFO ("INFO: Configuring Apps...");
    json defaultValues = config["ns3Sim"]["defaultValues"];
    std::string appType = config["ns3Sim"]["configSim"]["trafficProtocol"].get<std::string>();
    ApplicationContainer appContainer;
    json nodeID = defaultValues["nodeID"];

    if (appType == "tcp")
      {
        Config::SetDefault ("ns3::TcpSocket::SegmentSize", UintegerValue (1400)); // 1448 tomaso
        PacketSinkHelper rx ("ns3::TcpSocketFactory",
                            InetSocketAddress (Ipv4Address::GetAny (), 9)); // port number 9
        appContainer = rx.Install (nodes.Get (nodeID["rx"]));
      }
    else if (appType == "udp")
      {
        PacketSinkHelper rx ("ns3::UdpSocketFactory",
                            InetSocketAddress (Ipv4Address::GetAny (), 9)); // port number 9
        appContainer = rx.Install (nodes.Get (nodeID["rx"]));
      }
  
    if (appType == "tcp")
      {
        BulkSendHelper tx ("ns3::TcpSocketFactory",
                          InetSocketAddress (interfaces.GetAddress (nodeID["rx"]), 9));
        tx.SetAttribute (
            "MaxBytes",
            UintegerValue (0)); // Set the amount of data to send in bytes.  Zero is unlimited.
        appContainer = tx.Install (nodes.Get (nodeID["tx"]));
      }
    else if (appType == "udp")
      {
        OnOffHelper tx (
            "ns3::UdpSocketFactory",
            interfaces.GetAddress (nodeID["tx"])); // interface of node 0 (sender) as tx
        tx.SetAttribute ("OnTime", StringValue ("ns3::ConstantRandomVariable[Constant=1.0]"));
        tx.SetAttribute ("OffTime",
                        StringValue ("ns3::ConstantRandomVariable[Constant=0.0]")); // allways ON
        tx.SetAttribute ("PacketSize", UintegerValue (1400));
        tx.SetAttribute ("DataRate", DataRateValue (DataRate (
                defaultValues["udpDataRate"].get<std::string> ()))); // transmission data-rate for the UDP connection in Mbps
        AddressValue remoteAddress (
            InetSocketAddress (interfaces.GetAddress (nodeID["rx"]), 9)); // pointing to the rx
        tx.SetAttribute ("Remote", remoteAddress);
        appContainer = tx.Install (nodes.Get (nodeID["tx"]));
      }

    if (config["ns3Sim"]["configSim"]["enableProbingApp"])
      {
        ApplicationContainer probingApp;
        // Probing SNR Packet
        Ipv4Mask mask ("255.255.255.0");
        UdpEchoClientHelper echoClient (
            interfaces.GetAddress (0).GetSubnetDirectedBroadcast (mask), 10);
        echoClient.SetAttribute ("MaxPackets", UintegerValue (100000));
        echoClient.SetAttribute ("Interval", TimeValue (Seconds (0.01)));
        echoClient.SetAttribute ("PacketSize", UintegerValue (1));
        probingApp = echoClient.Install (nodes.Get (1));
        appContainer.Add (probingApp);
      }
      
    appContainer.Start (Seconds(1));
    appContainer.Stop(Seconds(config["ns3Sim"]["defaultValues"]["simDuration"].get<double>()));
    NS_LOG_INFO("INFO: Configuring Apps... Ok!");
  }

  void
  configMobility (json config)
  {
    NS_LOG_INFO ("INFO: Configuring Mobility...");
    json configSim = config["ns3Sim"]["configSim"];
    json defaultValues = config["ns3Sim"]["defaultValues"];
    json configMobility = configSim["mobility"];

    NodeContainer nodes = NodeContainer::GetGlobal();
    MobilityHelper mobility = configInitPosition(config);
    std::string mobilityModel = configMobility["mobModel"].get<std::string> ();
    int simDuration = defaultValues["simDuration"].get<double> ();

    if (mobilityModel == "const")
      {
        mobility.SetMobilityModel("ns3::ConstantPositionMobilityModel");
        mobility.Install (nodes);
        
        NS_LOG_INFO ("INFO: Configuring Constant Position Mobility... Ok!");
        return;
      }
    if (mobilityModel == "random")
      {
        mobility.SetMobilityModel("ns3::ConstantVelocityMobilityModel");
        mobility.Install (nodes);
        
        Ptr<UniformRandomVariable> random_num = CreateObject<UniformRandomVariable> ();
        uint16_t frequency = configMobility["changeFrequency"].get<int> ();
        uint16_t times_called = simDuration/frequency;
        uint16_t mov_duration;

        std::vector<int> maxRandom = configMobility["maxRandom"];
        Vector max_box = Vector(maxRandom.at(0), maxRandom.at(1), maxRandom.at(2));
        Vector velocity, future_pos;
        bool condition=true;

        for(uint8_t i=0 ; i < nodes.GetN() ; i++)
          {
            Ptr<ConstantVelocityMobilityModel> mob_model = DynamicCast<ConstantVelocityMobilityModel> (nodes.Get(i)->GetObject<MobilityModel>());
            Vector curr_pos = mob_model->GetPosition();
 
            for(uint8_t j=0 ; j < times_called ; j++)
              {
                do{ 
                  future_pos.x = double(random_num->GetInteger(0, max_box.x));
                  future_pos.y = double(random_num->GetInteger(0, max_box.y)); 
                  future_pos.z = double(random_num->GetInteger(0, max_box.z));

                  mov_duration = random_num->GetInteger(1, frequency);

                  velocity.x = double((future_pos.x-curr_pos.x)/mov_duration);
                  velocity.y = double((future_pos.y-curr_pos.y)/mov_duration);
                  velocity.z = double((future_pos.z-curr_pos.z)/mov_duration);

                  int abs_velocity = sqrt(pow(abs(velocity.x),2)+pow(abs(velocity.y),2)+pow(abs(velocity.z),2));
                  condition = (abs_velocity <= configMobility["maxVelocity"].get<int>());

                }while(!condition);

                double config_moment = j*frequency;
                NS_LOG_INFO("Future movement of node "<< double(i) << " | Velocity: " << velocity << " | Duration: " << mov_duration << " | Final Position: "<< future_pos);
                Simulator::Schedule(Seconds(config_moment), &SetNodeMovement, mob_model, velocity);
                Simulator::Schedule(Seconds(config_moment+mov_duration), &SetNodeMovement, mob_model, Vector(0,0,0));
                curr_pos = future_pos; 
              }
          }
        NS_LOG_INFO ("INFO: Configuring Random Mobility... Ok!");
      }

    mobility.SetMobilityModel ("ns3::WaypointMobilityModel");
    mobility.Install (nodes);
    Ptr<WaypointMobilityModel> mob_model =
      DynamicCast<WaypointMobilityModel> (NodeList::GetNode (1)->GetObject<MobilityModel> ());
    
    //TODO : Make waypoints definable in config.json (similar to initPosType)
    if (mobilityModel == "moveaway") 
      {
        Waypoint w1 = (Waypoint (Seconds (2), Vector (10, 0, 0)));
        Waypoint w2 = (Waypoint (Seconds (simDuration), Vector (1100, 0, 0)));
        mob_model->AddWaypoint (w1);
        mob_model->AddWaypoint (w2);
      }
    else if (mobilityModel == "waypoint")
      {
        Waypoint w1 = (Waypoint (Seconds (2), Vector (10, 0, 0)));
        Waypoint w2 = (Waypoint (Seconds (simDuration / 2), Vector (1300, 0, 0)));
        Waypoint w3 = (Waypoint (Seconds (simDuration), Vector (10, 0, 0)));
        mob_model->AddWaypoint (w1);
        mob_model->AddWaypoint (w2);
        mob_model->AddWaypoint (w3);
      }
    else if (mobilityModel == "rwaypoint")
      {
        Waypoint w1 = (Waypoint (Seconds (2), Vector (1300, 0, 0)));
        Waypoint w2 = (Waypoint (Seconds (simDuration / 2), Vector (10, 0, 0)));
        Waypoint w3 = (Waypoint (Seconds (simDuration), Vector (1300, 0, 0)));
        mob_model->AddWaypoint (w1);
        mob_model->AddWaypoint (w2);
        mob_model->AddWaypoint (w3);
      }
    NS_LOG_INFO ("INFO: Configuring Mobility... Ok!");
  }

  MobilityHelper 
  configInitPosition(json config)
  {
    NS_LOG_INFO ("INFO: Configuring Initial Positions...");

    MobilityHelper mobility;
    json mobConfig = config["ns3Sim"]["configSim"]["mobility"];
    std::string initPositionType = mobConfig["initPosType"].get<std::string> ();
    Ptr<ListPositionAllocator> positionAlloc = CreateObject<ListPositionAllocator> ();
 
    for (int node = 0; node < config["ns3Sim"]["defaultValues"]["nodes"].get<double> (); node++)
    {
      Vector position = {};
      if(initPositionType == "manual")
      {
        position = Vector (mobConfig["initManual"][node][0].get<double> (),  // x
                           mobConfig["initManual"][node][1].get<double> (),  // y
                           mobConfig["initManual"][node][2].get<double> ());// z
      }
      else if(initPositionType == "random")
      {
        Ptr<UniformRandomVariable> random_num = CreateObject<UniformRandomVariable> ();
        position = Vector(random_num->GetInteger(0, mobConfig["maxRandom"][0].get<double> ()), // x
                          random_num->GetInteger(0, mobConfig["maxRandom"][1].get<double> ()), // y
                          random_num->GetInteger(0, mobConfig["maxRandom"][2].get<double> ()));// z
      }
      NS_LOG_DEBUG("DEBUG: Positioning Node: " << node  << " in coordinates: " << position);
      positionAlloc->Add (position);
    }  
    mobility.SetPositionAllocator (positionAlloc);

    NS_LOG_INFO ("INFO: Configuring Initial Positions... Ok!");
    return mobility;
  }

  WifiHelper
  configWifi (json config, std::string raAlg)
  {
    NS_LOG_INFO ("INFO: Configuring Wifi...");
    
    WifiHelper wifi;

    json configSim = config["ns3Sim"]["configSim"];

    std::string wifiStandard = configSim["wifiStandard"].get<std::string> ();
    std::vector<std::string> dataRates;  
    
    if (wifiStandard == "a")
    {
      wifi.SetStandard (WIFI_STANDARD_80211a);
      dataRates = configSim["ofdmDataRates"]; // define datarates   HT->11n VHT->11ac HE->11ax
    }
    else if (wifiStandard == "n")
    {
      wifi.SetStandard (WIFI_STANDARD_80211n);
      dataRates = configSim["htDataRates"];// define datarates   HT->11n VHT->11ac HE->11ax
    }
    else if (wifiStandard == "ac")
    {
      wifi.SetStandard (WIFI_STANDARD_80211ac);
      dataRates = configSim["vhtDataRates"];// define datarates   HT->11n VHT->11ac HE->11ax
    }

    if (raAlg == "None")
    {
      raAlg = configSim["raAlg"].get<std::string> ();
    }
    
    // if(raAlg=="min") wifi.SetStandard (WIFI_STANDARD_80211g); // --> Problems with Channel Frequency (different standard)
    /*if (!relay){
      wifi.SetRemoteStationManager ("ns3::IdealWifiManager");
      return wifi;
    }
    */
    if (raAlg == "min")
      wifi.SetRemoteStationManager ("ns3::MinstrelHtWifiManager");
    else if (raAlg == "id")
      wifi.SetRemoteStationManager ("ns3::IdealWifiManager");

    else if (raAlg == "fixed")
    {
      std::string dataRateStr = dataRates.at (configSim["fixedMCS"].get<double> ());
      wifi.SetRemoteStationManager ("ns3::ConstantRateWifiManager", "DataMode",
                                    StringValue (dataRateStr), "ControlMode",
                                    StringValue (dataRateStr));
    }
    else if (raAlg == "drl")
    {
      std::string dataRateStr =
          dataRates.at (0); // starts with MCS0 (adapts after 1 decision interval)
      // IF ns3::MyWifiManager is not found, check install script
      wifi.SetRemoteStationManager ("ns3::MyWifiManager", "DataMode", StringValue (dataRateStr), "ControlMode", StringValue (dataRateStr));
    }
    else if (raAlg == "lupo")
        wifi.SetRemoteStationManager ("ns3::LupoWifiManager");

    NS_LOG_INFO ("INFO: Configuring Wifi... Ok!");
    return wifi;
  }

  YansWifiPhyHelper
  configWifiPhy (json config, int freqMHz)
  {
    NS_LOG_INFO ("INFO: Configuring WifiPhy...");
    json defaultValues = config["ns3Sim"]["defaultValues"];
    YansWifiPhyHelper wifiPhy;
    YansWifiChannelHelper wifiChannel;
    int channelBW = int (defaultValues["channelBW"]);
    wifiPhy.Set ("Frequency", UintegerValue (freqMHz)); //https://en.wikipedia.org/wiki/List_of_WLAN_channels 
    wifiPhy.Set ("ChannelWidth", UintegerValue (channelBW)); // MHz || 20 -> 5180 || 40 -> 5230 || 80 -> 5290 || 160 ->5250 
    wifiPhy.Set ("RxGain", DoubleValue (defaultValues["antennaGain"])); // dBi
    wifiPhy.Set ("TxGain", DoubleValue (defaultValues["antennaGain"])); // dBi
    wifiPhy.Set ("TxPowerStart", DoubleValue (defaultValues["txpower"])); // dBm = 100mW
    wifiPhy.Set ("TxPowerEnd", DoubleValue (defaultValues["txpower"])); // dBm = 100mW
    wifiPhy.SetErrorRateModel ("ns3::NistErrorRateModel"); // just to make sure NistError is selected
    // ns-3 supports RadioTap and Prism tracing extensions for 802.11
    wifiPhy.SetPcapDataLinkType (YansWifiPhyHelper::DLT_IEEE802_11_RADIO);
    std::string propagationLoss = config["ns3Sim"]["configSim"]["propagationLoss"].get<std::string> ();

    wifiChannel.SetPropagationDelay ("ns3::ConstantSpeedPropagationDelayModel");
    if (propagationLoss == "fixedrss")
      {
        wifiChannel.AddPropagationLoss ("ns3::FixedRssLossModel", "Rss", DoubleValue (-40)); //TODO Hardcoded
        Simulator::Schedule(Seconds(0), &ChangeRss, -1, 1);
      }
    else if (propagationLoss == "friis")
      wifiChannel.AddPropagationLoss (
          "ns3::FriisPropagationLossModel", "Frequency",
          DoubleValue (freqMHz * 1e6)); // freq in Hz
    else if (propagationLoss == "rician")
      {
        wifiChannel.AddPropagationLoss ("ns3::FriisPropagationLossModel", "Frequency",
                                        DoubleValue (freqMHz * 1e6));
        wifiChannel.AddPropagationLoss ("ns3::NakagamiPropagationLossModel", "Distance1",
                                        DoubleValue (0), "Distance2", DoubleValue (0), "m0",
                                        DoubleValue (0), "m1", DoubleValue (0),
                                        // Only define this "m", since we only want 1 "m" parameter
                                        "m2",
                                        DoubleValue (RicianKFactor2NakagamiMParameter (
                                            defaultValues["ricianKfactordB"].get<double> ())));
      }
    wifiPhy.SetChannel (wifiChannel.Create ());

    NS_LOG_INFO ("INFO: Configuring WifiPhy... Ok!");
    return wifiPhy;
  }

  WifiMacHelper
  configWifiMac (json config)
  {
    json configSim = config["ns3Sim"]["configSim"];
    NS_LOG_INFO("INFO: Configuring WifiMac...");
    WifiMacHelper wifiMac;
 
    
    if (!configSim["enableFrameAggregation"].get<bool> ())
    { 
      NS_LOG_INFO("INFO: Disabling Frame Aggregation...");
      wifiMac.SetType ("ns3::AdhocWifiMac",
                        "VO_MaxAmsduSize", UintegerValue (0),
                        "VI_MaxAmsduSize", UintegerValue (0),
                        "BE_MaxAmsduSize", UintegerValue (0),
                        "BK_MaxAmsduSize", UintegerValue (0),
                        "VO_MaxAmpduSize", UintegerValue (0),
                        "VI_MaxAmpduSize", UintegerValue (0),
                        "BE_MaxAmpduSize", UintegerValue (0),
                        "BK_MaxAmpduSize", UintegerValue (0));
      NS_LOG_INFO("INFO: Disabling Frame Aggregation... Ok!");
    }
    else
      wifiMac.SetType ("ns3::AdhocWifiMac");

    NS_LOG_INFO ("INFO: Configuring WifiMac... Ok!");
    return wifiMac;
  }

  void
  configMisc ()
  { 
    NS_LOG_INFO ("INFO: Configuring other protocols...");

    Config::Set ("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/Phy/PreambleDetectionModel/"
                "$ns3::ThresholdPreambleDetectionModel/MinimumRssi",
                DoubleValue (-94)); 

    Config::Set (
        "/NodeList/*/$ns3::Ipv4L3Protocol/InterfaceList/*/ArpCache/AliveTimeout",
        TimeValue (Seconds (500))); 
    Config::Set (
        "/NodeList/*/$ns3::ArpL3Protocol/CacheList/*/AliveTimeout",
        TimeValue (Seconds (500))); 
    Config::Set (
        "/NodeList/*/$ns3::Ipv4L3Protocol/InterfaceList/*/ArpCache/DeadTimeout",
        TimeValue (Seconds (500))); 
    Config::Set (
        "/NodeList/*/$ns3::ArpL3Protocol/CacheList/*/DeadTimeout",
        TimeValue (Seconds (500))); 

    NS_LOG_INFO ("INFO: Configuring other protocols... Ok!");
  }

  void
  configRelayRoutes (json config)
  {
    NS_LOG_INFO ("INFO: Configuring Relay Routes...");

    NodeContainer nodes = NodeContainer::GetGlobal();
    NS_ABORT_MSG_IF(nodes.GetN() != 3, "ERROR: if Configuring Relay Routes, node number must be = 3");

    Ipv4StaticRoutingHelper staticRoutingHelper;
    json nodeID = config["ns3Sim"]["defaultValues"]["nodeID"];

    Ptr<Ipv4> ipv4_rx = nodes.Get (nodeID["rx"])->GetObject<Ipv4> ();
    Ptr<Ipv4> ipv4_tx = nodes.Get (nodeID["tx"])->GetObject<Ipv4> ();
    Ptr<Ipv4> ipv4_relay = nodes.Get (nodeID["relay"])->GetObject<Ipv4> ();

    Ptr<Ipv4StaticRouting> static_routing_rx = staticRoutingHelper.GetStaticRouting (ipv4_rx);
    Ptr<Ipv4StaticRouting> static_routing_tx = staticRoutingHelper.GetStaticRouting (ipv4_tx);

    Ipv4Address ip_address_rx = ipv4_rx->GetAddress (1, 0).GetLocal ();
    Ipv4Address ip_address_tx = ipv4_tx->GetAddress (1, 0).GetLocal ();
    Ipv4Address ip_address_relay = ipv4_relay->GetAddress (1, 0).GetLocal ();

    static_routing_rx->AddHostRouteTo (ip_address_tx, ip_address_relay, 1);
    static_routing_tx->AddHostRouteTo (ip_address_rx, ip_address_relay, 1);

    NS_LOG_INFO ("INFO: Configuring Relay Routes... Ok!");
  }

} // namespace ns3