# -*- coding: utf-8 -*-
'''
Copyright (C) 2023, INESC TEC
This file is part of RateRL https://gitlab.inesctec.pt/pub/ctm-win/raterl.

RateRL is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

RateRL is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with RateRL.  If not, see <http://www.gnu.org/licenses/>.
'''

__header__ = r'''
    ____        __       ____  __       
   / __ \____ _/ /____  / __ \/ /       
  / /_/ / __ `/ __/ _ \/ /_/ / /        
 / _, _/ /_/ / /_/  __/ _, _/ /___      
/_/ |_|\__,_/\__/\___/_/ |_/_____/      
V1.0    Copyright (C) 2023, INESC TEC                                    
                                
''' # patorjk.com/software/taag  (font=Slant)


import logging
import os
import argparse
import subprocess
import sys
import coloredlogs
import json
import jsonschema

from rl.agent import init

print(f"\n {__header__}\n Starting...\n")

src_dir = os.path.abspath(os.path.dirname(__file__))

def argument_parser(json_configs):
    """
    Parses the parameters from `json_configs`. Additionally parameters can be added
    following the same logic.

    :param json_configs: A dictionary of configuration parameters read from a JSON file.
    :type json_configs: dict

    :return: An `argparse` namespace object with the parsed parameters.
    :rtype: argparse.Namespace

    :raises: argparse.ArgumentError, if any of the parameters are invalid.
    """
    logging.info("Parsing the arguments...")
    sim_defaults = json_configs['ns3Sim']['defaultValues']
    sim_configs = json_configs['ns3Sim']['configSim']
    hyperparameters = json_configs['Agent']['hyperParameters']
    numTrainEpisodes = hyperparameters['numTrainEpisodes']
    batchSize = hyperparameters['batchSize']
    learningRate = hyperparameters['learningRate']
    discount = hyperparameters['discount']
    decaySteps = hyperparameters['epsilon']['decaySteps']
    finalValue = hyperparameters['epsilon']['finalValue']
    fullyConnectedLayer = hyperparameters['fullyConnectedLayer']

    parser = argparse.ArgumentParser(
        description='Agent Arguments')  # Command Line Interface
    parser.add_argument('--simType', dest='simType',
                        type=str, default=sim_configs['simType'])
    parser.add_argument('--raAlg', dest='raAlg', type=str,
                        default=sim_configs['raAlg'])
    parser.add_argument('--trafficProtocol', dest='trafficProtocol', type=str,
                        default=sim_configs['trafficProtocol'])
    parser.add_argument('--port', dest='port', type=int,
                        default=sim_defaults['openGymPort'])
    parser.add_argument('--simSeed', dest='simSeed', type=int,
                        default=sim_defaults['simSeed'])
    parser.add_argument('--mcs', dest='mcs', type=int,
                        default=sim_configs['fixedMCS'])
    parser.add_argument('--dir', dest='dir', type=str, default="")
    parser.add_argument('--propagationLoss', dest='propagationLoss', type=str, 
                        default=sim_configs['propagationLoss'])
    parser.add_argument('--nTrainEps', dest='numTrainEpisodes', type=int,
                        default=numTrainEpisodes)
    parser.add_argument('--batchSize', dest='batchSize', type=int,
                        default=batchSize)
    parser.add_argument('--lRate', dest='learningRate', type=float,
                        default=learningRate)
    parser.add_argument('--discount', dest='discount', type=float,
                        default=discount)
    parser.add_argument('--decaySteps', dest='decaySteps', type=int,
                        default=decaySteps)
    parser.add_argument('--epsFinalValue', dest='finalValue', type=float,
                        default=finalValue)
    parser.add_argument('--epsStartValue', dest='epsStartValue', type=float,
                        default=1)
    parser.add_argument('--layers', dest='fullyConnectedLayer', type=str,
                        default=fullyConnectedLayer)
    parser.add_argument('--start', dest='start', type=str,
                        default=json_configs['StartScript']['start'],
                        help='sim: run ns-3 only (for MIN/ID baselines); agent: run DRL agent (default)')
    parser.add_argument('--mobModel', dest='mobModel', type=str,
                        default=sim_configs['mobility']['mobModel'],
                        help='mobility model: random (default) or moveaway')

    argparse.ArgumentParser()
    args = parser.parse_args()

    json_configs['Agent']['hyperParameters']['numTrainEpisodes'] = args.numTrainEpisodes
    json_configs['Agent']['hyperParameters']['learningRate'] = args.learningRate
    json_configs['Agent']['hyperParameters']['discount'] = args.discount
    json_configs['Agent']['hyperParameters']['epsilon']['decaySteps'] = args.decaySteps
    json_configs['Agent']['hyperParameters']['epsilon']['finalValue'] = args.finalValue
    json_configs['Agent']['hyperParameters']['fullyConnectedLayer'] = args.fullyConnectedLayer
    json_configs['Agent']['hyperParameters']['batchSize'] = args.batchSize


    logging.info("Parsing the arguments... Ok!")
    return args, json_configs

