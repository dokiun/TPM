# GUÍA DE PROYECTO DE POSTGRADO
**Asignatura:** Procesos de Manufactura Avanzados  
**Tema:** Diseño Mecánico de Herramental y Modelación Multifísica para Conformado y Sinterizado Pulvimetalúrgico  

---

## 1. ENUNCIADO DEL PROYECTO

Una empresa del sector automotriz requiere fabricar mediante Pulvimetalurgia (PM) un **buje cilíndrico autolubricado** de pared delgada. Como ingeniero(a) proyectista, usted debe realizar el diseño mecánico integral del conjunto de herramental (matriz, punzón superior, punzón inferior y mandril/núcleo) y validar el proceso mediante modelos analíticos y numéricos (CFD y FEM).

El diseño debe garantizar los criterios de productividad industrial, seguridad estructural de la matriz bajo cargas de compactación, uniformidad de densidad en verde y adecuada transferencia térmica durante la etapa de sinterizado.

---

## 2. GEOMETRÍA Y PLANO TÉCNICO DE LA PIEZA

La pieza objeto de estudio posee una geometría simétrica (permitiendo una simplificación a un **problema bidimensional axilsimétrico 2D** en los entornos de simulación) para reducir la carga computacional y permitir mallas de alta calidad con pocos elementos y nodos.

### Especificaciones Dimensionales de la Pieza Sinterizada (Final)
* **Diámetro Exterior ($D_{ext}$):** $30.00 \pm 0.03 \text{ mm}$
* **Diámetro Interior ($D_{int}$):** $18.00 \pm 0.03 \text{ mm}$
* **Altura Final ($H_f$):** $20.00 \pm 0.05 \text{ mm}$

### Plano Técnico (Formato SVG Embebido)

