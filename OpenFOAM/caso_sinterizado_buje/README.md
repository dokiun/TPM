# Calentamiento transitorio del buje en OpenFOAM

Caso de conducción transitoria en un compacto anular, usando `laplacianFoam`
de OpenFOAM v2412. El dominio es sólido; no se resuelve el flujo de gas del
horno. La transferencia del horno se impone con convección y radiación en las
cuatro superficies expuestas.

## Malla y geometría

`createMesh.py` adapta la topología de `caso_llenado_buje/system/blockMeshDict`
sin modificar el caso de llenado. Conserva el anillo completo de 360 grados,
escala los radios a las dimensiones verdes obtenidas de las cotas sinterizadas
y reduce la altura de la cavidad de polvo a la altura verde de la pieza:

- Radio exterior: 15.27495 mm.
- Radio interior: 9.16497 mm.
- Altura: 20.36660 mm.
- Malla: 10 × 128 × 40 = 51 200 celdas.

Las caras superior, inferior, interior y exterior se consideran expuestas al
horno. Si la pieza está apoyada sobre una bandeja, la condición de la cara de
apoyo deberá cambiarse.

## Modelo térmico base

- Temperatura inicial: 298.15 K (25 °C).
- Temperatura del horno: 1393.15 K (1120 °C), aplicada como salto ideal al
inicio del cálculo.
- Densidad relativa uniforme: `D = 0.85`.
- `rho = 7850*D = 6672.5 kg/m3`.
- `cp = 480 J/(kg K)`.
- `k = 45*D^2 = 32.5125 W/(m K)`.
- Difusividad para `laplacianFoam`: `alpha = k/(rho*cp) =
  1.0151273885e-5 m2/s`.
- Convección: `h = 25 W/(m2 K)`.
- Radiación: emisividad `0.65` y campo de irradiación del horno
  `qr = sigma*T_horno^4 = 213600.9863 W/m2`.

El caso mantiene constante `D`; no simula densificación, contracción durante el
ciclo ni cinética metalúrgica. `qr` se carga como campo de radiación incidente
mediante el function object `readFields`; `externalWallHeatFluxTemperature`
combina ese campo con la emisividad y la condición convectiva.

## Ejecución

Desde esta carpeta en Linux con OpenFOAM v2412:

```bash
bash ./Allrun
```

El cálculo va de 0 a 600 s con paso temporal de 0.1 s y guarda campos cada
75 s, conservando como máximo ocho tiempos de campo repartidos por el
transitorio. Las funciones de postproceso dejan series temporales en
`postProcessing/`: mínimos y máximos del volumen (`temperatureExtrema`),
promedio volumétrico (`temperatureAverage`), temperatura en cinco puntos
interiores (`temperatureProbes`) y promedio, mínimo y máximo de cada
superficie. Los tres primeros probes recorren el espesor radial cerca de la
altura media; los otros dos están cerca de las caras inferior y superior. Así
se puede determinar el criterio de homogeneización y graficar las curvas sin
guardar todos los campos del cálculo. Los campos conservados se pueden abrir
con `paraFoam -case .`.

## Ejecución en Slurm (6 tareas)

`run_sinterizado.slurm` genera y revisa la malla, la descompone en seis
subdominios, corre `laplacianFoam` con `srun` y reconstruye los campos. El
módulo debe ser el de OpenFOAM v2412 instalado en el clúster:

```bash
cd OpenFOAM/caso_sinterizado_buje
OPENFOAM_MODULE=openfoam/v2412 sbatch run_sinterizado.slurm
```

Sustituye el nombre de módulo de ejemplo por el real, o define
`OPENFOAM_BASHRC` con la ruta al `etc/bashrc` de v2412. Ajusta tiempo y memoria
de `#SBATCH` a las políticas del clúster. La curva de extremos se escribe a
intervalos de 1 s; para obtener la diferencia global se comparan los extremos
del volumen con los mínimos/máximos de las cuatro superficies.
El job se detiene si ya existe `postProcessing`; archiva esa carpeta antes de
repetir el cálculo para mantener separadas las series de cada ejecución.

Como el entorno de desarrollo actual no tiene OpenFOAM, aún falta ejecutar
`blockMesh`, `checkMesh` y `laplacianFoam` bajo v2412. En la primera ejecución
hay que confirmar que `readFields` registra `qr` antes de evaluar las
condiciones de contorno y que la irradiación produce flujo entrante. Después
se debe revisar el balance de energía y repetir con paso temporal y malla
refinados.

El criterio reportado para el tiempo de homogeneización debe ser conjunto:
`Tmin >= 1388.15 K` (1115 °C) y `Tmax - Tmin < 5 K`. No usar solamente la
diferencia de temperatura, pues al inicio el sólido está uniforme a 25 °C.
