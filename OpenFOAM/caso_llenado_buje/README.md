# Caso base de llenado del buje

Caso transitorio Euler–Euler tridimensional para OpenFOAM v2412 con `twoPhaseEulerFoam` y teoría cinética granular. La geometría cubre el anillo completo de 360° con bloques hexaédricos; ya no usa una cuña ni condiciones `wedge`. Es un modelo continuo de dos fases, **no DEM ni CFD–DEM**.

## Geometría y alimentación

- Cavidad de polvo suelto: \(D_{ext}=30.55\) mm, \(D_{int}=18.33\) mm, \(H_{cav}=43.263\) mm.
- Malla 3D: 10 celdas radiales × 128 circunferenciales × 78 axiales (99,840 celdas), generada con 32 bloques angulares de 4 celdas cada uno.
- Densidad verdadera de partículas: 7850 kg/m³; fracción volumétrica de entrada: 0.40, coherente con \(3.14/7.85\).
- Diámetro medio supuesto: 112.5 µm (punto medio del rango exploratorio 75–150 µm).
- Caudal de alimentación objetivo: 0.05311 kg/s, calculado como 63.73 g en 1.2 s.
- Velocidad uniforme de entrada: 0.03605 m/s. La boca superior también permite la ventilación de aire.
- La cavidad inicia vacía de partículas; la gravedad actúa en dirección \(-z\).

El tamaño de celda es aproximadamente 0.61 mm radial, 0.55 mm axial y 0.45–0.75 mm circunferencial, alrededor de 4–7 veces el diámetro de partícula supuesto. La malla completa permite variaciones azimutales, pero una alimentación y geometría perfectamente uniformes no imponen una perturbación azimutal. La resolución no valida por sí sola el modelo continuo Euler–Euler; comprobar sensibilidad de malla y cierres antes de interpretar cuantitativamente el resultado.

La apertura y caudal uniformes son una condición inicial simplificada: no se modelan el desplazamiento de la zapata, su plenum ni la distribución espacial de descarga. El llenado y la velocidad resultantes son preliminares y deben compararse con medición o un modelo de zapata validado.

## Cierres y supuestos que requieren sensibilidad

Se usan arrastre Gidaspow, restitución partícula-partícula 0.8 y empaquetamiento máximo 0.62, siguiendo el modelo Euleriano granular disponible en OpenFOAM. Como no se entregan restitución ni ángulo de fricción interna, los valores del tutorial se conservan como hipótesis iniciales. Las paredes de partículas se modelan sin deslizamiento; el coeficiente pared-polvo \(\mu=0.12\) del enunciado no se traduce directamente a un parámetro compatible con este solver. La influencia de pared debe calibrarse o someterse a sensibilidad antes de aceptar el resultado. El caso no contiene porosidad, cohesión ni distribución granulométrica.

El parámetro \(K\) de Heckel no interviene en esta simulación de llenado; solo se utiliza en el cálculo posterior de compactación.

## Ejecutar

Desde esta carpeta:

```bash
./Allrun
```

El script carga OpenFOAM v2412 si no está inicializado, restaura `0.orig`, genera la malla, ejecuta `checkMesh`, inicializa las fases y lanza `twoPhaseEulerFoam`. Las salidas se escriben cada 0.1 s, incluyendo los tiempos solicitados de 0.5, 0.8 y 1.2 s. Revisa `log.checkMesh` y `log.twoPhaseEulerFoam`; no se considera un resultado válido si el solver termina con error o fracciones de fase no físicas.

`Allrun` ejecuta el solver en serie para pruebas locales. Para el clúster se
preparó `run_fill.slurm`, que lanza el caso con seis tareas.

## Ejecución en Slurm (6 tareas)

`run_fill.slurm` usa `system/decomposeParDict` con seis subdominios, limpia
resultados anteriores, restaura `0.orig`, genera y revisa la malla, inicializa
las fases, ejecuta `twoPhaseEulerFoam` con `srun` y reconstruye los campos.
El nombre del módulo depende del clúster; cárgalo antes de enviar el trabajo o
define `OPENFOAM_MODULE`/`OPENFOAM_BASHRC` al ejecutar `sbatch`:

```bash
cd OpenFOAM/caso_llenado_buje
OPENFOAM_MODULE=openfoam/v2412 sbatch run_fill.slurm
```

Sustituye `openfoam/v2412` por el nombre real del módulo. También puedes
exportar `OPENFOAM_BASHRC` con la ruta al `etc/bashrc` de v2412. Ajusta el
límite de tiempo/memoria del encabezado `#SBATCH` a las políticas del clúster.
El control de escritura conserva como máximo ocho tiempos de campo; se
mantienen los resultados de 0.5, 0.8 y 1.2 s.

El function object `particleMass` escribe una serie temporal de masa integrada
(`volIntegrate(alpha.particles) * 7850`, en kg). `fillProfileProbes` escribe
`alpha.particles` y `U.particles` en cinco alturas de la cavidad cada 0.01 s.
Usa esos datos para curvas temporales y los campos reconstruidos para mapas de
fracción de sólidos y velocidad en ParaView.
El script se detiene si ya existe `postProcessing`, para no mezclar curvas de
distintas ejecuciones; archiva esa carpeta antes de volver a enviar el trabajo.

Para inspeccionar geometría y campos en ParaView, abre el caso con `paraFoam -case .` desde esta carpeta. Visualiza `alpha.particles` para el frente/llenado y `U.particles` para la velocidad.

## Alcance

La nueva malla 3D está configurada, pero todavía no se ha generado ni validado con `blockMesh`/`checkMesh` ni se ha ejecutado el solver. La primera verificación en el clúster es que la masa integrada en el anillo completo se aproxime a 63.73 g en 1.2 s, sin divergencia ni fracciones de fase no físicas; después deben hacerse independencia de malla y sensibilidad a los cierres granulares. El caso no valida por sí solo el tiempo real de llenado de la zapata.
