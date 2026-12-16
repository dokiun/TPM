# FEM axisimetrico de compactacion

Ejecuta `bash FEM/run_compactacion.sh`. El proceso compila el modelo C++,
ejecuta su control analitico y produce los CSV y la figura sin interfaz
grafica. Requiere `g++` y `Rscript`; no requiere bibliotecas externas de FEM.

## Modelo y datos

- Polvo: anillo `ri = 9.165 mm`, `ro = 15.275 mm`, altura verde `20.3666 mm`.
- Matriz WC-12%Co: `ri = 15.275 mm`, `ro = 27.5 mm` (diametro exterior
  candidato 55 mm), `E = 580 GPa`, `nu = 0.22`.
- Zuncho AISI D2: `ri = 27.5 mm`, `ro = 60 mm` (diametro exterior candidato
  120 mm), `E = 210 GPa`, `nu = 0.30`.
- Malla axisimetrica cuadrilateral: 16 x 36 elementos por componente
  estructural (629 nodos por componente).
- Presion axial de doble efecto: `Pz = 650 MPa * exp(-beta*min(z,H-z))`,
  con `beta = 4*mu*Kr/(Dext-Dint)`, `mu = 0.12` y `Kr = 0.40`. La presion
  radial aplicada al polvo es `Pr = Kr*Pz`.
- Friccion axial polvo-matriz: se aplica sobre la pared interior de WC como
  `tau = mu*Pr`, con signo opuesto a cada lado del plano medio para representar
  el movimiento hacia el centro durante la compactacion de doble efecto.
- Interferencia candidata: `0.10 mm diametral`. La presion de contacto se
  calcula por compatibilidad radial de Lamé en cada altura y se aplica como
  carga equivalente a las mallas independientes de WC y D2.
- Densidad relativa: `D = 1 - exp(-(K*Pz + A))`, con `A = 0.511` y
  `K = 2.310 GPa^-1`, valor efectivo deducido para `D = 0.85` a `600 MPa`.
  No es una curva experimental.

El equilibrio elastico axisimetrico se resuelve con elementos Q4 bilineales
deformables. La traccion tangencial de friccion se incluye en la carga de la
matriz; no se aplica al zuncho. Como control, el esfuerzo circunferencial en un
cilindro bajo presion uniforme se compara con la solucion de Lamé antes de cada
ejecucion.

## Resultados

`bash FEM/run_compactacion.sh` genera:

- `FEM/campo_densidad_polvo.csv`: estimacion del campo de densidad en el
  compacto por Heckel-Janssen.
- `FEM/resultados_compactacion.csv`: esfuerzos en la matriz WC durante la
  operacion, incluyendo von Mises y esfuerzos principales por elemento.
- `FEM/resultados_zuncho.csv`: esfuerzos en el zuncho D2 durante la operacion.
- `img/Compactacion_axisimetrica.png`: mapas de densidad, von Mises en WC y
  von Mises en D2, con escalas de color.

Con los datos actuales el control de Lamé da un error de aproximadamente
`0.03%`. El escenario produce `D` entre `0.834` y `0.865`, con promedio cercano
a `0.85`; presion de contacto aproximada de `157 MPa` durante el ensamblaje y
`186-191 MPa` durante la operacion. El script reporta von Mises y factores de
seguridad Coulomb-Mohr para WC, y von Mises/factor de seguridad de fluencia para
D2.

## Alcance

Este entregable usa densidad de Heckel y presion de Janssen como campo impuesto;
no simula la densificacion del polvo como material elastoplastico ni acopla
contacto mediante iteraciones entre mallas. La compatibilidad del zuncho usa
Lamé local con hipotesis de esfuerzo plano. El modelo es una verificacion
axisimetrica del escenario de diseno, no una certificacion: `K` efectivo,
interferencia y dimensiones del anillo deben validarse experimentalmente y con
un estudio de convergencia antes de liberar el herramental.
