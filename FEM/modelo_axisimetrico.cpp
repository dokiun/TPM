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
constexpr double powderInner = 0.01833 / 2.0;
constexpr double powderOuter = 0.03055 / 2.0;
constexpr double dieInner = powderOuter;
constexpr double dieOuter = 0.055 / 2.0;
constexpr double sleeveOuter = 0.120 / 2.0;
constexpr double greenHeight = 0.02036660;
constexpr double targetPressure = 600.0e6;
constexpr double punchPressure = 650.0e6;
constexpr double targetDensity = 0.85;
constexpr double heckelA = 0.511;
constexpr double kr = 0.40;
constexpr double wallFriction = 0.12;
constexpr double diametralInterference = 0.10e-3;
constexpr double wcE = 580.0e9;
constexpr double wcNu = 0.22;
constexpr double wcTensile = 1400.0e6;
constexpr double wcCompressive = 4500.0e6;
constexpr double d2E = 210.0e9;
constexpr double d2Nu = 0.30;
constexpr double d2Yield = 1650.0e6;

struct Node {
    double r;
    double z;
};

struct Element {
    std::array<int, 4> node;
    int iz;
};

struct Result {
    double r;
    double z;
    double pz;
    double pr;
    double q;
    double density;
    double sr;
    double sz;
    double st;
    double trz;
    double vm;
    double s1;
    double s3;
};

struct Model {
    std::vector<Node> nodes;
    std::vector<Element> elements;
    std::vector<Result> result;
};

using BMatrix = std::array<std::array<double, 8>, 4>;
using DMatrix = std::array<std::array<double, 4>, 4>;

double designK()
{
    return (-std::log(1.0 - targetDensity) - heckelA) /
        (targetPressure / 1.0e9);
}

double pressureZ(double z)
{
    const double dh = 0.03055 - 0.01833;
    const double beta = 4.0 * wallFriction * kr / dh;
    return punchPressure * std::exp(-beta * std::min(z, greenHeight - z));
}

double powderDensity(double pz)
{
    return 1.0 - std::exp(-(designK() * pz / 1.0e9 + heckelA));
}

std::array<double, 2> lame(double p, double q, double ri, double ro, double r)
{
    const double d = ro * ro - ri * ri;
    const double a = (p * ri * ri - q * ro * ro) / d;
    const double b = (p - q) * ri * ri * ro * ro / d;
    return {a + b / (r * r), a - b / (r * r)};
}

double radialDisplacement(double p, double q, double ri, double ro, double r,
    double e, double nu)
{
    const auto [st, sr] = lame(p, q, ri, ro, r);
    return r / e * (st - nu * sr);
}

double contactPressure(double powderPressure)
{
    const double dr = diametralInterference / 2.0;
    auto compatibility = [powderPressure, dr](double q) {
        return radialDisplacement(q, 0.0, dieOuter, sleeveOuter, dieOuter,
                   d2E, d2Nu) -
            radialDisplacement(powderPressure, q, dieInner, dieOuter, dieOuter,
                wcE, wcNu) - dr;
    };
    constexpr double trial = 1.0e6;
    const double f0 = compatibility(0.0);
    const double f1 = compatibility(trial);
    const double q = -f0 / (f1 - f0) * trial;
    if (q < 0.0 || !std::isfinite(q)) {
        throw std::runtime_error("La interferencia no produce contacto valido.");
    }
    return q;
}

DMatrix elasticity(double e, double nu)
{
    const double lambda = e * nu / ((1.0 + nu) * (1.0 - 2.0 * nu));
    const double mu = e / (2.0 * (1.0 + nu));
    DMatrix d{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            d[i][j] = i == j ? lambda + 2.0 * mu : lambda;
        }
    }
    d[3][3] = mu;
    return d;
}

void shape(double xi, double eta, std::array<double, 4>& n,
    std::array<double, 4>& dx, std::array<double, 4>& dy)
{
    n = {0.25 * (1 - xi) * (1 - eta), 0.25 * (1 + xi) * (1 - eta),
         0.25 * (1 + xi) * (1 + eta), 0.25 * (1 - xi) * (1 + eta)};
    dx = {-0.25 * (1 - eta), 0.25 * (1 - eta),
           0.25 * (1 + eta), -0.25 * (1 + eta)};
    dy = {-0.25 * (1 - xi), -0.25 * (1 + xi),
           0.25 * (1 + xi), 0.25 * (1 - xi)};
}

