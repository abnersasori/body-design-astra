#pragma once

// Panel Comparar. Solo prepara entradas, ejecuta AstraVital y lee sus salidas.
// El reloj y el estado pertenecen a cada ensayo y nunca al mundo activo.
#include "AstraModelo.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace AstraContraste {

inline constexpr int NCasos = 9, NMedidas = 3, NSeries = 3;
inline constexpr double Duracion = 60., Intervalo = .2, Preparacion = 60.;
inline constexpr double InicioB = 6., FinB = 12., InicioC = 30., FinC = 36.;
inline constexpr int NPuntos = 301;

enum class EMedida {
    Ventilacion, Resistencia, PresionCO2, PresionO2, Saturacion, Entrega, Contenido,
    Gasto, Filtrado, UsoMuscular, OfertaMuscular, Cobertura, SatVenosa, Bicarbonato,
    Acidez, FlujoCoronario, OfertaCoronaria, UsoCardiaco, UsoTotal, ProduccionCO2
};
struct FMedida {
    const wchar_t* Nombre;
    const wchar_t* Unidad;
    int Decimales;
    EMedida Campo;
};
struct FCaso {
    const wchar_t *Clave, *Titulo, *Capitulo, *Pregunta, *Lectura, *Limite;
    const wchar_t *Entrada, *Unidad;
    double Minimo, Maximo, Basal, Alterada, Parcial;
    int Decimales;
    std::array<FMedida, NMedidas> Medidas;
};
struct FSerie {
    double Entrada = 0.;
    std::array<double, NMedidas> Valor{};
};
struct FMuestra {
    double Segundos = 0.;
    std::array<FSerie, NSeries> Grupo{}; // 0 referencia A, 1 cambio B, 2 cambio parcial C.
};
struct FResultado {
    int Indice = 0;
    double Parcial = 0.;
    std::array<FMuestra, NPuntos> Puntos{};
};

