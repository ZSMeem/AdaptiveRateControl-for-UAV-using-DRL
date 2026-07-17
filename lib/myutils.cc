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

#include <math.h>
#include <cmath>
#include <string>
#include <map>
#include "myutils.h"
#include "simlogs.h"
#include "json.hpp"
#include "ns3/node.h"
#include <ns3/log.h>
#include "ns3/core-module.h"
#include "ns3/mobility-module.h"

std::vector <uint32_t> rxByteCounter = {};
std::vector <uint32_t> oldRxByteCounter = {};
std::map<int, std::array <uint32_t, 2>> traceIds;

std::ofstream throughputLog; //file where throughput log is output
std::ofstream positionsLog; //file where positions log is output
std::ofstream distancesLog; //file where distances log is output


namespace ns3
{
  NS_LOG_COMPONENT_DEFINE("myutils");
  using json = nlohmann::json;
  //TODO change rss (hardcoded)
  double rss = -40; //starting rss value 
  

  void
  Monitor (json config, bool firstTime)
  {
    json defaultValues = config["ns3Sim"]["defaultValues"];
    json configSim = config["ns3Sim"]["configSim"];
    json monitorConfig = config["ns3Sim"]["monitor"];

    double frequency = monitorConfig["frequency"].get<double>();
    double fgw_id = defaultValues["nodes"].get<double>() - 1;
    
    static int tracesConnected=0;
    double now = Simulator::Now ().GetSeconds ();
    NS_LOG_INFO("SimTime: " << now);

    if(firstTime)
    {

      if(monitorConfig["throughput"].get<bool>())
      {
        throughputLog.open(configSim["path"].get<std::string>() + "/throughput.csv",
                      std::ios_base::out | std::ios_base::app);

        throughputLog << "SimTime"; //Header

        for (uint32_t nodeId = 0; nodeId < NodeContainer::GetGlobal().GetN(); nodeId++)
        {
          for (uint32_t devId = 0; devId < NodeContainer::GetGlobal().Get(nodeId)->GetNDevices(); devId++)
          {
            bool success = Config::ConnectFailSafe("/NodeList/" + std::to_string(nodeId) + "/DeviceList/" + std::to_string(devId) + "/$ns3::WifiNetDevice/Mac/MacRx", MakeCallback(&ReceivePacket));
            if(success)
            {
              std::array<uint32_t, 2> idArray = {nodeId, devId};
              traceIds.insert(std::pair<int, std::array<uint32_t, 2>>(tracesConnected, idArray));
              tracesConnected++;
              throughputLog << ";node-" << nodeId << "_dev-" << devId;
            }
          }
        }
        throughputLog << std::endl;
        rxByteCounter.resize(tracesConnected + 1, 0);
        oldRxByteCounter.resize(tracesConnected + 1, 0);
      }
      if(monitorConfig["positions"].get<bool>())
      {
        positionsLog.open(configSim["path"].get<std::string>() + "/positions.csv",
                          std::ios_base::out | std::ios_base::app);

        positionsLog << "SimTime";
        for (uint32_t i = 0; i <= fgw_id; i++)
          positionsLog << ";n" << i << "x;"
                          << "n" << i << "y;"
                          << "n" << i << "z";

        positionsLog << std::endl;
      }
      if(monitorConfig["distances"].get<bool>())
      {
        distancesLog.open(configSim["path"].get<std::string>() + "/distances.csv",
                              std::ios_base::out | std::ios_base::app);

        distancesLog << "SimTime";
        for (uint32_t i = 0; i < fgw_id; i++)
          distancesLog << ";n" << i << "_n" << fgw_id;

        distancesLog << std::endl;  
      }
    }

    throughputLog << now;
    for (int counter = 0; counter < tracesConnected; counter++)
    {
      std::string thp = Throughputs(rxByteCounter.at(counter), oldRxByteCounter.at(counter), frequency);
      throughputLog << ";" << thp;
      if(std::stod(thp)>0) 
        NS_LOG_INFO("Trace: " << counter << " | Throughput (Mbit/s): " << thp);  
      //consoleLog | Mbit/s only valid if frequency=1
    }
    throughputLog << std::endl;
    
    //NS_LOG_INFO("Positions: " << Positions());
    //NS_LOG_INFO("Distance: " << Distances());

    positionsLog << now << Positions() << std::endl;
    distancesLog << now << Distances() << std::endl;
    
    oldRxByteCounter = rxByteCounter;

    Simulator::Schedule(Seconds (frequency), &Monitor, config, false);
  }