BMatrix bMatrix(const std::array<Node, 4>& p, double xi, double eta,
    double& radius, double& det)
{
    std::array<double, 4> n{}, dx{}, dy{};
    shape(xi, eta, n, dx, dy);
    double rXi = 0.0, rEta = 0.0, zXi = 0.0, zEta = 0.0;
    radius = 0.0;
    for (int i = 0; i < 4; ++i) {
        radius += n[i] * p[i].r;
        rXi += dx[i] * p[i].r;
        rEta += dy[i] * p[i].r;
        zXi += dx[i] * p[i].z;
        zEta += dy[i] * p[i].z;
    }
    det = rXi * zEta - rEta * zXi;
    if (radius <= 0.0 || det <= 0.0) {
        throw std::runtime_error("Elemento axisimetrico degenerado.");
    }
    BMatrix b{};
    for (int i = 0; i < 4; ++i) {
        const double dr = (zEta * dx[i] - zXi * dy[i]) / det;
        const double dz = (-rEta * dx[i] + rXi * dy[i]) / det;
        b[0][2 * i] = dr;
        b[1][2 * i + 1] = dz;
        b[2][2 * i] = n[i] / radius;
        b[3][2 * i] = dz;
        b[3][2 * i + 1] = dr;
    }
    return b;
}

void solveDense(std::vector<double>& a, std::vector<double>& b, int n)
{
    for (int k = 0; k < n; ++k) {
        int pivot = k;
        double largest = std::abs(a[static_cast<std::size_t>(k) * n + k]);
        for (int i = k + 1; i < n; ++i) {
            const double v = std::abs(a[static_cast<std::size_t>(i) * n + k]);
            if (v > largest) {
                largest = v;
                pivot = i;
            }
        }
        if (largest < 1.0e-20) {
            throw std::runtime_error("Matriz de rigidez singular.");
        }
        if (pivot != k) {
            for (int j = k; j < n; ++j) {
                std::swap(a[static_cast<std::size_t>(k) * n + j],
                    a[static_cast<std::size_t>(pivot) * n + j]);
            }
            std::swap(b[k], b[pivot]);
        }
        const double diag = a[static_cast<std::size_t>(k) * n + k];
        for (int i = k + 1; i < n; ++i) {
            const std::size_t row = static_cast<std::size_t>(i) * n;
            const double factor = a[row + k] / diag;
            a[row + k] = 0.0;
            for (int j = k + 1; j < n; ++j) {
                a[row + j] -= factor * a[static_cast<std::size_t>(k) * n + j];
            }
            b[i] -= factor * b[k];
        }
    }
    for (int i = n - 1; i >= 0; --i) {
        double value = b[i];
        for (int j = i + 1; j < n; ++j) {
            value -= a[static_cast<std::size_t>(i) * n + j] * b[j];
        }
        b[i] = value / a[static_cast<std::size_t>(i) * n + i];
    }
}