namespace Detalle {
inline constexpr int Hz = 100, Salto = 20, Previos = 6000;
static_assert((NPuntos - 1) * Salto == int(Duracion * Hz));
static_assert(Previos == int(Preparacion * Hz) && Salto == int(Intervalo * Hz));
inline constexpr FMedida Vent{L"Ventilación alveolar", L"L/min", 2, EMedida::Ventilacion};
inline constexpr FMedida Sat{L"Saturación arterial", L"%", 1, EMedida::Saturacion};
inline constexpr FMedida DO2{L"Entrega total de O₂", L"mL/min", 0, EMedida::Entrega};
inline constexpr FMedida Uso{L"Consumo muscular de O₂", L"mL/min", 1, EMedida::UsoMuscular};
inline constexpr FMedida TFG{L"Filtrado glomerular", L"mL/min", 1, EMedida::Filtrado};

inline constexpr FCaso Lista[] = {
    {L"radio", L"Calibre bronquial", L"p_bronquio",
     L"¿Cómo cambia el aire que llega a los alvéolos al estrechar un bronquio?",
     L"Al reducir el radio aumenta la resistencia. La ventilación tarda en cambiar porque se calcula a partir de respiraciones completas.",
     L"Una sola vía resume ambos pulmones. El porcentaje del radio no mide el área abierta ni la gravedad de la bronquitis.",
     L"Radio bronquial", L"%", 60., 100., 100., 70., 85., 0,
     {{Vent, {L"Resistencia al flujo", L"cmH₂O·s/L", 2, EMedida::Resistencia},
       {L"Presión de CO₂ alveolar", L"mmHg", 1, EMedida::PresionCO2}}}},
    {L"difusion", L"Intercambio pulmonar", L"p_edema",
     L"¿Cómo cambia la entrega de oxígeno si el paso del alvéolo a la sangre se dificulta?",
     L"El modelo reduce la presión de oxígeno arterial. La saturación y la entrega responden en proporciones distintas.",
     L"El factor de intercambio resume la pérdida de oxigenación. No mide líquido pulmonar ni reproduce el edema completo.",
     L"Intercambio de O₂", L"%", 50., 100., 100., 50., 75., 0,
     {{{L"Presión de O₂ arterial", L"mmHg", 1, EMedida::PresionO2}, Sat, DO2}}},
    {L"hb", L"Hemoglobina", L"m_anemia",
     L"¿Puede mantenerse la saturación aunque la sangre lleve menos oxígeno?",
     L"Con menos hemoglobina quedan menos sitios de unión. El contenido y la entrega disminuyen aunque la saturación apenas cambie.",
     L"Se fija la capacidad de bombeo. El cambio de hemoglobina se comprime en el tiempo y no representa una intervención.",
     L"Hemoglobina", L"g/dL", 7., 16., 15., 8., 11.5, 1,
     {{DO2, {L"Contenido arterial de O₂", L"mL/dL", 2, EMedida::Contenido}, Sat}}},
    {L"bomba", L"Capacidad de bombeo", L"m_bomba",
     L"¿Qué ocurre con el filtrado renal cuando el corazón impulsa menos sangre?",
     L"En este modelo la bomba afecta al flujo y a la presión. El filtrado se conserva dentro de un intervalo y después disminuye.",
     L"El porcentaje gradúa la limitación del modelo. No representa la fracción de eyección. Las válvulas quedan fuera de esta prueba.",
     L"Fallo de bomba", L"%", 0., 100., 0., 90., 45., 0,
     {{{L"Gasto cardíaco", L"L/min", 2, EMedida::Gasto}, DO2, TFG}}},
    {L"trabajo", L"Esfuerzo muscular", L"k_bombeo",
     L"¿Cómo responde la ventilación al aumentar el trabajo del músculo?",
     L"Al aumentar la demanda muscular cambian el aporte y el consumo de oxígeno. La ventilación se ajusta con retraso.",
     L"La bomba conserva su capacidad basal. El episodio enlazado añade un fallo de bomba. El múltiplo indica demanda relativa en el modelo.",
     L"Demanda muscular", L"×", 1., 5., 1., 5., 3., 1,
     {{Uso, {L"Aporte muscular de O₂", L"mL/min", 0, EMedida::OfertaMuscular}, Vent}}},
    {L"oxidacion", L"Uso muscular de oxígeno", L"m_miopatia",
     L"¿Qué ocurre con el oxígeno que vuelve por las venas si el músculo utiliza menos?",
     L"Con la misma demanda, una capacidad oxidativa menor reduce el consumo muscular. Puede quedar más oxígeno en la sangre venosa.",
     L"La cobertura estima qué parte de la demanda muscular se satisface por vía aeróbica. No mide fuerza ni producción de ATP en una célula.",
     L"Capacidad oxidativa", L"%", 35., 100., 100., 42., 71., 0,
     {{Uso, {L"Demanda cubierta", L"%", 1, EMedida::Cobertura},
       {L"Saturación venosa", L"%", 1, EMedida::SatVenosa}}}},
    {L"renal", L"Función renal", L"r_anemia",
     L"¿Qué relación aparece entre la filtración, el bicarbonato y el pH?",
     L"El mismo ajuste reduce el filtrado y el bicarbonato. El pH también depende del dióxido de carbono y puede variar al cambiar la ventilación.",
     L"La hemoglobina se mantiene fija. Este índice no es una medida clínica de reserva renal ni reproduce el tiempo de una enfermedad crónica.",
     L"Deterioro renal", L"%", 0., 100., 0., 80., 40., 0,
     {{TFG, {L"Bicarbonato", L"mmol/L", 1, EMedida::Bicarbonato}, {L"pH", L"", 2, EMedida::Acidez}}}},
    {L"isquemia", L"Riego del corazón", L"c_isquemia",
     L"¿En qué momento el aporte de oxígeno limita el consumo del miocardio?",
     L"El aporte desciende al reducir el riego. Al principio el músculo cardíaco extrae una proporción mayor y conserva su consumo.",
     L"El índice modifica la distribución del flujo. No mide obstrucción de una arteria ni simula un coágulo, daño irreversible o reperfusión clínica.",
     L"Limitación coronaria", L"%", 0., 100., 0., 100., 50., 0,
     {{{L"Flujo al miocardio", L"mL/min", 1, EMedida::FlujoCoronario},
       {L"Aporte de O₂ al corazón", L"mL/min", 1, EMedida::OfertaCoronaria},
       {L"Consumo cardíaco de O₂", L"mL/min", 1, EMedida::UsoCardiaco}}}},
    {L"tiroides", L"Actividad tiroidea", L"v_endocrino_hipo",
     L"¿Cómo cambia el consumo de oxígeno si baja la actividad metabólica?",
     L"Una señal tiroidea menor reduce la demanda muscular y digestiva. La producción estimada de dióxido de carbono sigue al consumo con retraso.",
     L"Se modifica un factor metabólico. No se calculan concentraciones hormonales, daño glandular ni la duración del hipotiroidismo.",
     L"Actividad tiroidea", L"%", 60., 100., 100., 60., 80., 0,
     {{{L"Consumo total de O₂", L"mL/min", 1, EMedida::UsoTotal}, Uso,
       {L"Producción de CO₂", L"mL/min", 1, EMedida::ProduccionCO2}}}}
};
static_assert(sizeof(Lista)/sizeof(Lista[0]) == NCasos);

using FAjuste = AstraVital::FAjuste;
struct FSelector { double FAjuste::* Campo; double Escala; };
inline constexpr FSelector Selectores[] = {
    {&FAjuste::radio, 100.}, {&FAjuste::difusion, 100.}, {&FAjuste::hb, 1.},
    {&FAjuste::bomba, 100.}, {&FAjuste::esfuerzo, 1.}, {&FAjuste::oxidacion, 100.},
    {&FAjuste::nefropatia, 100.}, {&FAjuste::isquemia, 100.}, {&FAjuste::tiroides, 100.}
};
static_assert(sizeof(Selectores)/sizeof(Selectores[0]) == NCasos);
inline constexpr int IndiceValido(int i) { return i >= 0 && i < NCasos ? i : 0; }
inline double Tiempo(double s) { return std::isfinite(s) ? std::clamp(s, 0., Duracion) : 0.; }
inline double Tramo(double s, double t0, double t1, double a, double b) {
    if (s <= t0) return a;
    if (s >= t1) return b;
    const double u = (s - t0) / (t1 - t0);
    return a + (b - a) * (u * u * (3. - 2. * u));
}
} // namespace Detalle

