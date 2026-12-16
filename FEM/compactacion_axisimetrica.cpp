#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr double pi = 3.14159265358979323846;
constexpr double innerRadius = 0.01833 / 2.0;
constexpr double outerRadius = 0.03055 / 2.0;
constexpr double greenHeight = 0.02036660;
constexpr double designPressure = 600.0e6;
constexpr double relativeDensityTarget = 0.85;
constexpr double heckelIntercept = 0.511;
constexpr double radialPressureRatio = 0.40;
constexpr double wallFriction = 0.12;
constexpr double youngsModulus = 580.0e9;
constexpr double poissonsRatio = 0.22;

struct Node {
    double radius;
    double height;
};

struct Element {
    std::array<int, 4> nodes;
    int radialIndex;
    int heightIndex;
};

struct ElementResult {
    double radius;
    double height;
    double axialPressure;
    double radialPressure;
    double relativeDensity;
    std::array<double, 4> stress;
    double vonMises;
    double maxPrincipal;
};

struct Solution {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    std::vector<double> displacement;
    std::vector<ElementResult> results;
};

using Matrix4 = std::array<std::array<double, 4>, 4>;
using Matrix4x8 = std::array<std::array<double, 8>, 4>;

Matrix4 elasticityMatrix()
{
    const double lambda = youngsModulus * poissonsRatio /
        ((1.0 + poissonsRatio) * (1.0 - 2.0 * poissonsRatio));
    const double shear = youngsModulus / (2.0 * (1.0 + poissonsRatio));
    Matrix4 matrix{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            matrix[i][j] = i == j ? lambda + 2.0 * shear : lambda;
        }
    }
    matrix[3][3] = shear;
    return matrix;
}

void shapeFunctions(double xi, double eta, std::array<double, 4>& n,
    std::array<double, 4>& dXi, std::array<double, 4>& dEta)
{
    n = {
        0.25 * (1.0 - xi) * (1.0 - eta),
        0.25 * (1.0 + xi) * (1.0 - eta),
        0.25 * (1.0 + xi) * (1.0 + eta),
        0.25 * (1.0 - xi) * (1.0 + eta)
    };
    dXi = {
        -0.25 * (1.0 - eta),
         0.25 * (1.0 - eta),
         0.25 * (1.0 + eta),
        -0.25 * (1.0 + eta)
    };
    dEta = {
        -0.25 * (1.0 - xi),
        -0.25 * (1.0 + xi),
         0.25 * (1.0 + xi),
         0.25 * (1.0 - xi)
    };
}

Matrix4x8 strainDisplacement(const std::array<Node, 4>& coordinates,
    double xi, double eta, double& radius, double& determinant)
{
    std::array<double, 4> n{}, dXi{}, dEta{};
    shapeFunctions(xi, eta, n, dXi, dEta);
    double drDxi = 0.0, drDeta = 0.0, dzDxi = 0.0, dzDeta = 0.0;
    radius = 0.0;
    for (int a = 0; a < 4; ++a) {
        radius += n[a] * coordinates[a].radius;
        drDxi += dXi[a] * coordinates[a].radius;
        drDeta += dEta[a] * coordinates[a].radius;
        dzDxi += dXi[a] * coordinates[a].height;
        dzDeta += dEta[a] * coordinates[a].height;
    }
    determinant = drDxi * dzDeta - drDeta * dzDxi;
    if (determinant <= 0.0 || radius <= 0.0) {
        throw std::runtime_error("Malla axisimetrica degenerada.");
    }

    Matrix4x8 b{};
    for (int a = 0; a < 4; ++a) {
        const double dR = (dzDeta * dXi[a] - dzDxi * dEta[a]) / determinant;
        const double dZ = (-drDeta * dXi[a] + drDxi * dEta[a]) / determinant;
        const int radialDof = 2 * a;
        const int axialDof = radialDof + 1;
        b[0][radialDof] = dR;
        b[1][axialDof] = dZ;
        b[2][radialDof] = n[a] / radius;
        b[3][radialDof] = dZ;
        b[3][axialDof] = dR;
    }
    return b;
}

