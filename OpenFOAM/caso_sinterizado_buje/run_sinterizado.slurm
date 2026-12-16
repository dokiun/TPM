#!/usr/bin/env bash
#SBATCH --job-name=tpm-sinter
#SBATCH --partition=hpc-long
#SBATCH --nodes=1
#SBATCH --ntasks=6
#SBATCH --cpus-per-task=1
#SBATCH --time=02:00:00
#SBATCH --mem=8G
#SBATCH --export=ALL
#SBATCH --output=slurm-%x-%j.out
#SBATCH --error=slurm-%x-%j.err

set -eo pipefail

cd "${SLURM_SUBMIT_DIR:?Slurm no indicó el directorio de envío}"
if [[ ! -f system/controlDict || ! -f 0/T || ! -f createMesh.py ]]; then
    echo "Envía el trabajo desde el directorio caso_sinterizado_buje." >&2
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
# Conservar los resultados anteriores y mantener los campos iniciales de 0/.
old_times=$(foamListTimes -noZero)
while IFS= read -r time_dir; do
    [[ -n "$time_dir" && -d "$time_dir" ]] && mv -- "$time_dir" "$archive/"
done <<< "$old_times"
shopt -s nullglob
for path in postProcessing VTK processor[0-9]*; do
    [[ -e "$path" ]] && mv -- "$path" "$archive/"
done
shopt -u nullglob

python3 createMesh.py > "logs/createMesh-${SLURM_JOB_ID}.log" 2>&1
python3 create_initial_fields.py
blockMesh > "logs/blockMesh-${SLURM_JOB_ID}.log" 2>&1
checkMesh -allGeometry -allTopology > "logs/checkMesh-${SLURM_JOB_ID}.log" 2>&1
decomposePar -force > "logs/decomposePar-${SLURM_JOB_ID}.log" 2>&1
mpirun -np "$SLURM_NTASKS" laplacianFoam -parallel \
    > "logs/laplacianFoam-${SLURM_JOB_ID}.log" 2>&1
reconstructPar -noZero -fields '(T DT gradTx gradTy gradTz)' > "logs/reconstructPar-${SLURM_JOB_ID}.log" 2>&1
foamToVTK -time ':150' -fields '(T DT gradTx gradTy gradTz)' -no-boundary -no-point-data > "logs/foamToVTK-${SLURM_JOB_ID}.log" 2>&1
python3 compress_vtk.py > "logs/compressVTK-${SLURM_JOB_ID}.log" 2>&1

# Solo borrar los campos temporales después de verificar toda la serie VTK.
python3 - <<'PY'
import json
from pathlib import Path
import shutil
import subprocess

vtk = Path('VTK')
series_files = list(vtk.glob('*.vtm.series'))
if len(series_files) != 1:
    raise SystemExit('No se encontró una única serie VTK; se conservan los campos.')
series = json.loads(series_files[0].read_text())['files']
times = [0.0] + [float(t) for t in subprocess.check_output(['foamListTimes', '-noZero'], universal_newlines=True).split() if float(t) <= 150]
if sorted(times) != list(range(151)) or sorted(item['time'] for item in series) != sorted(times):
    raise SystemExit('La serie VTK está incompleta; se conservan los campos.')
size = sum(p.stat().st_size for p in vtk.rglob('*') if p.is_file())
if size >= 1000000000:
    raise SystemExit('La serie VTK supera 1 GB; se conservan los campos.')
for item in series:
    vtm = vtk / item['name']
    if not vtm.is_file() or not (vtk / vtm.stem / 'internal.vtu').is_file():
        raise SystemExit(f'Falta el volumen VTK de {item["time"]}; se conservan los campos.')
for time_dir in subprocess.check_output(['foamListTimes', '-noZero'], universal_newlines=True).split():
    shutil.rmtree(time_dir)
for processor in Path('.').glob('processor[0-9]*'):
    if processor.is_dir() and processor.name[9:].isdigit():
        shutil.rmtree(processor)
PY