Model solveAxisymmetric(int nr, int nz, double r0, double r1,
    double youngs, double nu,
    const std::function<double(double)>& innerLoad,
    const std::function<double(double)>& innerAxialLoad,
    const std::function<double(double)>& outerLoad,
    const std::function<double(double)>& pz,
    const std::function<double(double)>& density)
{
    Model model;
    const int row = nr + 1;
    model.nodes.reserve(static_cast<std::size_t>(row) * (nz + 1));
    for (int j = 0; j <= nz; ++j) {
        for (int i = 0; i <= nr; ++i) {
            model.nodes.push_back({r0 + (r1 - r0) * i / nr,
                greenHeight * j / nz});
        }
    }
    model.elements.reserve(static_cast<std::size_t>(nr) * nz);
    for (int j = 0; j < nz; ++j) {
        for (int i = 0; i < nr; ++i) {
            const int n0 = j * row + i;
            model.elements.push_back({{n0, n0 + 1, n0 + row + 1, n0 + row}, j});
        }
    }

    const int dofs = static_cast<int>(2 * model.nodes.size());
    std::vector<double> stiffness(static_cast<std::size_t>(dofs) * dofs, 0.0);
    std::vector<double> force(dofs, 0.0);
    const DMatrix d = elasticity(youngs, nu);
    const double g = 1.0 / std::sqrt(3.0);
    const std::array<double, 2> gp = {-g, g};

    for (const Element& e : model.elements) {
        std::array<Node, 4> p{};
        for (int k = 0; k < 4; ++k) p[k] = model.nodes[e.node[k]];
        for (double xi : gp) {
            for (double eta : gp) {
                double r = 0.0, det = 0.0;
                const BMatrix b = bMatrix(p, xi, eta, r, det);
                const double w = 2.0 * pi * r * det;
                for (int a = 0; a < 8; ++a) {
                    const int ia = 2 * e.node[a / 2] + a % 2;
                    for (int c = 0; c < 8; ++c) {
                        const int ic = 2 * e.node[c / 2] + c % 2;
                        double v = 0.0;
                        for (int m = 0; m < 4; ++m)
                            for (int n = 0; n < 4; ++n)
                                v += b[m][a] * d[m][n] * b[n][c];
                        stiffness[static_cast<std::size_t>(ia) * dofs + ic] += v * w;
                    }
                }
            }
        }
    }

    for (int j = 0; j < nz; ++j) {
        const double z0 = greenHeight * j / nz;
        const double z1 = greenHeight * (j + 1) / nz;
        const double dz = z1 - z0;
        for (double xi : gp) {
            const double n0 = 0.5 * (1.0 - xi);
            const double n1 = 0.5 * (1.0 + xi);
            const double z = n0 * z0 + n1 * z1;
            const double scale = 2.0 * pi * dz / 2.0;
            const int inner0 = j * row;
            const int inner1 = (j + 1) * row;
            const int outer0 = inner0 + nr;
            const int outer1 = inner1 + nr;
            force[2 * inner0] += n0 * innerLoad(z) * r0 * scale;
            force[2 * inner1] += n1 * innerLoad(z) * r0 * scale;
            force[2 * inner0 + 1] += n0 * innerAxialLoad(z) * r0 * scale;
            force[2 * inner1 + 1] += n1 * innerAxialLoad(z) * r0 * scale;
            force[2 * outer0] -= n0 * outerLoad(z) * r1 * scale;
            force[2 * outer1] -= n1 * outerLoad(z) * r1 * scale;
        }
    }

    const int anchor = 2 * nr + 1;
    for (int j = 0; j < dofs; ++j) {
        stiffness[static_cast<std::size_t>(anchor) * dofs + j] = 0.0;
        stiffness[static_cast<std::size_t>(j) * dofs + anchor] = 0.0;
    }
    stiffness[static_cast<std::size_t>(anchor) * dofs + anchor] = 1.0;
    force[anchor] = 0.0;
    solveDense(stiffness, force, dofs);

    for (const Element& e : model.elements) {
        std::array<Node, 4> p{};
        for (int k = 0; k < 4; ++k) p[k] = model.nodes[e.node[k]];
        double r = 0.0, det = 0.0;
        const BMatrix b = bMatrix(p, 0.0, 0.0, r, det);
        std::array<double, 4> strain{}, stress{};
        for (int m = 0; m < 4; ++m) {
            for (int a = 0; a < 8; ++a) {
                const int global = 2 * e.node[a / 2] + a % 2;
                strain[m] += b[m][a] * force[global];
            }
        }
        for (int m = 0; m < 4; ++m)
            for (int n = 0; n < 4; ++n)
                stress[m] += d[m][n] * strain[n];

        const double sr = stress[0], sz = stress[1], st = stress[2];
        const double trz = stress[3];
        const double radius = 0.25 * (p[0].r + p[1].r + p[2].r + p[3].r);
        const double z = greenHeight * (e.iz + 0.5) / nz;
        const double halfDiff = 0.5 * (sr - sz);
        const double root = std::sqrt(halfDiff * halfDiff + trz * trz);
        const double s1 = std::max(st, 0.5 * (sr + sz) + root);
        const double s3 = std::min(st, 0.5 * (sr + sz) - root);
        const double vm = std::sqrt(0.5 * (std::pow(sr - sz, 2) +
            std::pow(sz - st, 2) + std::pow(st - sr, 2)) + 3.0 * trz * trz);
        const double localPz = pz(z);
        model.result.push_back({radius, z, localPz, innerLoad(z),
            outerLoad(z), density(localPz), sr, sz, st, trz, vm, s1, s3});
    }
    return model;
}