  void SetNodeMovement(Ptr<MobilityModel> mobmodel, Vector velocity)
  {
    Ptr<ConstantVelocityMobilityModel> mob_model = DynamicCast<ConstantVelocityMobilityModel> (mobmodel);
    mob_model->SetVelocity(velocity);
  }

  void
  ReceivePacket (std::string context, Ptr<const Packet> packet)
  {
    uint32_t *result = ParseContextString(context);
    std::array<uint32_t, 2> ids = {result[0], result[1]};

    for(auto i : traceIds)
    {
      if(i.second == ids)
      {
        rxByteCounter[i.first] += packet->GetSize ();
        break;
      }
    }
  }

  void
  ChangeRss (float stepRss, float frequency)
  { 
    rss = rss + stepRss;
    Config::Set ("/NodeList/*/DeviceList/*/$ns3::WifiNetDevice/"
                "Phy/Channel/$ns3::YansWifiChannel/PropagationLossModel/"
                "$ns3::FixedRssLossModel/Rss", DoubleValue(rss));
    NS_LOG_DEBUG("DEBUG: Current RSS value is: " << rss);
    Simulator::Schedule (Seconds (frequency), &ChangeRss, stepRss, frequency);
  }

  void
  CurrentSimulationTime (int frequency)
  {
    //int frequency = 1; //Seconds
    NS_LOG_INFO("INFO: SimTime: " << Simulator::Now ().GetSeconds ());
    Simulator::Schedule (Seconds (frequency), &CurrentSimulationTime, frequency);
  }

  uint32_t* 
  ParseContextString(std::string context) 
  {
    uint32_t* numbers = new uint32_t[2];
    int count = 0;
    std::string number;

    for (char c : context)
    {
      if (std::isdigit(c))
          number += c;
      else if (!number.empty())
      {
          numbers[count++] = std::stoi(number);
          number.clear();
          if (count == 2)
              break; //Only nodelist Id and Applicationlist Id is needed 
      }
    } 
    return numbers;
  }
  json
  configCMD (int argc, char **argv, json config)
  {
    //TODO Clean deprecated parameters
    NS_LOG_INFO("INFO: Configuring CLI...");

    double openGymPort = config["ns3Sim"]["defaultValues"]["openGymPort"].get<double> ();
    double simSeed = config["ns3Sim"]["defaultValues"]["simSeed"].get<double> ();
    double simRun = config["ns3Sim"]["defaultValues"]["simRun"].get<double> ();

    double fixedMCS = config["ns3Sim"]["configSim"]["fixedMCS"].get<double> ();

    std::string trafficProtocol = config["ns3Sim"]["configSim"]["trafficProtocol"].get<std::string> ();
    std::string simType = config["ns3Sim"]["configSim"]["simType"].get<std::string> ();
    std::string raAlg = config["ns3Sim"]["configSim"]["raAlg"].get<std::string> ();
    std::string path = config["ns3Sim"]["configSim"]["path"].get<std::string> ();
    std::string mobModel = config["ns3Sim"]["configSim"]["mobility"]["mobModel"].get<std::string> ();
    bool enableGym = config["ns3Sim"]["configSim"]["enableGym"].get<bool> ();

    CommandLine cmd; // EVERY PARAMETER CAN BE OVERWRITTEN BY PASSING IT AS ARGUMENT
    cmd.AddValue ("openGymPort", "Port number for OpenGym env. Default: 5555", openGymPort);
    cmd.AddValue ("simSeed", "Seed for random generator. Default: 1", simSeed);
    cmd.AddValue ("simRun", "Run for random generator. Default: 1", simRun);
    cmd.AddValue ("fixedMCS", "0 to 7", fixedMCS);
    cmd.AddValue ("trafficProtocol", "tcp for TCP, udp for UDP", trafficProtocol);
    cmd.AddValue ("simType", "eval for Evaluation and train for Training", simType);
    cmd.AddValue ("raAlg", "dara, min, id, fixed", raAlg);
    cmd.AddValue ("path", "File path to save the logs", path); // null in .json
    cmd.AddValue ("mobModel", "random, moveaway, waypoint, rwaypoint, const", mobModel);
    cmd.AddValue ("enableGym", "Bool that enables ns3gym", enableGym); //default false... but if sim starts from agent.py it is true.
    cmd.Parse (argc, argv);

    config["ns3Sim"]["defaultValues"]["openGymPort"] = openGymPort;
    config["ns3Sim"]["defaultValues"]["simSeed"] = simSeed;
    config["ns3Sim"]["defaultValues"]["simRun"] = simRun;
    config["ns3Sim"]["configSim"]["fixedMCS"] = fixedMCS;
    config["ns3Sim"]["configSim"]["trafficProtocol"] = trafficProtocol;
    config["ns3Sim"]["configSim"]["simType"] = simType;
    config["ns3Sim"]["configSim"]["raAlg"] = raAlg;
    config["ns3Sim"]["configSim"]["path"] = path;
    config["ns3Sim"]["configSim"]["mobility"]["mobModel"] = mobModel;
    config["ns3Sim"]["configSim"]["enableGym"] = enableGym;

    NS_LOG_INFO("INFO: Configuring CLI... Ok!");
    return config;
  }