```xml
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 700 450" width="100%" height="100%">
  <rect width="700" height="450" fill="#f8f9fa" rx="8" />
  
  <!-- Estilo del Plano -->
  <style>
    .title { font-family: Arial, sans-serif; font-size: 16px; font-weight: bold; fill: #1a252f; }
    .subtitle { font-family: Arial, sans-serif; font-size: 12px; fill: #576574; }
    .dim-line { stroke: #c0392b; stroke-width: 1.5; stroke-dasharray: 4,4; }
    .dim-solid { stroke: #c0392b; stroke-width: 1.2; }
    .dim-text { font-family: Arial, sans-serif; font-size: 12px; fill: #c0392b; font-weight: bold; }
    .center-line { stroke: #2980b9; stroke-width: 1; stroke-dasharray: 8,3,2,3; }
    .hatch { stroke: #2c3e50; stroke-width: 1; }
    .part-outline { stroke: #2c3e50; stroke-width: 2.5; fill: #ecf0f1; }
  </style>

  <!-- Encabezado del Plano -->
  <text x="30" y="35" class="title">PLANO TÉCNICO: BUJE CILÍNDRICO PM (PIEZA FINAL)</text>
  <text x="30" y="55" class="subtitle">Geometría Simplificada Axilsimétrica 2D | Escala 2:1 | Cotas en mm</text>

  <!-- Eje de Simetría -->
  <line x1="350" y1="80" x2="350" y2="380" class="center-line" />
  <text x="355" y="95" font-family="Arial" font-size="11" fill="#2980b9">Eje de Simetría (z)</text>

  <!-- Sección Transversal Izquierda -->
  <rect x="200" y="140" width="60" height="180" class="part-outline" fill="url(#hatchPattern)" />
  
  <!-- Sección Transversal Derecha -->
  <rect x="440" y="140" width="60" height="180" class="part-outline" fill="url(#hatchPattern)" />

  <!-- Patrón de Rayado (Hatching) -->
  <defs>
    <pattern id="hatchPattern" width="10" height="10" patternTransform="rotate(45 0 0)" patternUnits="userSpaceOnUse">
      <line x1="0" y1="0" x2="0" y2="10" class="hatch" />
    </pattern>
    <marker id="arrow-start" viewBox="0 0 10 10" refX="0" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse">
      <path d="M 10 0 L 0 5 L 10 10 z" fill="#c0392b"/>
    </marker>
    <marker id="arrow-end" viewBox="0 0 10 10" refX="10" refY="5" markerWidth="6" markerHeight="6" orient="auto">
      <path d="M 0 0 L 10 5 L 0 10 z" fill="#c0392b"/>
    </marker>
  </defs>

  <!-- Acotado: Altura Hf = 20 mm -->
  <line x1="160" y1="140" x2="160" y2="320" class="dim-solid" marker-start="url(#arrow-start)" marker-end="url(#arrow-end)" />
  <line x1="195" y1="140" x2="150" y2="140" class="dim-line" />
  <line x1="195" y1="320" x2="150" y2="320" class="dim-line" />
  <text x="105" y="235" class="dim-text">Hf = 20.0</text>

  <!-- Acotado: Diámetro Interior D_int = 18 mm -->
  <line x1="260" y1="350" x2="440" y2="350" class="dim-solid" marker-start="url(#arrow-start)" marker-end="url(#arrow-end)" />
  <line x1="260" y1="325" x2="260" y2="365" class="dim-line" />
  <line x1="440" y1="325" x2="440" y2="365" class="dim-line" />
  <text x="315" y="370" class="dim-text">Ø 18.0</text>

  <!-- Acotado: Diámetro Exterior D_ext = 30 mm -->
  <line x1="200" y1="390" x2="500" y2="390" class="dim-solid" marker-start="url(#arrow-start)" marker-end="url(#arrow-end)" />
  <line x1="200" y1="325" x2="200" y2="405" class="dim-line" />
  <line x1="500" y1="325" x2="500" y2="405" class="dim-line" />
  <text x="315" y="410" class="dim-text">Ø 30.0</text>

  <!-- Cuadro de Notas Técnicas -->
  <rect x="520" y="140" width="160" height="180" fill="#ffffff" stroke="#bdc3c7" rx="4" />
  <text x="530" y="160" font-family="Arial" font-size="11" font-weight="bold" fill="#2c3e50">NOTAS TÉCNICAS:</text>
  <text x="530" y="180" font-family="Arial" font-size="10" fill="#34495e">1. Material: FC-0208</text>
  <text x="530" y="198" font-family="Arial" font-size="10" fill="#34495e">2. Densidad Verde:</text>
  <text x="540" y="213" font-family="Arial" font-size="10" fill="#7f8c8d">6.67 g/cm³ (85%)</text>
  <text x="530" y="231" font-family="Arial" font-size="10" fill="#34495e">3. Densidad Sinter.:</text>
  <text x="540" y="246" font-family="Arial" font-size="10" fill="#7f8c8d">7.06 g/cm³ (90%)</text>
  <text x="530" y="264" font-family="Arial" font-size="10" fill="#34495e">4. Contracción Vol.:</text>
  <text x="540" y="279" font-family="Arial" font-size="10" fill="#7f8c8d">~5.56% (lineal ~1.8%)</text>
  <text x="530" y="297" font-family="Arial" font-size="10" fill="#34495e">5. Acabado: N6</text>
</svg>
```

---

## 3. REQUERIMIENTOS DE PRODUCCIÓN Y CRITERIOS DE DISEÑO

1. **Cadencia de Producción:** $12 \text{ piezas/minuto}$ ($720 \text{ piezas/hora}$) en una prensa hidráulica de doble acción.
2. **Compactación:** Doble efecto (movimiento simultáneo o secuencial de punzón superior e inferior) para homogeneizar la densidad verde.
3. **Fuerza y Resistencia Mecánica:**
   * La matriz (cavidad) debe diseñarse considerando un **ajuste por interferencia (zunchado)** con un anillo de reforzamiento exterior (acero de alta tenacidad) para evitar que la matriz trabaje a tracción excesiva durante la compactación máxima.
   * Factor de seguridad estructural para la matriz: $FS \ge 2.0$ respecto al límite elástico del material de la matriz.