inline constexpr const FCaso& Caso(int i) { return Detalle::Lista[Detalle::IndiceValido(i)]; }

// El control general tiene el dominio Minimo..Maximo. C solo puede recorrer el tramo B..A.
inline double LimitarParcial(int i, double valor) {
    const auto& c = Caso(i);
    if (!std::isfinite(valor)) return c.Parcial;
    return c.Basal <= c.Alterada ? std::clamp(valor, c.Basal, c.Alterada)
                                 : std::clamp(valor, c.Alterada, c.Basal);
}
inline double EntradaEn(int i, int grupo, double segundos, double parcial) {
    const auto& c = Caso(i);
    if (grupo != 1 && grupo != 2) return c.Basal;
    const double s = Detalle::Tiempo(segundos);
    if (grupo == 2 && s > InicioC)
        return Detalle::Tramo(s, InicioC, FinC, c.Alterada, LimitarParcial(i, parcial));
    return Detalle::Tramo(s, InicioB, FinB, c.Basal, c.Alterada);
}
inline AstraVital::FAjuste Condicion(int i, double entrada) {
    const auto& c = Caso(i);
    const auto& sel = Detalle::Selectores[Detalle::IndiceValido(i)];
    AstraVital::FAjuste a{};
    a.*(sel.Campo) = (std::isfinite(entrada) ? std::clamp(entrada, c.Minimo, c.Maximo) : c.Basal) / sel.Escala;
    return a;
}
inline double Leer(EMedida campo, const AstraVital::FCuadro& f) {
    const auto& p = f.pulmon.datos;
    const auto& t = f.tejidos.datos;
    const auto& r = f.rinon.datos;
    switch (campo) {
    case EMedida::Ventilacion: return p.VA;
    case EMedida::Resistencia: return p.R;
    case EMedida::PresionCO2: return p.PCO2;
    case EMedida::PresionO2: return p.PaO2;
    case EMedida::Saturacion: return 100. * p.Sat;
    case EMedida::Entrega: return f.sangre.datos.entrega;
    case EMedida::Contenido: return f.sangre.datos.arterial;
    case EMedida::Gasto: return f.corazon.datos.gasto;
    case EMedida::Filtrado: return r.filtrado;
    case EMedida::UsoMuscular: return t.musculo.consumo;
    case EMedida::OfertaMuscular: return t.musculo.oferta;
    case EMedida::Cobertura: return 100. * t.suministroATP;
    case EMedida::SatVenosa: return 100. * t.satVenosa;
    case EMedida::Bicarbonato: return r.HCO3;
    case EMedida::Acidez: return r.ph;
    case EMedida::FlujoCoronario: return t.miocardio.mlMin;
    case EMedida::OfertaCoronaria: return t.miocardio.oferta;
    case EMedida::UsoCardiaco: return t.miocardio.consumo;
    case EMedida::UsoTotal: return t.consumo;
    case EMedida::ProduccionCO2: return f.siguiente.datos.VCO2;
    }
    return 0.;
}