  json 
  SetupJsonConfig()
  {
    json jsonConfig;
    std::ifstream i;
    i.open ("scratch/RateRL/config/config.json");
    if (i)
        i >> jsonConfig;
    else
      {
        std::cout << "Error: Config file could not be opened! \n";
        exit (1);
      }

    return jsonConfig;
  }

  Vector
  GeometricCenter(std::vector <Vector> positions)
  {
    double sumX=0, sumY=0, sumZ=0;
    int size = positions.size();

    for (Vector pos : positions)
    {
        sumX += pos.x;
        sumY += pos.y;
        sumZ += pos.z;
    }
    return Vector(sumX / size, sumY / size, sumZ / size);
  }

  double
  CalcPathLossComponent(double distance, double ch_frequency)
  {
    // Calculates the path loss component using the Friis transmission equation
    return (20 * log10(distance) + 20*log10(ch_frequency) + 20*log10(4*M_PI/3e8));
  }

  double 
  receivedPower(double path_loss, int tx_power, int tx_gain, int rx_gain)
  {
    // Calculates the received power using the Friis transmission equation
    return (pow(10,(tx_power + tx_gain + rx_gain - path_loss)/10)/1000);
  }

  int
  RoundIntToMultiple(int number, int multiple)
  {
    if(number % multiple >= multiple/2)
      return ((number/multiple) + 1)*multiple;
    else
      return (number/multiple)*multiple;
  }


  double RicianKFactor2NakagamiMParameter(double ricianKFactor_dB)
  {
    //Convert Rician K-factor from dB to linear
    double ricianKFactor = pow(10, ricianKFactor_dB / 10);
    return ((ricianKFactor + 1)*(ricianKFactor + 1)) / (2.0 * ricianKFactor + 1);
  }

  Vector getNodePosition(Ptr<Node> node)
  {
    Ptr<MobilityModel> mobility = node->GetObject<MobilityModel>();
    return mobility->GetPosition();
  }

  double calculateDistanceBetweenNodes(Ptr<Node> n1, Ptr<Node> n2)
  {
    return CalculateDistance(getNodePosition(n1), getNodePosition(n2));
  }

} // namespace ns3
