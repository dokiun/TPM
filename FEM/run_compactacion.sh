#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."

binary="$(mktemp /tmp/tpm-compactacion-fem.XXXXXX)"
trap 'rm -f "$binary"' EXIT

g++ -std=c++17 -O2 -Wall -Wextra -pedantic \
    FEM/modelo_axisimetrico.cpp -o "$binary"
"$binary"
Rscript FEM/plot_compactacion.R \
    FEM/campo_densidad_polvo.csv \
    FEM/resultados_compactacion.csv \
    FEM/resultados_zuncho.csv \
    img/Compactacion_axisimetrica.png

printf 'Grafica: img/Compactacion_axisimetrica.png\n'
