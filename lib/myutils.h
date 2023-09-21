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

#include "json.hpp"
#include <ns3/core-module.h>
#include <ns3/network-module.h>
#include <ns3/mobility-module.h>

namespace ns3
{

using json = nlohmann::json;

/**
 * @brief Monitors metrics, including link throughput, node positions and distance to fgw throughout the simulation period.
 * @param config - JSON config file.
 * @param firstTime - Boolean that is used to create/open files and writes headers.
 */
void Monitor(json config, bool firstTime);

/**
 * @brief Configures a Node movement with fixed velocity
 * @param mobmodel the mobility model of the node you want to configure.
 * @param velocity the velocity vector you want to configure the node with.
 */
void SetNodeMovement(Ptr<MobilityModel> mobmodel, Vector velocity);

/**
 * @brief Increments the total number of received bytes per link.
 * @param packet The received packet
 */
void ReceivePacket(std::string context, Ptr<const Packet> packet);

/**
 * @brief Decreases SNR of all nodes throughout the simulation time.
 * @param frequency - time in seconds to recursively call this function.
 * @param  stepRss - how much rss increases/decreases, in dB.
 */
void ChangeRss(float stepRss, float frequency);

/**
 * @brief Prints the current simulation time to the command line, if INFO Log Level is configured. 
 * @param frequency - time in seconds to recursively call this function. 
 */
void CurrentSimulationTime(int frequency);

/**
 * @brief Parses the context string and outputs the first two numbers found. 
 * @param context - The string to parse.
 * @return the 2 found numbers 
 */
uint32_t* ParseContextString(std::string context);

/**
 * @brief Configures the command line interface based on the values in a JSON file
 * 
 * @param argc Number of arguments
 * @param argv Argument values
 * @param config the json object  that contains the initial config values
 * @return the json object that contains the updated config values
 */
json configCMD(int argc, char **argv, json config);

/**
 * @brief Opens and returns the json object of the /raterl/config/config.json file.
 * @return the json object.
 */
json SetupJsonConfig();

/**
 * @brief Calculates the geometric center of an array of 3d positions
 * @param positions the array of 3d positions.
 * @return the geometric center.
*/
Vector GeometricCenter(std::vector<Vector> positions);

/**
 * @brief Calculates the path loss component of a signal based on its distance and channel frequency.
 * @param distance The distance between the transmitter and receiver, measured in meters (m).
 * @param ch_frequency The frequency of the signal, measured in Hertz (Hz).
 * @return The path loss component of the signal, measured in decibels (dB).
 */
double CalcPathLossComponent(double distance, double ch_frequency);

/**
 *
 * @brief Calculates the received power of a signal based on its path loss, transmission power, and antenna gains.
 * @param path_loss The path loss of the signal, measured in decibels (dB).
 * @param tx_power The transmission power of the signal, measured in decibels-milliwatts (dBm).
 * @param tx_gain The gain of the transmitting antenna, measured in decibels (dB).
 * @param rx_gain The gain of the receiving antenna, measured in decibels (dB).
 * @return The received power of the signal, measured in watts (W).
 */
double receivedPower(double path_loss, int tx_power, int tx_gain, int rx_gain);

/**
 * @brief Rounds an integer value to the nearest multiple of a given integer value.
 * @param number The integer value to be rounded.
 * @param multiple The integer value to which number should be rounded to a multiple of.
 * @return The rounded integer value.
 */
int RoundIntToMultiple(int number, int multiple);

double RicianKFactor2NakagamiMParameter(double ricianKFactor_dB);
double calculateDistanceBetweenNodes(Ptr<Node> n1, Ptr<Node> n2);
Vector getNodePosition(Ptr<Node> node);

} // namespace ns3