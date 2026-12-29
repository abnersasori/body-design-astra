#pragma once
#include <cmath>
#include <limits>

// Equilibrio educativo del sistema CO2 / HCO3- en plasma arterial a 37 °C.
// Henderson-Hasselbalch con pK aparente y solubilidad aproximados.
// https://pmc.ncbi.nlm.nih.gov/articles/PMC4666298/  (ecuación 4)
// No es un gasómetro, una regla diagnóstica ni un simulador farmacológico.
namespace AstraBicarbonato
{
    inline constexpr double Temperatura = 37.;    // °C
    inline constexpr double PK = 6.1;              // adimensional
    inline constexpr double Solubilidad = .03;    // mmol/(L·mmHg)
    inline constexpr double PresionMin = 28.;     // PaCO2 en mmHg
    inline constexpr double PresionMax = 54.;
    inline constexpr double PresionBase = 40.;
    inline constexpr double BicarbonatoMin = 16.; // HCO3- en mmol/L de plasma
    inline constexpr double BicarbonatoMax = 32.;
    inline constexpr double BicarbonatoBase = 24.;

    // Marcadores externos. No se usan como pH del plasma en las inversas.
    inline constexpr double PHEritrocito = 7.24; // Referencia intracelular de Dash (2016).
    inline constexpr double PHGastrico = 1.70;   // Mediana basal de 24 h en un grupo, PMID 9305485.

    [[nodiscard]] constexpr bool EnRango(double paco2, double hco3) noexcept
    {
        return paco2 >= PresionMin && paco2 <= PresionMax &&
               hco3 >= BicarbonatoMin && hco3 <= BicarbonatoMax;
    }

    [[nodiscard]] constexpr double CO2Disuelto(double paco2) noexcept
    {
        if (!EnRango(paco2, BicarbonatoBase)) return std::numeric_limits<double>::quiet_NaN();
        return Solubilidad * paco2; // mmol/L de CO2 disuelto en plasma
    }

    [[nodiscard]] constexpr double Cociente(double paco2, double hco3) noexcept
    {
        if (!EnRango(paco2, hco3)) return std::numeric_limits<double>::quiet_NaN();
        return hco3 / CO2Disuelto(paco2); // adimensional
    }

    [[nodiscard]] inline double PH(double paco2, double hco3) noexcept
    {
        if (!EnRango(paco2, hco3)) return std::numeric_limits<double>::quiet_NaN();
        return PK + std::log10(Cociente(paco2, hco3));
    }

    namespace Detalle
    {
        // Ajuste exclusivo de errores de redondeo junto a los límites del panel.
        // Permite invertir PH() en una esquina y volver a pasar EnRango().
        [[nodiscard]] inline double Borde(double valor, double bajo, double alto) noexcept
        {
            constexpr double tolerancia = 1.e-11;
            if (std::abs(valor - bajo) < tolerancia) return bajo;
            if (std::abs(valor - alto) < tolerancia) return alto;
            return valor;
        }
    }

    // Inversas para rectas de pH constante. El dato de entrada independiente
    // debe estar en la ventana y el pH de trazado en [6.9,7.8]. Un resultado
    // exterior conserva la pendiente. Recortar la RECTA, no sus extremos.
    [[nodiscard]] inline double Bicarbonato(double ph, double paco2) noexcept
    {
        if (!(ph >= 6.9 && ph <= 7.8 && EnRango(paco2, BicarbonatoBase)))
            return std::numeric_limits<double>::quiet_NaN();
        const double valor = CO2Disuelto(paco2) * std::pow(10., ph - PK);
        return Detalle::Borde(valor, BicarbonatoMin, BicarbonatoMax);
    }

    [[nodiscard]] inline double Presion(double ph, double hco3) noexcept
    {
        if (!(ph >= 6.9 && ph <= 7.8 && EnRango(PresionBase, hco3)))
            return std::numeric_limits<double>::quiet_NaN();
        const double valor = hco3 / (Solubilidad * std::pow(10., ph - PK));
        return Detalle::Borde(valor, PresionMin, PresionMax);
    }

    // González y colaboradores (2018), tabla 2. Nueve filas dentro del rango
    // observado de 44,2 a 68,8 mmHg. Regresiones de grupo en 28 personas con
    // hipercapnia crónica estable. Límites de predicción del 95 % para cada
    // variable por separado. No son nueve sujetos ni nueve momentos sucesivos.
    // https://pmc.ncbi.nlm.nih.gov/articles/PMC6127438/
    struct FPrediccion
    {
        double PaCO2;                     // mmHg
        double HCO3, HCO3Inf, HCO3Sup;    // mEq/L, equivalentes a mmol/L para HCO3-
        double PH, PHInf, PHSup;          // pH arterial de la regresión publicada
    };
    inline constexpr FPrediccion Cronica[] = {
        {45., 26.2, 24.1, 28.2, 7.38, 7.35, 7.41},
        {46., 26.6, 24.6, 28.7, 7.38, 7.35, 7.41},
        {47., 27.1, 25.1, 29.1, 7.38, 7.35, 7.41},
        {48., 27.6, 25.6, 29.6, 7.38, 7.35, 7.41},
        {49., 28.1, 26.1, 30.0, 7.38, 7.35, 7.41},
        {50., 28.5, 26.6, 30.5, 7.38, 7.35, 7.40},
        {51., 29.0, 27.0, 31.0, 7.37, 7.35, 7.40},
        {52., 29.5, 27.5, 31.5, 7.37, 7.34, 7.40},
        {53., 30.0, 28.0, 31.9, 7.37, 7.34, 7.40}
    };

    struct FIntervalo { double Valor, Inf, Sup; };

    // Ejemplo aislado de compensación de una acidosis metabólica simple.
    // Regla de Winter a HCO3- = 16 mmol/L, 1,5 × 16 + 8 ± 2 mmHg.
    // Es una aproximación empírica. No es un intervalo de confianza.
    inline constexpr FIntervalo VentilacionMetabolica{32., 30., 34.};

    // DIABOLO (2016), comparación entre grupos en ventilación invasiva.
    // Acetazolamida menos placebo e IC del 95 %. No aplicar al punto del panel.
    // https://pubmed.ncbi.nlm.nih.gov/26836730/
    inline constexpr FIntervalo CambioDiario{-.8, -1.2, -.5};      // cambio diario de HCO3- sérico en mEq/L
    inline constexpr FIntervalo HorasVentilador{-16., -36.5, 4.}; // duración de ventilación en h
}

