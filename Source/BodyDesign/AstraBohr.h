#pragma once
#include <cmath>
#include <limits>

// Equilibrio de O2 en hemoglobina de sangre humana adulta. Uso educativo.
// Dash, Korman y Bassingthwaighte (2016), tabla 1 y ecuaciones 6, 9a, 10 y 11.
// https://doi.org/10.1007/s00421-015-3228-3
// El pH se refiere al INTERIOR del eritrocito. El modelo no utiliza coordenadas PDB.
namespace AstraBohr
{
    inline constexpr double PHReferencia = 7.24;
    inline constexpr double PHMin = 7.04;
    inline constexpr double PHMax = 7.44;
    inline constexpr double PO2Min = 0.0;        // mmHg
    inline constexpr double PO2Max = 120.0;      // mmHg
    inline constexpr double Temperatura = 37.0;  // grados Celsius
    inline constexpr double PCO2 = 40.0;         // mmHg
    inline constexpr double DPG = 4.65;          // 2,3-BPG eritrocitario, mmol/L

    // Referencia humana. Solo para la curva basal. Valores tabulados de
    // Severinghaus (1979, tabla 1, revisión del autor), no muestras de un paciente.
    // https://www.nickalls.org/dick/papers/anes/JWSrevised2007.pdf
    struct FPunto
    {
        double PO2;         // mmHg, eje horizontal
        double Porcentaje;  // % de saturación, eje vertical
    };
    inline constexpr FPunto Referencia[] = {
        {1., 0.60}, {10., 9.58}, {20., 32.12}, {26., 48.27}, {28., 53.16},
        {40., 74.69}, {60., 90.85}, {100., 97.49}, {120., 98.21}
    };

    // Sangre canina. Tabla I, experimento V. Filas originales ordenadas por
    // PCO2, sin suponer un orden temporal ni idéntica PO2. El contenido
    // excluye el oxígeno disuelto en plasma. No es un porcentaje de saturación.
    // https://doi.org/10.1111/j.1748-1716.1904.tb01382.x
    // https://www1.udel.edu/chem/white/C342/Bohr%281904%29.html
    struct FObservacion
    {
        int Fila;
        double PCO2;        // mmHg, eje horizontal
        double PO2;         // mmHg, anotación para cada punto
        double O2Por100;    // mL de O2 por 100 mL de sangre, eje vertical
    };
    inline constexpr FObservacion Bohr1904[] = {
        {3, 10.6, 12.2, 4.71},
        {4, 28.3, 12.3, 3.02},
        {2, 54.3, 12.1, 2.14}
    };

    // Ventana didáctica inclusiva. Un valor no finito o fuera de ella devuelve
    // false aquí y NaN en el cálculo. No se extrapolan los polinomios.
    [[nodiscard]] constexpr bool EnRango(double po2, double ph) noexcept
    {
        return po2 >= PO2Min && po2 <= PO2Max && ph >= PHMin && ph <= PHMax;
    }

    // Presión parcial de O2 para una ocupación del 50 % de los sitios, en mmHg.
    [[nodiscard]] constexpr double P50(double ph) noexcept
    {
        if (!EnRango(PO2Min, ph)) return std::numeric_limits<double>::quiet_NaN();
        const double delta = ph - PHReferencia;
        // En la ecuación 10 los tres factores restantes valen uno.
        return 26.8 + delta * (-25.535 + delta * (10.646 - 1.764 * delta));
    }

    // Porcentaje de sitios de hemoglobina ocupados por O2 en equilibrio [0,100].
    // No expresa el contenido de O2, el caudal ni la extracción por un tejido.
    [[nodiscard]] inline double Saturacion(double po2, double ph) noexcept
    {
        if (!EnRango(po2, ph)) return std::numeric_limits<double>::quiet_NaN();
        if (po2 == 0.0) return 0.0;
        const double nHill = 2.82 - 1.20 * std::pow(10.0, -po2 / 29.25);
        const double razon = std::pow(po2 / P50(ph), nHill);
        return (100.0 * razon) / (1.0 + razon);
    }
}

