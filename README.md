# Diseño Mecánico y Modelación Multifísica de Herramental para Pulvimetalurgia (PM)

Proyecto de postgrado enfocado en el diseño mecánico integral del herramental (matriz zunchada, punzones y mandril) y la validación multifísica (CFD granular, FEM y transferencia de calor) del proceso de compactación y sinterizado de un **buje cilíndrico autolubricado**.

## 🎯 Objetivo del Proyecto
Diseñar y validar un sistema de conformado pulvimetalúrgico capaz de operar a una cadencia industrial de **12 piezas/minuto** (720 piezas/hora), garantizando:
- Seguridad estructural de la matriz de carburo de tungsteno mediante ajuste por interferencia ($FS \ge 2.0$).
- Llenado completo de la cavidad por gravedad en $\le 1.2\text{ s}$.
- Uniformidad de densidad en verde ($85\%$) y homogeneización térmica durante el sinterizado a $1120\,^\circ\text{C}$.

---

## 📐 Especificaciones de la Pieza (Final Sinterizada)
La geometría cilíndrica permite simplificar algunos análisis a un **modelo 2D axilsimétrico** (el enunciado propone $< 400$ elementos). Esa simplificación no corresponde a los casos OpenFOAM actuales, que son tridimensionales:

| Parámetro | Valor |
| :--- | :--- |
| **Diámetro Exterior ($D_{ext}$)** | $30.00 \pm 0.03\text{ mm}$ |
| **Diámetro Interior ($D_{int}$)** | $18.00 \pm 0.03\text{ mm}$ |
| **Altura Final ($H_f$)** | $20.00 \pm 0.05\text{ mm}$ |
| **Material Base** | Mezcla FC-0208 (Fe + 2% Cu + 0.8% C + 0.75% Estearato de Zn) |
| **Densidad Verde / Sinterizada** | $6.67\text{ g/cm}^3$ ($85\%$) / $7.06\text{ g/cm}^3$ ($90\%$) |
| **Contracción Lineal Estimada** | $\sim 1.8\%$ |

---

## 🧪 Metodología y Alcance

### 1. Cálculos Analíticos
- **Dimensionamiento de cavidad:** Altura de llenado considerando relación de compresión ($\rho_{ap} = 3.14\text{ g/cm}^3$) y contracción por sinterizado.
- **Compactación:** Presión axial mediante la **Ecuación de Heckel** y pérdida por fricción axial con el **Modelo de Janssen 1D**.
- **Diseño Mecánico:** Cálculo de interferencia óptima para el zunchado de la matriz (WC-12%Co + anillo de acero AISI D2).

### 2. Modelación Numérica
- **Flujo y llenado (CFD granular):** El caso OpenFOAM implementado es tridimensional y usa un modelo Euler–Euler granular, no DEM ni CFD–DEM. Debe evaluarse en $t = 0.5\text{ s}, 0.8\text{ s}, 1.2\text{ s}$.
- **Compactación y esfuerzos (FEM 2D axisimétrico):** El entregable ejecutable por terminal está descrito en [FEM/README.md](FEM/README.md). Incluye el campo de densidad estimado con Heckel–Janssen, los mapas de von Mises en matriz WC y zuncho D2 y una interferencia candidata. La densificación del polvo se impone con la ley analítica; no es un material elastoplástico calibrado ni una certificación de herramienta.
- **Transferencia de calor (sinterizado):** El caso OpenFOAM actual resuelve la conducción transitoria en un anillo 3D desde $25\,^\circ\text{C}$ hacia $1120\,^\circ\text{C}$, con convección y radiación en sus superficies. Usa $k(D)=45D^2$ evaluada para una densidad relativa uniforme $D=0.85$; no actualiza la densidad ni las propiedades durante el ciclo.

---

## 🛠️ Software Recomendado

