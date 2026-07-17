#!/bin/bash
# run_baseline.sh — Run MIN (Minstrel HT) or ID (Ideal) baseline for N episodes.
#
# Each invocation of the ns-3 simulation appends one episode to the throughput.csv
# in the result folder, producing the same multi-episode CSV format as DARA training.
#
# Usage:
#   ./run_baseline.sh <alg> [n_episodes] [start_seed]
#
# Examples:
#   ./run_baseline.sh min          # 100 episodes, seeds 1-100
#   ./run_baseline.sh id 100 1     # same, explicit
#   ./run_baseline.sh min 50 101   # 50 more episodes starting from seed 101

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# ── argument defaults ──────────────────────────────────────────────────────────
ALG=${1:-min}
N_EPISODES=${2:-1}
START_SEED=${3:-1}
MOB_MODEL=${4:-random}

if [[ "$ALG" != "min" && "$ALG" != "id" ]]; then
    echo "ERROR: <alg> must be 'min' or 'id'. Got: $ALG"
    exit 1
fi

if [[ "$MOB_MODEL" != "random" && "$MOB_MODEL" != "moveaway" ]]; then
    echo "ERROR: <mobModel> must be 'random' or 'moveaway'. Got: $MOB_MODEL"
    exit 1
fi

# ── conda environment ──────────────────────────────────────────────────────────
if [[ "$CONDA_DEFAULT_ENV" != "raterl" ]]; then
    CONDA_BASE=$(conda info --base 2>/dev/null) || { echo "ERROR: conda not found."; exit 1; }
    source "$CONDA_BASE/etc/profile.d/conda.sh"
    conda activate raterl
fi

# ── result directory ───────────────────────────────────────────────────────────
DIR_NAME="DARA_Reproduction/eval_${ALG}_${MOB_MODEL}"
RESULT_DIR="results/$DIR_NAME"
LOG_FILE="$RESULT_DIR/run_baseline.log"

mkdir -p "$RESULT_DIR"
cp config/config.json "$RESULT_DIR/"

echo "Algorithm  : $ALG"
echo "Mobility   : $MOB_MODEL"
echo "Episodes   : $N_EPISODES  (seeds $START_SEED to $((START_SEED + N_EPISODES - 1)))"
echo "Result dir : $RESULT_DIR"
echo ""

END_SEED=$((START_SEED + N_EPISODES - 1))

for SEED in $(seq $START_SEED $END_SEED); do
    EP=$((SEED - START_SEED + 1))
    echo "[$EP/$N_EPISODES] seed=$SEED ..."
    python start_script.py \
        --start sim \
        --raAlg "$ALG" \
        --simType train \
        --simSeed "$SEED" \
        --mobModel "$MOB_MODEL" \
        --dir "$DIR_NAME" \
        2>&1 | grep -v "^$" | tail -3
done 2>&1 | tee -a "$LOG_FILE"

echo ""
echo "Done. Results saved to: $RESULT_DIR"
