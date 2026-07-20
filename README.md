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

### Scripts

| Script | Purpose |
|---|---|
| `run.sh` | Run DARA (train or eval) — requires `--dir` |
| `run_baseline.sh` | Run MIN or ID baseline for N episodes |
| `compare_dara.py` | Generate DARA vs MIN vs ID comparison plots |
| `plot_results.py` | Plot results for a single result folder |

---

### Scenario 1 — Moveaway (reproduces DARA paper Figure 3)

Node moves steadily away from TX (10 m → 1100 m over 100 s).
Compares DARA vs Minstrel HT vs Ideal on throughput-vs-time.

```bash
# 1. Train DARA
./run.sh --simType train --raAlg drl --mobModel moveaway --dir DARA_Reproduction/train_dara_moveaway

# 2. Eval DARA (loads trained checkpoint)
./run.sh --simType eval --raAlg drl --mobModel moveaway --dir DARA_Reproduction/eval_dara_moveaway

# 3. Eval Minstrel HT
./run_baseline.sh min 1 1 moveaway
# saves to: results/DARA_Reproduction/eval_min_moveaway/

# 4. Eval Ideal
./run_baseline.sh id 1 1 moveaway
# saves to: results/DARA_Reproduction/eval_id_moveaway/

# 5. Plot comparison
python3 compare_dara.py \
    --dara     results/DARA_Reproduction/eval_dara_moveaway \
    --min      results/DARA_Reproduction/eval_min_moveaway \
    --id       results/DARA_Reproduction/eval_id_moveaway \
    --scenario moveaway \
    --out      results/DARA_Reproduction/comparison_moveaway.png
```

---

### Scenario 2 — Random channel (reproduces DARA paper Figure 4)

RX node jumps to a random position (0–600 m) every 2 seconds.
Compares DARA vs Minstrel HT vs Ideal on CDF of throughput.

```bash
# 1. Train DARA
./run.sh --simType train --raAlg drl --mobModel random --dir DARA_Reproduction/train_dara_random

# 2. Eval DARA (loads trained checkpoint)
./run.sh --simType eval --raAlg drl --mobModel random --dir DARA_Reproduction/eval_dara_random

# 3. Eval Minstrel HT
./run_baseline.sh min 1 1 random
# saves to: results/DARA_Reproduction/eval_min_random/

# 4. Eval Ideal
./run_baseline.sh id 1 1 random
# saves to: results/DARA_Reproduction/eval_id_random/

# 5. Plot comparison
python3 compare_dara.py \
    --dara     results/DARA_Reproduction/eval_dara_random \
    --min      results/DARA_Reproduction/eval_min_random \
    --id       results/DARA_Reproduction/eval_id_random \
    --scenario random \
    --out      results/DARA_Reproduction/comparison_random.png
```

---

### Command reference

**`run.sh`** — DARA agent (train or eval):
```
./run.sh --simType <train|eval>
         --raAlg   <drl|min|id>
         --mobModel <random|moveaway>
         --dir     <result_folder_name>      ← required
         [--simSeed <int>]
         [--nTrainEps <int>]
```

**`run_baseline.sh`** — MIN or ID baseline:
```
./run_baseline.sh <alg> <n_episodes> <start_seed> <mobModel>

  alg         : min | id
  n_episodes  : number of simulation runs (default: 1)
  start_seed  : random seed for first run (default: 1)
  mobModel    : random | moveaway (default: random)

Result folder: results/DARA_Reproduction/eval_<alg>_<mobModel>/
```

**`compare_dara.py`** — comparison plots:
```
python3 compare_dara.py \
    --dara <path>   # DARA eval folder
    --min  <path>   # Minstrel HT eval folder
    --id   <path>   # Ideal eval folder
    --out  <path>   # output PNG (default: results/DARA_Reproduction/comparison.png)
```

---

### Result folder contents

Each run saves to `results/<dir_name>/`:
```
throughput.csv    — per-second throughput for each node
positions.csv     — node positions over time
distances.csv     — inter-node distance over time
logSteps.csv      — agent action, observation, reward at each step (eval only)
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
