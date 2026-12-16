#!/usr/bin/env bash
#SBATCH --job-name=tpm-fill
#SBATCH --nodes=1
#SBATCH --ntasks=6
#SBATCH --cpus-per-task=1
#SBATCH --time=02:00:00
#SBATCH --mem=8G
#SBATCH --export=ALL
#SBATCH --output=slurm-%x-%j.out
#SBATCH --error=slurm-%x-%j.err

set -euo pipefail

if [[ -n "${OPENFOAM_MODULE:-}" ]]; then
    if ! type module >/dev/null 2>&1; then
        echo "The cluster's module command is not available in this job." >&2
        exit 1
    fi
    module load "$OPENFOAM_MODULE"
fi

if [[ -n "${OPENFOAM_BASHRC:-}" ]]; then
    source "$OPENFOAM_BASHRC"
fi

if [[ -z "${WM_PROJECT_DIR:-}" ]]; then
    echo "Load OpenFOAM v2412 with OPENFOAM_MODULE or OPENFOAM_BASHRC." >&2
    exit 1
fi

if [[ -n "${WM_PROJECT_VERSION:-}" \
    && "${WM_PROJECT_VERSION}" != "v2412" \
    && "${WM_PROJECT_VERSION}" != "2412" ]]; then
    echo "Expected OpenFOAM v2412; found ${WM_PROJECT_VERSION}." >&2
    exit 1
fi

if [[ "${SLURM_NTASKS:-0}" -ne 6 ]]; then
    echo "This case requires exactly 6 Slurm tasks." >&2
    exit 1
fi

CASE_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$CASE_DIR"
source "$WM_PROJECT_DIR/bin/tools/RunFunctions"

if [[ -d postProcessing ]]; then
    echo "Archive postProcessing before resubmitting to avoid mixing results." >&2
    exit 1
fi

runApplication foamListTimes -rm
restore0Dir
runApplication blockMesh
runApplication checkMesh -allGeometry -allTopology
runApplication setFields
runApplication decomposePar -force

solver="$(getApplication)"
srun --ntasks="$SLURM_NTASKS" "$solver" -parallel 2>&1 \
    | tee "log.${solver}.parallel"

runApplication reconstructPar