// Referencia común de la cabecera original. No se realimenta el motor valvular del mundo.
inline void Calcular(FResultado& out, int i, double parcial) {
    i = Detalle::IndiceValido(i);
    const auto& c = Caso(i);
    out.Indice = i;
    out.Parcial = LimitarParcial(i, parcial);
    constexpr double dt = 1. / Detalle::Hz;
    const AstraVital::FEntradaHemodinamica base{};
    const AstraVital::FAjuste basal{};
    std::array<AstraVital::FSistema, NSeries> grupo{};
    for (int k = 0; k < Detalle::Previos; ++k) grupo[0].Paso(dt, basal, base);
    grupo[1] = grupo[0];
    grupo[2] = grupo[0];
    for (int k = 0; k <= (NPuntos - 1) * Detalle::Salto; ++k) {
        const double s = double(k) / Detalle::Hz;
        for (int g = 0; g < NSeries; ++g) {
            const double entrada = EntradaEn(i, g, s, out.Parcial);
            if (k > 0) grupo[g].Paso(dt, Condicion(i, entrada), base);
            if (k % Detalle::Salto != 0) continue;
            auto& punto = out.Puntos[k / Detalle::Salto];
            punto.Segundos = s;
            auto& traza = punto.Grupo[g];
            traza.Entrada = entrada;
            for (int j = 0; j < NMedidas; ++j)
                traza.Valor[j] = Leer(c.Medidas[j].Campo, grupo[g].salidas);
        }
    }
}
inline void Calcular(FResultado& out, int i) { Calcular(out, i, Caso(i).Parcial); }

// El cursor encaja en la muestra observada más próxima. No interpola entre resultados.
inline int PuntoEn(double segundos) {
    return int(std::floor(Detalle::Tiempo(segundos) * (Detalle::Hz / Detalle::Salto) + .5));
}
inline FMuestra En(const FResultado& resultado, double segundos) {
    return resultado.Puntos[PuntoEn(segundos)];
}

} // namespace AstraContraste
