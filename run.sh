#!/bin/bash
# run.sh — wrapper around start_script.py that saves ALL terminal output
# (Python agent + ns-3 simulation lines) to simulation.log in the result folder.
#
# Usage:  ./run.sh [same args as start_script.py]
# Example: ./run.sh --simType train --raAlg drl --mobModel moveaway --dir DARA_Reproduction/train_dara_moveaway
#          ./run.sh --simType eval  --raAlg drl --mobModel random    --dir DARA_Reproduction/eval_dara_random

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Activate the raterl conda environment if not already active
if [[ "$CONDA_DEFAULT_ENV" != "raterl" ]]; then
    CONDA_BASE=$(conda info --base 2>/dev/null) || { echo "ERROR: conda not found."; exit 1; }
    source "$CONDA_BASE/etc/profile.d/conda.sh"
    conda activate raterl
fi

# ── parse --dir from arguments ─────────────────────────────────────────────────
DIR_NAME=""
args=("$@")
i=0
while [[ $i -lt ${#args[@]} ]]; do
    if [[ "${args[$i]}" == "--dir" ]]; then
        DIR_NAME="${args[$((i+1))]}"
        break
    fi
    i=$((i+1))
done

if [[ -z "$DIR_NAME" ]]; then
    echo "ERROR: --dir <folder_name> is required."
    echo "Example: ./run.sh --simType train --raAlg drl --mobModel moveaway --dir DARA_Reproduction/train_dara_moveaway"
    exit 1
fi

RESULT_DIR="results/$DIR_NAME"
mkdir -p "$RESULT_DIR"
LOG_FILE="$RESULT_DIR/simulation.log"

echo "Result folder: $RESULT_DIR"
echo "Log file:      $LOG_FILE"
echo ""

# Run simulation — tee writes every line to terminal AND simulation.log simultaneously
python start_script.py "$@" 2>&1 | tee "$LOG_FILE"

echo ""
echo "Done. Full log saved to: $LOG_FILE"