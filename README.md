# Diseño Mecánico y Modelación Multifísica de Herramental para Pulvimetalurgia (PM)

Proyecto de postgrado enfocado en el diseño mecánico integral del herramental (matriz zunchada, punzones y mandril) y la validación multifísica (CFD/DEM, FEM y transferencia de calor) del proceso de compactación y sinterizado de un **buje cilíndrico autolubricado**.

## 🎯 Objetivo del Proyecto
Diseñar y validar un sistema de conformado pulvimetalúrgico capaz de operar a una cadencia industrial de **12 piezas/minuto** (720 piezas/hora), garantizando:
- Seguridad estructural de la matriz de carburo de tungsteno mediante ajuste por interferencia ($FS \ge 2.0$).
- Llenado completo de la cavidad por gravedad en $\le 1.2\text{ s}$.
- Uniformidad de densidad en verde ($85\%$) y homogeneización térmica durante el sinterizado a $1120\,^\circ\text{C}$.

---

## 📐 Especificaciones de la Pieza (Final Sinterizada)
Geometría cilíndrica simple que permite simplificar las simulaciones a un **modelo 2D axilsimétrico** (bajo costo computacional, $< 400$ elementos):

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

### 2. Modelación Numérica (2D Axilsimétrico)
- **Flujo y Llenado (CFD/DEM):** Verificación del llenado de la cavidad a $t = 0.5\text{ s}, 0.8\text{ s}, 1.2\text{ s}$.
- **Compactación y Esfuerzos (FEM):** Gradientes de densidad relativa en verde y esfuerzos de von Mises en la matriz.
- **Transferencia de Calor (Sinterizado):** Conducción transitoria desde $25\,^\circ\text{C}$ hasta $1120\,^\circ\text{C}$ con $k(D) = 45 \cdot D^2\text{ W/(m}\cdot\text{K)}$ y condiciones convectivo-radiativas.

---

## 🛠️ Software Recomendado

| Etapa | Software Libre | Versión Estudiantil |
| :--- | :--- | :--- |
| **CAD 2D/3D** | FreeCAD / Onshape (Free) | Autodesk Fusion 360 |
| **Llenado (CFD/DEM)** | OpenFOAM / MercuryDPM | Ansys Student (Fluent) |
| **Compactación (FEM)** | Salome-Meca (Code_Aster) / Elmer FEM | Abaqus Student ($\le 1000$ nodos) |
| **Térmico (Sinterizado)** | Elmer FEM / FEBio | Ansys Mechanical / SimScale |

---

## 📂 Estructura Sugerida del Repositorio
```text
├── docs/                  # Memoria de cálculo analítico e informe final
├── cad/                   # Modelos 2D/3D y planos normalizados (ISO/ASME)
├── sim_llenado/           # Casos y resultados CFD/DEM
├── sim_compactacion/      # Modelos FEM axilsimétricos (densidad y zunchado)
├── sim_sinterizado/       # Análisis térmico transitorio
└── README.md