| Etapa | Software Libre | Versión Estudiantil |
| :--- | :--- | :--- |
| **CAD 2D/3D** | FreeCAD / Onshape (Free) | Autodesk Fusion 360 |
| **Llenado (CFD granular / DEM)** | OpenFOAM (`twoPhaseEulerFoam`) / MercuryDPM | Ansys Student (Fluent) |
| **Compactación (FEM)** | Salome-Meca (Code_Aster) / Elmer FEM | Abaqus Student ($\le 1000$ nodos) |
| **Térmico (Sinterizado)** | Elmer FEM / FEBio | Ansys Mechanical / SimScale |

---

## Estado y ejecución de las simulaciones OpenFOAM

Los casos están preparados para OpenFOAM v2412 y Slurm. Cada carpeta contiene
su propio `README.md` con los datos del modelo, supuestos, ejecución y
verificaciones específicas:

- [Caso de llenado](OpenFOAM/caso_llenado_buje/README.md)
- [Caso térmico de sinterizado](OpenFOAM/caso_sinterizado_buje/README.md)

### Caso de llenado granular

Se usa `twoPhaseEulerFoam` en una malla anular completa de 360° con 99 840
celdas. La alimentación se idealiza como uniforme y la cavidad inicia vacía.
El modelo Euler–Euler trata el polvo como una fase continua; no representa
partículas individuales ni el movimiento de la zapata alimentadora. Por tanto,
el caudal, el frente de llenado y la velocidad son resultados preliminares
que requieren comparación con mediciones y sensibilidad de malla/cierres.

El caso escribe campos cada 0.1 s y conserva como máximo ocho tiempos de campo,
incluidos 0.5, 0.8 y 1.2 s. En `postProcessing/` se generan:

- `particleMass`: integral de `alpha.particles` multiplicada por la densidad
  verdadera de partículas, 7850 kg/m³; la serie representa la masa en kg y se
  contrasta con el objetivo de 63.73 g a 1.2 s.
- `fillProfileProbes`: `alpha.particles` y `U.particles` en cinco alturas de la
  cavidad, cada 0.01 s.

Los campos reconstruidos permiten visualizar la fracción de sólidos y la
velocidad en ParaView.

### Caso térmico de sinterizado

Se usa `laplacianFoam` en un anillo 3D de 51 200 celdas, con dimensiones de
compacto verde derivadas de la geometría final. El modelo comienza a 298.15 K,
usa un horno a 1393.15 K, densidad relativa uniforme `D=0.85`, `cp=480
J/(kg K)` y `k=45D²=32.5125 W/(m K)`. Las cuatro superficies (interior,
exterior, superior e inferior) reciben condiciones convectivo-radiativas,
con `h=25 W/(m² K)` y emisividad 0.65. Se supone que todas están expuestas al
horno; si la pieza apoya sobre una bandeja, esa condición debe revisarse.

El transitorio dura 600 s con paso de 0.1 s. Los campos se escriben cada 75 s
y `purgeWrite 8` limita a ocho los tiempos de campo retenidos. Las series de
postproceso se escriben cada 1 s e incluyen:

- mínimos y máximos del campo `T`, promedio volumétrico y temperaturas en
  cinco probes interiores;
- promedio de área, mínimo y máximo de `T` en cada una de las cuatro
  superficies expuestas;
- lectura al inicio del campo de radiación incidente `qr`.

El entregable del proyecto pide reportar el tiempo cuando
`Tmax - Tmin < 5 K`. Para evitar declarar homogeneización a la temperatura
ambiente inicial, el caso también documenta un criterio operativo más
restrictivo: `Tmin >= 1388.15 K` (1115 °C) y `Tmax - Tmin < 5 K`, usando los
extremos del volumen y de las superficies. Debe indicarse en el informe que
el segundo umbral es un criterio adicional adoptado para el análisis.

### Envío al clúster

