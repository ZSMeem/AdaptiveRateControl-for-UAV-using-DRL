# RateRL Framework Project

This project repository holds the source code developed for RateRL, using the [network simulator 3 (ns-3)](https://www.nsnam.org), [ns3-gym](https://github.com/tkn-tub/ns3-gym), [json](https://github.com/nlohmann/json) and [TF-Agents](https://www.tensorflow.org/agents/) 3rd party libraries. RateRL objective is to assist the researchers during the implementation and validation phases of RL-based RA algorithms in a standardised manner, to facilitate the comparison between algorithms for future solutions.

Copyright (C) 2023, INESC TEC. This project is licensed under the terms of the *[GNU General Public Licence (GPL) v3.0](LICENSE)*

## Authors

This project is authored by:

* Ruben Queiros, Luis Ferreira, Helder Fontes, Rui Campos [INESC TEC, Portugal]

## RateRL Setup

The instructions to set-up and run this framework are explained below.

### [Installing RateRL](install/installation.md) 

### Running RateRL

To run RateRL with the default [configuration](config/config.json), run the following command:
```
$ python start_script.py 
```
Override [configuration](config/config.json) examples: 
```shell
python start_script.py --simType train 
python start_script.py --raAlg dara  
```
Specify **simulation results** directory name: 
```shell
python start_script.py --dir example_name 
```

If you want to tweak the simulation, changing the **Rate Adaptation Algorithm** configured, as well as the **Simulation Random Seed**, consider the following Command Line Arguments: 

## Cite this project.

If you would like to use this code, please cite it as follows:

* TODO Update with ArXiv
