# Adaptive Rate Control for UAV Communication Networks Using Deep Reinforcement Learning

> Research implementation extending [RateRL](https://github.com/INESCTEC/RateRL) with UAV-specific contributions for link rate adaptation in Flying Ad-hoc Networks (FANETs).

---

## Overview

This project proposes a Deep Reinforcement Learning (DRL) based rate adaptation algorithm tailored for UAV communication networks. It builds on the RateRL/DARA framework and addresses limitations of existing algorithms (DARA, TARA) in UAV-specific scenarios.

The agent learns to select the optimal IEEE 802.11n Modulation and Coding Scheme (MCS) to maximize throughput under dynamic UAV channel conditions, using richer state information and a more realistic channel model than prior work.

---

## Research Contributions

| # | Contribution | Description |
|---|---|---|
| 1 | **Multi-dimensional Observation Space** | Extend from 1-D (SNR only) to 4-D: [SNR, packet loss rate, previous MCS, distance] |
| 2 | **Rician Fading Channel** | Replace Friis path loss with Rician fading to model UAV line-of-sight links |
| 3 | **3D UAV Mobility** | Replace ground-based linear motion with 3D random waypoint UAV mobility |
| 4 | **Hyperparameter Tuning** | Larger network, more training episodes, higher discount factor for richer state |

---

## How This Compares to Prior Work

| Paper | Observation | Channel | Mobility |
|---|---|---|---|
| DARA (Queiros et al., 2022) | 1-D SNR | Friis | Ground, random 0–600 m |
| TARA (Queiros et al., 2023) | Trajectory-based | Friis | Ground, linear |
| **This work** | 4-D (SNR, PLR, prev-MCS, distance) | Rician fading | 3D UAV random waypoint |

---

## Built On

- **RateRL** — Queiros et al., INESC TEC. [GitHub](https://github.com/INESCTEC/RateRL) — GPL-3.0
- **ns-3** (v3.38) — Network simulator
- **ns3-gym** — OpenAI Gym interface for ns-3
- **TF-Agents** — DQN implementation (Python)

---

## Installation

Follow the setup guide in [`install/installation.md`](install/installation.md).

**Requirements:**
- ns-3.38 with ns3-gym and ns3-ai contrib modules
- Python 3.8 via conda environment `raterl`
- TensorFlow, TF-Agents, ns3gym, coloredlogs

---

## Usage

All runs use `run.sh`, which saves the full simulation log to the result folder automatically.

**Train the DRL agent:**
```bash
./run.sh --simType train --raAlg drl
```

**Evaluate trained agent:**
```bash
./run.sh --simType eval --raAlg drl
```

**Evaluate baselines (no training needed):**
```bash
./run.sh --simType eval --raAlg min --start sim   # Minstrel-HT
./run.sh --simType eval --raAlg id  --start sim   # Ideal
```

Each run creates a timestamped folder under `results/`:
```
results/t20240101120000/
  throughput.csv    — per-second throughput for each node
  positions.csv     — node positions over time
  distances.csv     — inter-node distance over time
  logSteps.csv      — agent action, observation, reward at each step
  simulation.log    — full terminal output
  config.json       — exact config used for this run
```

---

## Configuration

All parameters are in [`config/config.json`](config/config.json). Key settings:

| Parameter | Config path | Example values |
|---|---|---|
| Mobility model | `ns3Sim.configSim.mobility.mobModel` | `random`, `moveaway`, `const` |
| Channel model | `ns3Sim.configSim.propagationLoss` | `friis`, `rician` |
| Training episodes | `Agent.hyperParameters.numTrainEpisodes` | `100`, `200` |
| Network layers | `Agent.hyperParameters.fullyConnectedLayer` | `"32,32"`, `"64,64,64"` |
| Discount factor | `Agent.hyperParameters.discount` | `0.5`, `0.9` |
| Sim duration | `ns3Sim.defaultValues.simDuration` | `100` (seconds) |

---

## Results

*(To be updated after experiments are complete)*

Plain simulation — random mobility, 0–600 m, Friis channel (DARA baseline reproduction):

| Algorithm | Avg Throughput (Mbit/s) | vs Minstrel-HT |
|---|---|---|
| Ideal | TBD | — |
| DARA (reproduced) | TBD | TBD |
| Minstrel-HT | TBD | baseline |
| **This work** | TBD | TBD |

---

## Citation

If you use this code, please also cite the original RateRL and DARA papers:

```bibtex
@article{queiros2022dara,
  title   = {Wi-Fi Rate Adaptation using a Simple Deep Reinforcement Learning Approach},
  author  = {Queiros, Ruben and Almeida, Eduardo Nuno and Fontes, Helder and Ruela, Jose and Campos, Rui},
  journal = {arXiv preprint arXiv:2202.03997},
  year    = {2022}
}

@article{queiros2023tara,
  title   = {Trajectory-Aware Rate Adaptation for Flying Networks},
  author  = {Queiros, Ruben and Ruela, Jose and Fontes, Helder and Campos, Rui},
  journal = {arXiv preprint arXiv:2307.06905},
  year    = {2023}
}
```

---

## License

GNU General Public License v3.0 — see [LICENSE](LICENSE).

This is required because the base framework (RateRL) is GPL-3.0 licensed.
Original RateRL copyright: Copyright (C) 2023, INESC TEC.