double wcSafetyFactor(const Model& model)
{
    double largestIndex = 0.0;
    for (const Result& r : model.result) {
        const double index = std::max(r.s1, 0.0) / wcTensile +
            std::max(-r.s3, 0.0) / wcCompressive;
        largestIndex = std::max(largestIndex, index);
    }
    return largestIndex > 0.0 ? 1.0 / largestIndex :
        std::numeric_limits<double>::infinity();
}

double maxVonMises(const Model& model)
{
    double maximum = 0.0;
    for (const Result& r : model.result) maximum = std::max(maximum, r.vm);
    return maximum;
}

void writeResults(const Model& model, const std::string& path)
{
    std::ofstream out(path);
    if (!out) throw std::runtime_error("No se pudo crear " + path);
    out << "radius_mm,depth_mm,axial_pressure_MPa,radial_pressure_MPa,"
           "contact_pressure_MPa,density,sigma_r_MPa,sigma_z_MPa,"
           "sigma_theta_MPa,tau_rz_MPa,von_mises_MPa,sigma1_MPa,sigma3_MPa\n";
    out << std::setprecision(10);
    for (const Result& r : model.result) {
        out << r.r * 1000 << ',' << r.z * 1000 << ','
            << r.pz / 1.0e6 << ',' << r.pr / 1.0e6 << ','
            << r.q / 1.0e6 << ',' << r.density << ','
            << r.sr / 1.0e6 << ',' << r.sz / 1.0e6 << ','
            << r.st / 1.0e6 << ',' << r.trz / 1.0e6 << ','
            << r.vm / 1.0e6 << ',' << r.s1 / 1.0e6 << ','
            << r.s3 / 1.0e6 << '\n';
    }
}

void writePowderField()
{
    std::ofstream out("FEM/campo_densidad_polvo.csv");
    if (!out) throw std::runtime_error("No se pudo crear FEM/campo_densidad_polvo.csv");
    out << "radius_mm,depth_mm,axial_pressure_MPa,density,green_density_g_cm3\n";
    out << std::setprecision(10);
    constexpr int nr = 12, nz = 36;
    for (int j = 0; j < nz; ++j) {
        const double z = greenHeight * (j + 0.5) / nz;
        const double pz = pressureZ(z);
        const double density = powderDensity(pz);
        for (int i = 0; i < nr; ++i) {
            const double r = powderInner + (powderOuter - powderInner) *
                (i + 0.5) / nr;
            out << r * 1000 << ',' << z * 1000 << ',' << pz / 1.0e6 << ','
                << density << ',' << density * 7.85 << '\n';
        }
    }
}

bool runLameCheck()
{
    constexpr int nr = 12, nz = 24;
    constexpr double testP = 1.0e6;
    const auto zero = [](double) { return 0.0; };
    const auto constant = [](double) { return testP; };
    const Model test = solveAxisymmetric(nr, nz, dieInner, dieOuter,
        wcE, wcNu, constant, zero, zero, zero, zero);
    const double targetR = dieInner + (dieOuter - dieInner) / (2.0 * nr);
    const double targetZ = greenHeight / 2.0;
    const Result* near = nullptr;
    double distance = std::numeric_limits<double>::max();
    for (const Result& r : test.result) {
        if (r.r < dieInner + 1.01 * (dieOuter - dieInner) / nr &&
            std::abs(r.z - targetZ) < distance) {
            near = &r;
            distance = std::abs(r.z - targetZ);
        }
    }
    const auto [analytic, radial] = lame(testP, 0.0, dieInner, dieOuter, targetR);
    const double error = std::abs(near->st - analytic) / std::abs(analytic);
    std::cout << "Control Lamé: sigma_theta FEM=" << near->st / 1.0e6
        << " MPa; analitica=" << analytic / 1.0e6 << " MPa; error="
        << error * 100.0 << "%\n";
    return error < 0.08 && std::isfinite(radial);
}