4. **Criterio de Llenado de la Cavidad:** El sistema de zapata alimentadora (*shoe feeder*) tiene un tiempo máximo disponible de **$1.2 \text{ segundos}$** para llenar la cavidad por gravedad.

---

## 4. PROPIEDADES DE LOS MATERIALES

### A. Polvo Metálico Base: Mezcla FC-0208 (Fe + 2% Cu + 0.8% C + 0.75% Estearato de Zinc)
* **Densidad teórica del sólido ($100\%$ denso, $\rho_t$):** $7.85 \text{ g/cm}^3$
* **Densidad aparente del polvo suelto ($\rho_{ap}$):** $3.14 \text{ g/cm}^3$ (Densidad relativa inicial $D_0 = 0.40$)
* **Densidad verde objetivo ($\rho_v$):** $6.67 \text{ g/cm}^3$ (Densidad relativa verde $D_v = 0.85$)
* **Densidad sinterizada objetivo ($\rho_s$):** $7.06 \text{ g/cm}^3$ (Densidad relativa sinterizada $D_s = 0.90$)
* **Parámetros de la Ecuación de Heckel:**
  * Constante de plastificación ($K$): $0.45 \text{ GPa}^{-1}$
  * Intercepto ($A$): $0.511$
* **Coeficiente de transferencia de presión radial ($K_r = \sigma_r / \sigma_z$):** $0.40$
* **Coeficiente de fricción pared-polvo ($\mu$):** $0.12$ (con lubricación de pared y mezcla)
* **Propiedades térmicas (función de la densidad relativa $D$):**
  * Calor específico ($c_p$): $480 \text{ J/(kg}\cdot\text{K)}$
  * Conductividad térmica del polvo compacto ($k$): $k(D) = k_{sólido} \cdot D^2 = 45 \cdot D^2 \text{ W/(m}\cdot\text{K)}$
  * Emisividad superficial ($\epsilon$): $0.65$

### B. Materiales para la Herramienta (Matriz y Punzones)
* **Matriz Interior:** Carburo de Tungsteno (WC-12%Co)
  * Módulo de Elasticidad ($E$): $580 \text{ GPa}$
  * Coeficiente de Poisson ($\nu$): $0.22$
  * Resistencia a la compresión ($\sigma_{uc}$): $4500 \text{ MPa}$
  * Resistencia a la tracción ($\sigma_{ut}$): $1400 \text{ MPa}$
* **Zuncho Exterior de la Matriz y Punzones:** Acero de Herramientas AISI D2 (Templado y Revenido, 60 HRC)
  * Módulo de Elasticidad ($E$): $210 \text{ GPa}$
  * Coeficiente de Poisson ($\nu$): $0.30$
  * Límite Elástico ($\sigma_y$): $1650 \text{ MPa}$

---

## 5. MODELOS ANALÍTICOS SUGERIDOS (PARA VALIDACIÓN)

El estudiante debe resolver analíticamente los siguientes modelos antes o durante la simulación para contrastar resultados:

### A. Llenado y Relación de Compresión
1. **Altura de la cavidad de la matriz ($H_{cav}$):**
   $$H_{cav} = H_v \cdot \left( \frac{\rho_v}{\rho_{ap}} \right)$$
   *Donde $H_v$ es la altura del compacto en verde (considerando la expansión elástica tras la eyección o la contracción en sinterización).*

2. **Masa nominal requerida por pieza ($m$):**
   $$m = \frac{\pi}{4} \cdot \left( D_{ext,s}^2 - D_{int,s}^2 \right) \cdot H_s \cdot \rho_s$$

