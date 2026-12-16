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
- Malla: 15 × 192 × 52 = 149 760 celdas.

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
- Radiación: emisividad `0.65` y temperatura ambiente del horno de 1393.15 K.

El caso mantiene constante `D`; no simula densificación, contracción durante el
ciclo ni cinética metalúrgica. `externalWallHeatFluxTemperature` combina la
convección con el intercambio radiativo respecto al horno usando `Ta` y la
emisividad. El archivo `0/qr` existe, pero el campo no está activado en las
condiciones de contorno y no participa en el cálculo actual.

## Ejecución

Desde esta carpeta en Linux con OpenFOAM v2412:

```bash
bash ./Allrun
```

El cálculo va de 0 a 150 s con paso temporal de 0.1 s y guarda campos cada
1 s. Las funciones de postproceso dejan series temporales en
`postProcessing/`: mínimos y máximos del volumen (`temperatureExtrema`),
promedio volumétrico (`temperatureAverage`), temperatura en cinco puntos
interiores (`temperatureProbes`) y promedio, mínimo y máximo de cada
superficie. Los tres primeros probes recorren el espesor radial cerca de la
altura media; los otros dos están cerca de las caras inferior y superior. Así
se puede determinar el criterio de homogeneización y graficar las curvas sin
guardar todos los campos del cálculo. Al finalizar la ejecución en Slurm, el
script convierte el volumen completo entre 0 y 150 s a una serie VTK binaria
comprimida en `VTK/`, con `T`, difusividad `DT` y gradientes `gradTx`,
`gradTy`, `gradTz` como datos por celda. Abre el archivo `.vtm.series` en
ParaView para animar los tiempos; si necesitas interpolación por punto, aplica
el filtro Cell Data to Point Data.
Tras comprobar que la serie está completa, el script elimina los directorios
de tiempo y de procesador de esa ejecución para ahorrar espacio; conserva `0/`.

## Ejecución en Slurm (6 tareas)

`run_sinterizado.slurm` genera y revisa la malla, la descompone en seis
subdominios, corre `laplacianFoam` con `mpirun` y reconstruye la temperatura. El
módulo debe ser el de OpenFOAM v2412 instalado en el clúster:

```bash
cd OpenFOAM/caso_sinterizado_buje
sbatch run_sinterizado.slurm
```

Sustituye el nombre de módulo de ejemplo por el real, o define
`OPENFOAM_BASHRC` con la ruta al `etc/bashrc` de v2412. Ajusta tiempo y memoria
de `#SBATCH` a las políticas del clúster. La curva de extremos se escribe a
intervalos de 1 s; para obtener la diferencia global se comparan los extremos
del volumen con los mínimos/máximos de las cuatro superficies.
El script archiva los resultados anteriores en `logs/anterior-<job_id>` antes
de comenzar la nueva ejecución.

Para validar el modelo se debe revisar el balance de energía y repetir con
paso temporal y malla refinados.

El criterio reportado para el tiempo de homogeneización debe ser conjunto:
`Tmin >= 1388.15 K` (1115 °C) y `Tmax - Tmin < 5 K`. No usar solamente la
diferencia de temperatura, pues al inicio el sólido está uniforme a 25 °C.
