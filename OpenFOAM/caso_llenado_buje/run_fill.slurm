#!/usr/bin/env bash
#SBATCH --job-name=tpm-fill
#SBATCH --partition=hpc-long
#SBATCH --nodes=1
#SBATCH --ntasks=6
#SBATCH --cpus-per-task=1
#SBATCH --time=08:00:00
#SBATCH --mem=8G
#SBATCH --export=ALL
#SBATCH --output=slurm-%x-%j.out
#SBATCH --error=slurm-%x-%j.err

set -eo pipefail

cd "${SLURM_SUBMIT_DIR:?Slurm no indicó el directorio de envío}"
if [[ ! -f system/controlDict || ! -d 0.orig ]]; then
    echo "Envía el trabajo desde el directorio caso_llenado_buje." >&2
    exit 1
fi

# El caso fue preparado para OpenFOAM v2412.
if [[ -n "${OPENFOAM_BASHRC:-}" ]]; then
    source "$OPENFOAM_BASHRC" || echo "Aviso: bashrc terminó con advertencias." >&2
elif type module >/dev/null 2>&1; then
    if module is-loaded openfoam/2506; then
        module unload openfoam/2506
    fi
    module load "${OPENFOAM_MODULE:-openfoam/2412}"
    source "$WM_PROJECT_DIR/etc/bashrc" || echo "Aviso: bashrc terminó con advertencias." >&2
elif [[ -z "${WM_PROJECT_DIR:-}" ]]; then
    echo "Carga OpenFOAM v2412 o define OPENFOAM_BASHRC." >&2
    exit 1
fi

if [[ "${WM_PROJECT_VERSION:-}" != v2412 && "${WM_PROJECT_VERSION:-}" != 2412 ]]; then
    echo "Se requiere OpenFOAM v2412; versión encontrada: ${WM_PROJECT_VERSION:-desconocida}." >&2
    exit 1
fi
if [[ "${SLURM_NTASKS:-0}" -ne 6 ]]; then
    echo "system/decomposeParDict requiere 6 tareas de Slurm." >&2
    exit 1
fi

mkdir -p logs
archive="logs/anterior-${SLURM_JOB_ID:?Slurm no indicó el ID del trabajo}"
mkdir -p "$archive"
# Guardar resultados anteriores antes de iniciar desde 0.orig.
old_times=$(foamListTimes -noZero)
while IFS= read -r time_dir; do
    [[ -n "$time_dir" && -d "$time_dir" ]] && mv -- "$time_dir" "$archive/"
done <<< "$old_times"
shopt -s nullglob
for path in 0 postProcessing processor[0-9]*; do
    [[ -e "$path" ]] && mv -- "$path" "$archive/"
done
shopt -u nullglob
cp -a 0.orig 0

blockMesh > "logs/blockMesh-${SLURM_JOB_ID}.log" 2>&1
checkMesh -allGeometry -allTopology > "logs/checkMesh-${SLURM_JOB_ID}.log" 2>&1
setFields > "logs/setFields-${SLURM_JOB_ID}.log" 2>&1
decomposePar -force > "logs/decomposePar-${SLURM_JOB_ID}.log" 2>&1
mpirun -np "$SLURM_NTASKS" twoPhaseEulerFoam -parallel \
    > "logs/twoPhaseEulerFoam-${SLURM_JOB_ID}.log" 2>&1
reconstructPar > "logs/reconstructPar-${SLURM_JOB_ID}.log" 2>&1