void runProduction()
{
    constexpr int nr = 16, nz = 36;
    const auto pz = [](double z) { return pressureZ(z); };
    const auto pr = [](double z) { return kr * pressureZ(z); };
    const auto q = [](double z) { return contactPressure(kr * pressureZ(z)); };
    const auto wallShear = [](double z) {
        const double direction = z < greenHeight / 2.0 ? 1.0 : -1.0;
        return direction * wallFriction * kr * pressureZ(z);
    };
    const auto density = [](double p) { return powderDensity(p); };
    const auto zero = [](double) { return 0.0; };

    const Model wcOperation = solveAxisymmetric(nr, nz, dieInner, dieOuter,
        wcE, wcNu, pr, wallShear, q, pz, density);
    const double qAssembly = contactPressure(0.0);
    const auto assemblyQ = [qAssembly](double) { return qAssembly; };
    const Model wcAssembly = solveAxisymmetric(nr, nz, dieInner, dieOuter,
        wcE, wcNu, zero, zero, assemblyQ, zero, zero);
    const Model d2Operation = solveAxisymmetric(nr, nz, dieOuter, sleeveOuter,
        d2E, d2Nu, q, zero, zero, pz, density);
    const Model d2Assembly = solveAxisymmetric(nr, nz, dieOuter, sleeveOuter,
        d2E, d2Nu, assemblyQ, zero, zero, zero, zero);

    writeResults(wcOperation, "FEM/resultados_compactacion.csv");
    writePowderField();
    writeResults(d2Operation, "FEM/resultados_zuncho.csv");

    double pMin = std::numeric_limits<double>::max();
    double pMax = 0.0, dMin = 1.0, dMax = 0.0;
    double densitySum = 0.0;
    for (const Result& r : wcOperation.result) {
        pMin = std::min(pMin, r.q);
        pMax = std::max(pMax, r.q);
        dMin = std::min(dMin, r.density);
        dMax = std::max(dMax, r.density);
        densitySum += r.density;
    }
    const double meanDensity = densitySum / wcOperation.result.size();
    std::cout << std::fixed << std::setprecision(3)
        << "Mallas: WC " << nr << " x " << nz << " (" << wcOperation.elements.size()
        << " elementos); D2 " << d2Operation.elements.size() << " elementos.\n"
        << "Densidad relativa estimada por Heckel-Janssen: "
        << dMin << " a " << dMax << "; promedio=" << meanDensity
        << " (K diseno=" << designK() << " GPa^-1).\n"
        << "Presion radial del polvo: " << pr(greenHeight / 2) / 1.0e6
        << " a " << pr(0.0) / 1.0e6 << " MPa; interferencia diametral: "
        << diametralInterference * 1000 << " mm.\n"
        << "Friccion axial pared-polvo maxima: "
        << wallFriction * pr(0.0) / 1.0e6 << " MPa.\n"
        << "Contacto zuncho-matriz en operacion: " << pMin / 1.0e6
        << " a " << pMax / 1.0e6 << " MPa; ensamblaje: "
        << qAssembly / 1.0e6 << " MPa.\n"
        << "WC: von Mises max=" << maxVonMises(wcOperation) / 1.0e6
        << " MPa; FS Coulomb-Mohr (ensamble/operacion)="
        << wcSafetyFactor(wcAssembly) << " / " << wcSafetyFactor(wcOperation) << ".\n"
        << "D2: von Mises max (operacion)=" << maxVonMises(d2Operation) / 1.0e6
        << " MPa; FS (ensamble/operacion)="
        << d2Yield / maxVonMises(d2Assembly) << " / "
        << d2Yield / maxVonMises(d2Operation) << ".\n"
        << "Archivos: FEM/campo_densidad_polvo.csv, "
        << "FEM/resultados_compactacion.csv, FEM/resultados_zuncho.csv\n";
}

} // namespace

int main()
{
    try {
        if (!runLameCheck()) {
            std::cerr << "La comprobacion contra Lamé excedio el 8%.\n";
            return 1;
        }
        runProduction();
    } catch (const std::exception& e) {
        std::cerr << "Error FEM: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