void solveDense(std::vector<double>& matrix, std::vector<double>& rhs, int n)
{
    for (int k = 0; k < n; ++k) {
        int pivot = k;
        double largest = std::abs(matrix[static_cast<std::size_t>(k) * n + k]);
        for (int i = k + 1; i < n; ++i) {
            const double value = std::abs(matrix[static_cast<std::size_t>(i) * n + k]);
            if (value > largest) {
                largest = value;
                pivot = i;
            }
        }
        if (largest < 1.0e-20) {
            throw std::runtime_error("La matriz de rigidez es singular.");
        }
        if (pivot != k) {
            for (int j = k; j < n; ++j) {
                std::swap(matrix[static_cast<std::size_t>(k) * n + j],
                    matrix[static_cast<std::size_t>(pivot) * n + j]);
            }
            std::swap(rhs[k], rhs[pivot]);
        }

        const double diagonal = matrix[static_cast<std::size_t>(k) * n + k];
        for (int i = k + 1; i < n; ++i) {
            const std::size_t row = static_cast<std::size_t>(i) * n;
            const double factor = matrix[row + k] / diagonal;
            matrix[row + k] = 0.0;
            for (int j = k + 1; j < n; ++j) {
                matrix[row + j] -= factor *
                    matrix[static_cast<std::size_t>(k) * n + j];
            }
            rhs[i] -= factor * rhs[k];
        }
    }

    for (int i = n - 1; i >= 0; --i) {
        double value = rhs[i];
        for (int j = i + 1; j < n; ++j) {
            value -= matrix[static_cast<std::size_t>(i) * n + j] * rhs[j];
        }
        rhs[i] = value / matrix[static_cast<std::size_t>(i) * n + i];
    }
}

double axialPressure(double height, double topPressure)
{
    const double hydraulicDiameter = 0.03055 - 0.01833;
    const double exponent = -4.0 * wallFriction * radialPressureRatio *
        height / hydraulicDiameter;
    return topPressure * std::exp(exponent);
}