### B. Presión de Compactación y Distribución Axial (Modelo de Heckel y Janssen)
1. **Presión axial nominal ($P_z$) necesaria para alcanzar la densidad verde ($D_v = 0.85$):**
   $$\ln\left( \frac{1}{1 - D_v} \right) = K \cdot P_z + A$$

2. **Pérdida de presión por fricción a lo largo de la altura (Modelo tipo Janssen 1D):**
   $$P_z(z) = P_0 \cdot \exp\left( -\frac{4 \cdot \mu \cdot K_r \cdot z}{D_h} \right)$$
   *Donde $D_h = D_{ext} - D_{int}$ es el diámetro hidráulico de la cavidad.*

### C. Transferencia de Calor Transitoria en Sinterizado (1D/2D Axilsimétrico)
1. **Ecuación de conducción de calor en coordenadas cilíndricas:**
   $$\rho(D) \cdot c_p \cdot \frac{\partial T}{\partial t} = \frac{1}{r} \frac{\partial}{\partial r} \left( k(D) \cdot r \frac{\partial T}{\partial r} \right) + \frac{\partial}{\partial z} \left( k(D) \cdot \frac{\partial T}{\partial z} \right)$$

2. **Condición de contorno convectivo-radiativa en el horno a $T_{\infty} = 1120^\circ\text{C}$:**
   $$-k \left. \frac{\partial T}{\partial n} \right|_{pared} = h_{conv} (T_{s} - T_{\infty}) + \sigma \epsilon (T_{s}^4 - T_{\infty}^4)$$
   *(Asumir $h_{conv} = 25 \text{ W/m}^2\text{K}$ y $\sigma = 5.67 \times 10^{-8} \text{ W/m}^2\text{K}^4$).*

---

## 6. RECOMENDACIÓN DE SOFTWARE

Para facilitar la ejecución sin restricciones institucionales complejas, se exige/sugiere emplear software de **código abierto (libre)** o **versiones estudiantiles comerciales gratuitas**:

| ETAPA DE SIMULACIÓN | SOFTWARE LIBRE (RECOMENDADO) | VERSIÓN ESTUDIANTIL COMERCIAL |
| :--- | :--- | :--- |
| **Modelado CAD 2D/3D** | FreeCAD / Onshape (Free) | Autodesk Fusion 360 (Student) |
| **Flujo de Llenado (CFD/DEM)** | OpenFOAM (Granular/Solver) / MercuryDPM | Ansys Student (Fluent - Límite 512k nodos) |
| **Compactación (FEM Granular/Plástico)** | Salome-Meca + Code_Aster / Elmer FEM | Abaqus Student (Límite 1,000 nodos)* |
| **Transferencia de Calor (Sinterizado)** | Elmer FEM / FEBio | Ansys Mechanical Student / SimScale (Free) |

> **\*Nota Pedagógica:** Gracias a la simplificación a un **problema axilsimétrico 2D**, la malla total requerirá **menos de 400 elementos cuadriláteros**, lo cual permite utilizar **Abaqus Student Edition** (límite de 1,000 nodos) o **Ansys Student** de forma fluida y sin truncar los análisis.

---

## 7. ENTREGABLES DEL ESTUDIANTE

1. **Memoria de Cálculo Analítico:**
   * Dimensionamiento de la cavidad (altura de llenado, diámetros considerando contracción por sinterizado del $1.8\%$).
   * Cálculo de fuerza total de prensado ($\text{kN}$) y esfuerzo de tracción radial sobre la matriz.
   * Cálculo del zunchado de la matriz (interferencia mecánica óptima).