Los jobs `run_fill.slurm` y `run_sinterizado.slurm` solicitan un nodo, seis
tareas (una CPU por tarea), 8 GB y dos horas por defecto. Los diccionarios
`system/decomposeParDict` usan seis subdominios y `scotch`. Ambos scripts
preparan la malla, ejecutan `checkMesh`, corren el solver con `srun` y
reconstruyen los campos. Ajusta tiempo, memoria y el módulo al clúster real.
Desde la carpeta del caso:

```bash
OPENFOAM_MODULE=openfoam/v2412 sbatch run_fill.slurm
```

Para el caso térmico, usa `run_sinterizado.slurm` en el mismo comando. Cambia
`openfoam/v2412` por el nombre del módulo disponible, o define
`OPENFOAM_BASHRC` con la ruta al `etc/bashrc` de OpenFOAM v2412. Los jobs
fallan si ya existe `postProcessing`, para no mezclar ejecuciones: archiva
esa carpeta antes de volver a enviar. El job térmico conserva sus condiciones
iniciales `0/T` y `0/qr`.

### Validación pendiente y alcance

Se verificaron estáticamente los scripts, la configuración para seis tareas,
el límite de ocho tiempos y las salidas declaradas. Los casos aún no se han
ejecutado con OpenFOAM: en Linux/clúster deben revisarse `blockMesh`,
`checkMesh`, la carga y el signo de `qr`, la convergencia, el balance de
energía y las series generadas. Para aceptar los resultados también faltan
estudios de sensibilidad y contraste con datos físicos. La simulación FEM de
compactación, el diseño/verificación del zunchado, el plano de ensamble y la
memoria final siguen pendientes.

El `.gitignore` del repositorio excluye entornos virtuales, ajustes locales de
VS Code y resultados generados de OpenFOAM (tiempos, `processor*`,
`postProcessing`, malla generada, logs y salidas Slurm), pero conserva los
campos iniciales y los diccionarios de configuración.

---

## 📊 Presentación del Proyecto (Beamer)

Se incluye el archivo [beamer.tex](beamer.tex) con una presentación de **13 diapositivas** en formato horizontal (`16:9`) para la asignatura **Teoría de Procesos de Manufactura** (Universidad Nacional de Colombia).

- **Integrantes:** Julián Mateo Vargas Riveros, Iván Alejandro Tunjano Lopez, Jimena Catherine Barajas Fajardo.
- **Contenido:** Enunciado y requerimientos, geometría y propiedades de la mezcla `FC-0208`, materiales del herramental (`WC-12%Co` y `AISI D2`), modelos analíticos (Heckel, Janssen, zunchado), simulaciones CFD granular y FEM 2D axilsimétrica, análisis térmico de sinterizado, entregables y conclusiones.
- **Multimedia:** Integra las figuras de `img/` y empaqueta los videos (`img/llenado.avi`, `img/T.avi`, `img/GradTx.avi`, `img/GradTy.avi`) mediante el paquete `media9`.

Para compilar el PDF principal en la raíz:

```bash
pdflatex -jobname=main beamer.tex
pdflatex -jobname=main beamer.tex
```

---

## 📂 Estructura del Repositorio

```text
├── README.md
├── beamer.tex                          # Presentación Beamer (13 diapositivas, 16:9)
├── proyecto.md                         # Enunciado y rúbrica del proyecto
├── Memoria_calculo_PM.ipynb             # Memoria de cálculo
├── Memoria_calculo_PM_trabajo.ipynb     # Notebook de trabajo
├── Proyecto_PM_entregable.ipynb         # Notebook de entregable
├── OpenFOAM/
│   ├── caso_llenado_buje/
│   │   ├── README.md
│   │   ├── run_fill.slurm
│   │   └── system/                      # Diccionarios y control de salida
│   └── caso_sinterizado_buje/
│       ├── README.md
│       ├── createMesh.py
│       ├── run_sinterizado.slurm
│       └── system/                      # Diccionarios y control de salida
└── .gitignore