Solution solveModel(int radialElements, int heightElements, double height,
    const std::function<double(double)>& pressure)
{
    Solution solution;
    const int nodesPerRow = radialElements + 1;
    solution.nodes.reserve(static_cast<std::size_t>(nodesPerRow) *
        (heightElements + 1));
    for (int j = 0; j <= heightElements; ++j) {
        const double z = height * j / heightElements;
        for (int i = 0; i <= radialElements; ++i) {
            const double r = innerRadius + (outerRadius - innerRadius) *
                i / radialElements;
            solution.nodes.push_back({r, z});
        }
    }

    solution.elements.reserve(static_cast<std::size_t>(radialElements) *
        heightElements);
    for (int j = 0; j < heightElements; ++j) {
        for (int i = 0; i < radialElements; ++i) {
            const int lowerLeft = j * nodesPerRow + i;
            solution.elements.push_back({
                {lowerLeft, lowerLeft + 1, lowerLeft + nodesPerRow + 1,
                    lowerLeft + nodesPerRow},
                i, j
            });
        }
    }

    const int dofs = static_cast<int>(solution.nodes.size()) * 2;
    std::vector<double> stiffness(static_cast<std::size_t>(dofs) * dofs, 0.0);
    std::vector<double> force(dofs, 0.0);
    const Matrix4 material = elasticityMatrix();
    const double gauss = 1.0 / std::sqrt(3.0);
    const std::array<double, 2> points = {-gauss, gauss};

    for (const Element& element : solution.elements) {
        std::array<Node, 4> coordinates{};
        for (int a = 0; a < 4; ++a) {
            coordinates[a] = solution.nodes[element.nodes[a]];
        }
        for (double xi : points) {
            for (double eta : points) {
                double radius = 0.0, determinant = 0.0;
                const Matrix4x8 b = strainDisplacement(
                    coordinates, xi, eta, radius, determinant);
                const double weight = 2.0 * pi * radius * determinant;
                for (int a = 0; a < 8; ++a) {
                    const int globalA = 2 * element.nodes[a / 2] + a % 2;
                    for (int c = 0; c < 8; ++c) {
                        const int globalC = 2 * element.nodes[c / 2] + c % 2;
                        double value = 0.0;
                        for (int m = 0; m < 4; ++m) {
                            for (int n = 0; n < 4; ++n) {
                                value += b[m][a] * material[m][n] * b[n][c];
                            }
                        }
                        stiffness[static_cast<std::size_t>(globalA) * dofs +
                            globalC] += value * weight;
                    }
                }
            }
        }
    }

    for (int j = 0; j < heightElements; ++j) {
        const int lower = j * nodesPerRow;
        const int upper = (j + 1) * nodesPerRow;
        const double z0 = solution.nodes[lower].height;
        const double z1 = solution.nodes[upper].height;
        const double dz = z1 - z0;
        for (double point : points) {
            const std::array<double, 2> n = {
                0.5 * (1.0 - point), 0.5 * (1.0 + point)
            };
            const double z = n[0] * z0 + n[1] * z1;
            const double lineWeight = pressure(z) *
                2.0 * pi * innerRadius * dz / 2.0;
            force[2 * lower] += n[0] * lineWeight;
            force[2 * upper] += n[1] * lineWeight;
        }
    }

    const int axialDof = 2 * (nodesPerRow - 1) + 1;
    for (int j = 0; j < dofs; ++j) {
        stiffness[static_cast<std::size_t>(axialDof) * dofs + j] = 0.0;
        stiffness[static_cast<std::size_t>(j) * dofs + axialDof] = 0.0;
    }
    stiffness[static_cast<std::size_t>(axialDof) * dofs + axialDof] = 1.0;
    force[axialDof] = 0.0;

    solveDense(stiffness, force, dofs);
    solution.displacement = std::move(force);
    solution.results.reserve(solution.elements.size());
    const double designK = (-std::log(1.0 - relativeDensityTarget) -
        heckelIntercept) / (designPressure / 1.0e9);

    for (const Element& element : solution.elements) {
        std::array<Node, 4> coordinates{};
        for (int a = 0; a < 4; ++a) {
            coordinates[a] = solution.nodes[element.nodes[a]];
        }
        double radius = 0.0, determinant = 0.0;
        const Matrix4x8 b = strainDisplacement(coordinates, 0.0, 0.0,
            radius, determinant);
        std::array<double, 4> strain{};
        for (int m = 0; m < 4; ++m) {
            for (int a = 0; a < 8; ++a) {
                const int global = 2 * element.nodes[a / 2] + a % 2;
                strain[m] += b[m][a] * solution.displacement[global];
            }
        }
        std::array<double, 4> stress{};
        for (int m = 0; m < 4; ++m) {
            for (int n = 0; n < 4; ++n) {
                stress[m] += material[m][n] * strain[n];
            }
        }

        const double sR = stress[0], sZ = stress[1], sTheta = stress[2];
        const double sRZ = stress[3];
        const double vonMises = std::sqrt(0.5 *
            (std::pow(sR - sZ, 2) + std::pow(sZ - sTheta, 2) +
             std::pow(sTheta - sR, 2)) + 3.0 * sRZ * sRZ);
        const double principalMax = std::max(sTheta,
            0.5 * (sR + sZ) + std::sqrt(
                0.25 * std::pow(sR - sZ, 2) + sRZ * sRZ));
        const double z = height * (element.heightIndex + 0.5) /
            heightElements;
        const double pZ = axialPressure(z, designPressure);
        const double pR = pressure(z);
        const double relativeDensity = 1.0 -
            std::exp(-(designK * (pZ / 1.0e9) + heckelIntercept));
        solution.results.push_back({
            radius, z, pZ, pR, relativeDensity, stress, vonMises, principalMax
        });
    }
    return solution;
}

void writeResults(const Solution& solution, const std::string& path)
{
    std::ofstream output(path);
    if (!output) {
        throw std::runtime_error("No se pudo crear " + path);
    }
    output << "radius_mm,height_mm,axial_pressure_MPa,radial_pressure_MPa,"
        "relative_density,sigma_r_MPa,sigma_z_MPa,sigma_theta_MPa,"
        "tau_rz_MPa,von_mises_MPa,max_principal_MPa\n";
    output << std::setprecision(10);
    for (const ElementResult& result : solution.results) {
        output << result.radius * 1000.0 << ','
            << result.height * 1000.0 << ','
            << result.axialPressure / 1.0e6 << ','
            << result.radialPressure / 1.0e6 << ','
            << result.relativeDensity << ','
            << result.stress[0] / 1.0e6 << ','
            << result.stress[1] / 1.0e6 << ','
            << result.stress[2] / 1.0e6 << ','
            << result.stress[3] / 1.0e6 << ','
            << result.vonMises / 1.0e6 << ','
            << result.maxPrincipal / 1.0e6 << '\n';
    }
}