def find_ns3(cwd):
    '''
    Finds the ns3 path and returns it.
    '''
    logging.debug("Starting working directory: %s", cwd)
    found = False
    curr_dir=cwd
    ns3_path=cwd
    while not found:
        for fname in os.listdir(curr_dir):
            if fname == "ns3":
                found = True
                ns3_path = os.path.join(curr_dir, fname)

            if fname == "ns-3-dev":
                found = True
                ns3_path = os.path.join(curr_dir, fname, "ns3")

        curr_dir= os.path.dirname(curr_dir)

        if str(curr_dir) == "/": #root
            logging.error("ns3 file not found. Exiting...")
            sys.exit()
    return ns3_path 

def sim_start(fwdir, sim_file, sim_args=None):
    """
    Run the ns3 simulation file, without agent.

    Args:
        sim_args (dict, optional): Dictionary of arguments to pass to 
                                the simulation script. Defaults to None.
        fwdir (str): Directory where the simulation script is located.

    Returns:
        None

    Example:
        >>> sim_args = {"--simType": "train", "--raAlg": "id"}
        >>> sim_start("/path/to/ns3/script", sim_args)
    """
    logging.info("Starting Simulation without agent.")
    sim_script_name = os.path.basename(fwdir)
    the_ns3_path = find_ns3(fwdir)
    
    base_ns3_dir = os.path.dirname(the_ns3_path)

    os.chdir(base_ns3_dir)

    ns3_string = the_ns3_path + ' run "' + sim_script_name + '/' + sim_file

    for key, value in sim_args.items():
        ns3_string += " --" + str(key) + "=" + str(value)
    ns3_string +='"'

    logging.info("Start command: %s", ns3_string)
    subprocess.run(ns3_string, shell=True, stdout=None, stderr=None, check=True)

def json_validator(config_path, schema_path):

    with open(config_path, encoding="utf-8") as json_file, \
        open(schema_path, encoding="utf-8") as schema_file:
        json_config = json.load(json_file)
        json_schema = json.load(schema_file)
        logging.info("JSON files open and load... Ok!")

    try:
        jsonschema.validate(instance=json_config, schema=json_schema)
        logging.info("JSON validation ... Ok!")
    except jsonschema.exceptions.ValidationError as exception_error:
        logging.error('%s \n JSON does not follow the schema specification.', exception_error.args)
        sys.exit()
    except jsonschema.exceptions.SchemaError as exception_error:
        logging.error('%s \n JSON Schema is invalid.', exception_error.args)
        sys.exit()

    return json_config

def main():
    """
    Main Function

    This function is the main entry point of the program. It starts by validating
    the `config.json` file and reads the simulation parameters. It then sets up
    the logging system and creates the simulation arguments. Finally, it starts
    either the agent or the simulation.

    """
    # Validate the config.json file
    json_configs = json_validator(src_dir + '/config/config.json',
                                src_dir + '/config/schema.json')

    # Set up logging with the debug level and format specified in the config.json file
    coloredlogs.install(level=json_configs['StartScript']['debugLevel'],
                        fmt='%(asctime)s - %(filename)s:'
                        '%(funcName)s:%(lineno)s | '
                        '%(levelname)s | %(message)s')

    # Read the simulation parameters from the command line
    args, json_configs = argument_parser(json_configs)

    # Set up the log file for the simulation
    log_file_path = subprocess.run(["bash", "lib/setuplogfile.sh", str(args.simType),
                                    str(args.dir)], check=True,
                                    stdout=subprocess.PIPE).stdout.decode()

    start = args.start
    # Create the simulation arguments
    #ns3-ai automatically puts the "--". This was the fastest way to get it working
    sim_args = {
            "simSeed" : args.simSeed,
            "raAlg": args.raAlg,
            "simType": args.simType,
            "fixedMCS": args.mcs,
            "mobModel": args.mobModel,
            "path": log_file_path,
    }

    # Create a list with all the configuration information
    config_list = [json_configs, args, sim_args, log_file_path, src_dir]

    if start == "sim":
        sim_start(fwdir=src_dir, sim_file=json_configs["StartScript"]["simFile"], sim_args=sim_args)
    elif start == "agent":
        init(config_list)

    logging.info("Finished! Exiting...")
    sys.exit()

if __name__ == "__main__":
    main()