2. **Modelación Numérica:**
   * **Simulación CFD/Granular 2D:** Perfil de llenado de la cavidad a $t = 0.5\text{ s}, 0.8\text{ s}, 1.2\text{ s}$ y velocidad del polvo.
   * **Simulación FEM de Compactación 2D Axilsimétrica:** Mapa de gradiente de densidad relativa en verde ($D$) y distribución de esfuerzos de von Mises en la matriz de WC.
   * **Simulación Térmica de Sinterizado:** Perfil transitorio de temperaturas desde $25^\circ\text{C}$ hasta $1120^\circ\text{C}$ indicando el tiempo requerido para homogeneización térmica ($\Delta T < 5^\circ\text{C}$).
3. **Plano de Ensamble del Herramental:** Plano 2D formal en formato ISO/ASME con cotas, tolerancias, ajustes de zunchado y desglose de componentes.

---

## 8. RÚBRICA DE EVALUACIÓN (PARA EL DOCENTE)

| CRITERIO DE EVALUACIÓN | EXCELENTE (90-100%) | BUENO (70-89%) | INSUFICIENTE (<70%) | PESO |
| :--- | :--- | :--- | :--- | :--- |
| **1. Cálculo Analítico y Diseño Mecánico del Herramental** | Determina con precisión la altura de cavidad, fuerzas de compresión y resuelve correctamente las ecuaciones de zunchado (presión de contacto e interferencia) garantizando $FS \ge 2.0$. | Calcula las fuerzas y la cavidad correctamente, pero presenta pequeños errores en el cálculo de interferencia de zunchado o en la estimación de pérdidas por fricción. | Omite el cálculo de zunchado o comete errores graves en la fuerza de compactación requerida y el dimensionamiento de la cavidad. | **25%** |
| **2. Simulación CFD/DEM de Llenado** | Modela el flujo del polvo en 2D correctamente, justifica las condiciones de contorno y evalúa el tiempo de llenado contrastándolo con la cadencia requerida de $12 \text{ ppm}$. | Simula el llenado pero con simplificaciones excesivas en el modelo de fluido/partícula o sin analizar adecuadamente el tiempo límite de llenado. | No presenta simulación de flujo o el modelo no converge / presenta condiciones de borde físicamente imposibles. | **20%** |
| **3. Simulación FEM de Compactación y Análisis Estructural** | Implementa un modelo 2D axilsimétrico coherente (en malla fina o gruesa $<1000$ nodos), mostrando gradientes de densidad por fricción y verificando los esfuerzos en la matriz. | Presenta el modelo axilsimétrico y mapa de esfuerzos, pero no logra mapear/interpretar el gradiente de densidad relativa resultante en el compacto. | No aplica la simulación axilsimétrica, usa mallas 3D sin simplificar inapropiadas para las versiones estudiantiles o no evalúa la matriz. | **25%** |
| **4. Simulación de Transferencia de Calor en Sinterizado** | Modela correctamente la conducción transitoria con propiedades dependientes de la densidad $k(D)$ y evalúa las pérdidas radiativas/convectivas. | Simula la transferencia de calor transitoria pero asume propiedades térmicas constantes sin considerar el efecto de la porosidad/densidad. | No realiza el análisis térmico o comete errores conceptuales en las condiciones de contorno del horno. | **15%** |
| **5. Calidad Técnica de Planos e Informe** | Entrega la memoria estructurada tipo artículo/informe de consultoría técnica y un plano de ensamble 2D normalizado con tolerancias geométricas y de ajuste. | Entregables completos pero con deficiencias menores en el detallado del plano técnico de herramental o falta de orden en la memoria. | Planos incompletos, faltan cotas críticas de montaje o memoria técnica desorganizada y sin rigor científico. | **15%** |

---

## 9. SUGERENCIA ADICIONAL PARA EL PROFESOR

Si desea incrementar la complejidad para estudiantes de doctorado o maestría avanzada, puede solicitar agregar la simulación del **fenómeno de "Springback" (expansión elástica)** al momento de la eyección de la pieza o incluir la modelación del fenómeno de **contracción anisotrópica durante la fase líquida del cobre** ($1085^\circ\text{C}-1120^\circ\text{C}$).