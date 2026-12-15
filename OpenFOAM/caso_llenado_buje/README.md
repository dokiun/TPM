# Caso base de llenado del buje

Caso transitorio Euler–Euler para OpenFOAM v2412 con `twoPhaseEulerFoam` y teoría cinética granular. La cuña de 2° representa la cavidad anular axisimétrica en coordenadas cilíndricas; es un modelo continuo de dos fases, **no DEM ni CFD–DEM**.

## Geometría y alimentación

- Cavidad de polvo suelto: \(D_{ext}=30.55\) mm, \(D_{int}=18.33\) mm, \(H_{cav}=43.263\) mm.
- Malla base: 8 celdas radiales × 1 celda de cuña × 80 axiales (640 celdas).
- Densidad verdadera de partículas: 7850 kg/m³; fracción volumétrica de entrada: 0.40, coherente con \(3.14/7.85\).
- Diámetro medio supuesto: 112.5 µm (punto medio del rango exploratorio 75–150 µm).
- Caudal de alimentación objetivo: 0.05311 kg/s, calculado como 63.73 g en 1.2 s.
- Velocidad uniforme de entrada: 0.03605 m/s. La boca superior también permite la ventilación de aire.
- La cavidad inicia vacía de partículas; la gravedad actúa en dirección \(-z\).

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

Para inspeccionar geometría y campos en ParaView, abre el caso con `paraFoam -case .` desde esta carpeta. Visualiza `alpha.particles` para el frente/llenado y `U.particles` para la velocidad.

## Alcance

Este caso es una primera corrida reproducible y una base de malla/BCs, no valida por sí sola el tiempo real de llenado de la zapata. La primera verificación es que la masa integrada en la cuña, multiplicada por \(360/2\), se aproxime a la masa objetivo sin que el solver produzca divergencia; después deben hacerse independencia de malla y sensibilidad a los cierres granulares.
