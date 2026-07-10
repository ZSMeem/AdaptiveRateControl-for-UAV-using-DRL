#!/bin/bash
# run.sh — wrapper around start_script.py that saves ALL terminal output
# (Python agent + ns-3 simulation lines) to simulation.log in the result folder.
#
# Usage:  ./run.sh [same args as start_script.py]
# Example: ./run.sh --simType eval --raAlg drl
#          ./run.sh --simType train --raAlg drl --nTrainEps 200

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Activate the raterl conda environment if not already active
if [[ "$CONDA_DEFAULT_ENV" != "raterl" ]]; then
    CONDA_BASE=$(conda info --base 2>/dev/null) || { echo "ERROR: conda not found."; exit 1; }
    source "$CONDA_BASE/etc/profile.d/conda.sh"
    conda activate raterl
fi

# Determine folder prefix from --simType argument (default: train)
SIMTYPE="train"
for arg in "$@"; do
    [[ "$arg" == "eval" || "$arg" == "--simType=eval" ]] && SIMTYPE="eval"
done
[[ "$SIMTYPE" == "eval" ]] && PREFIX="e" || PREFIX="t"

# Pre-create the result folder so we can tee directly into it
DIR_NAME="${PREFIX}$(date +%Y%m%d%H%M%S)"
RESULT_DIR="results/$DIR_NAME"
mkdir -p "$RESULT_DIR"
LOG_FILE="$RESULT_DIR/simulation.log"

echo "Result folder: $RESULT_DIR"
echo "Log file:      $LOG_FILE"
echo ""

# Run simulation — tee writes every line to terminal AND simulation.log simultaneously
python start_script.py "$@" --dir "$DIR_NAME" 2>&1 | tee "$LOG_FILE"

echo ""
echo "Done. Full log saved to: $LOG_FILE"