bool runLameCheck()
{
    constexpr int nr = 12;
    constexpr int nz = 24;
    constexpr double testHeight = 0.12;
    constexpr double testPressure = 1.0e6;
    const Solution solution = solveModel(nr, nz, testHeight,
        [](double) { return testPressure; });

    const double targetZ = testHeight / 2.0;
    const double targetRadius = innerRadius +
        (outerRadius - innerRadius) / (2.0 * nr);
    const ElementResult* closest = nullptr;
    double distance = std::numeric_limits<double>::max();
    for (const ElementResult& result : solution.results) {
        if (result.radius < innerRadius +
            1.01 * (outerRadius - innerRadius) / nr) {
            const double candidate = std::abs(result.height - targetZ);
            if (candidate < distance) {
                distance = candidate;
                closest = &result;
            }
        }
    }
    if (closest == nullptr) {
        throw std::runtime_error("No se encontro el elemento para la validacion.");
    }

    const double a = testPressure * innerRadius * innerRadius /
        (outerRadius * outerRadius - innerRadius * innerRadius);
    const double b = a * outerRadius * outerRadius;
    const double analyticalHoop = a + b /
        (targetRadius * targetRadius);
    const double relativeError = std::abs(
        closest->stress[2] - analyticalHoop) / analyticalHoop;
    std::cout << "Validacion Lamé: sigma_theta FEM="
        << closest->stress[2] / 1.0e6 << " MPa; analitica="
        << analyticalHoop / 1.0e6 << " MPa; error="
        << 100.0 * relativeError << "%\n";
    return relativeError < 0.08;
}

void runProductionModel()
{
    constexpr int nr = 16;
    constexpr int nz = 36;
    const double designK = (-std::log(1.0 - relativeDensityTarget) -
        heckelIntercept) / (designPressure / 1.0e9);
    const auto pressure = [](double z) {
        return radialPressureRatio * axialPressure(z, designPressure);
    };
    const Solution solution = solveModel(nr, nz, greenHeight, pressure);
    writeResults(solution, "FEM/resultados_compactacion.csv");

    double minDensity = 1.0, maxDensity = 0.0;
    double maxVonMises = 0.0, maxPrincipal = -std::numeric_limits<double>::max();
    for (const ElementResult& result : solution.results) {
        minDensity = std::min(minDensity, result.relativeDensity);
        maxDensity = std::max(maxDensity, result.relativeDensity);
        maxVonMises = std::max(maxVonMises, result.vonMises);
        maxPrincipal = std::max(maxPrincipal, result.maxPrincipal);
    }
    std::cout << std::fixed << std::setprecision(4)
        << "Malla axisimetrica: " << nr << " x " << nz << " elementos; "
        << solution.elements.size() << " elementos en total.\n"
        << "K de diseno inferido de Heckel: " << designK << " GPa^-1.\n"
        << "Densidad relativa estimada (Heckel + Janssen): "
        << minDensity << " a " << maxDensity << ".\n"
        << "Presion radial sobre la matriz: "
        << pressure(greenHeight) / 1.0e6
        << " a " << pressure(0.0) / 1.0e6 << " MPa.\n"
        << "Maximo von Mises en la matriz sin zuncho: "
        << maxVonMises / 1.0e6 << " MPa.\n"
        << "Maximo principal de traccion: " << maxPrincipal / 1.0e6
        << " MPa.\n"
        << "Datos: FEM/resultados_compactacion.csv\n";
}

} // namespace

int main(int argc, char** argv)
{
    try {
        if (argc > 1 && std::string(argv[1]) == "--check") {
            if (!runLameCheck()) {
                std::cerr << "La validacion FEM contra Lamé excedio el 8%.\n";
                return 1;
            }
            return 0;
        }
        if (!runLameCheck()) {
            throw std::runtime_error("La validacion FEM contra Lamé fallo.");
        }
        runProductionModel();
    } catch (const std::exception& error) {
        std::cerr << "Error FEM: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
