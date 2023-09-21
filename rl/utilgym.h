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

#include "../lib/json.hpp"
#include <ns3/opengym-module.h>
#include <ns3/core-module.h>
#include <ns3/network-module.h>
#include <ns3/wifi-module.h>

namespace ns3
{
using json = nlohmann::json;

/**
 * @brief Apply the received Action in ns-3, depending on Gym Version
 * @param config JSON config file.
 * @param action Action received from the agent and passed by Gym. 
 */
void ApplyAction(json config, Ptr<OpenGymDataContainer> action);


/**
 * @brief Calculates the Distance between node 0 and node 1, assuming a max distance of 1500 meters.
 * @return the normalized distance value.
 */
float CalcDistanceObservation();

/**
 * @brief Calculates the SNR observation from ns-3, depending on Gym Version
 * @param config JSON config file.
 * @param nFrameSuc Number of successfully transmitted frames.
 * @param avgSNR SNR Moving average of the received frames.
 * @return the snr normalized value
 */
float CalcSnrObservation(json config, float nFrameSuc, float avgSNR);

/**
 * @brief Calculates the reward, depending on Gym Version
 * @param config JSON config file.
 * @param nFrameSuc Number of successfully transmitted frames.
 * @param nFrameAtt Number of transmitted frames.
 * @param avgDR Data Rate moving average of the transmitted frames.
 */
float CalculateReward(json config, float nFrameSuc, float nFrameAtt, float avgDR);

/**
 * @brief Checks if episode has ended, with the game over condition, depending on Gym Version
 * @param config JSON config file.
 */
bool CheckGameOver(json config);

/**
 * @brief Defines specific Discrete Action Spaces depending on Gym Version.
 * @param config JSON config file.
 * @return the number of discrete actions
 */
uint32_t DefineDiscreteActionSpace(json config);

/**
 * @brief Asserts specific configurations depending on Gym Version.
 * @param config JSON config file.
 */
void ReqCheck(json config);

} // namespace ns3