#pragma once

// Anatomy Astra — MPR de TotalSegmentator, series RAS+ s0667 y s0187.
// Índices y cortes desde cero, sin cambiar la orientación de FSerie::Actualizar.
// Generado con datos_mpr.py a partir de AstraMultiplanar.h.in. C++17 sin dependencias de UE.
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cmath>

namespace AstraMpr
{
struct F3 { int X, Y, Z; };
struct FCorte { int Col, Fila, Corte; };
struct FPlano { int W, H, N; const char *Izq, *Der, *Arriba, *Abajo; };
struct FMascara
{
    const unsigned char* Datos; // Comienzo de mascaras.bin completo
    std::size_t Bytes;          // Longitud total del archivo
    int Inicio, Longitud;       // Posición y tamaño del bloque seleccionado en bytes
    F3 Origen, Tam;
};
struct FMedidas { int Pixeles[3]; double Mm2[3]; bool Dentro; };

inline constexpr double PasoMm = 1.5;
inline constexpr double AreaPixelMm2 = PasoMm * PasoMm;

namespace Detalle
{
inline bool Igual(F3 a, F3 b) noexcept
{
    return a.X == b.X && a.Y == b.Y && a.Z == b.Z;
}
inline bool Dim(F3 d) noexcept
{
    // El número total de vóxeles y todos los recuentos caben en un int de 32 bits.
    return d.X > 0 && d.Y > 0 && d.Z > 0 && d.X <= (2147483647 / d.Y) / d.Z;
}
inline bool Caja(F3 d, F3 q) noexcept
{
    return q.X >= 0 && q.Y >= 0 && q.Z >= 0 && q.X < d.X && q.Y < d.Y && q.Z < d.Z;
}
inline int Total(F3 d) noexcept { return d.X * d.Y * d.Z; }
inline int Lineal(F3 d, F3 q) noexcept { return (q.X * d.Y + q.Y) * d.Z + q.Z; }
inline bool Bloque(const FMascara& m) noexcept
{
    if (!m.Datos || m.Inicio < 0 || m.Longitud <= 0 || !Dim(m.Tam) ||
        m.Origen.X < 0 || m.Origen.Y < 0 || m.Origen.Z < 0) return false;
    const std::size_t ini = static_cast<std::size_t>(m.Inicio);
    return m.Longitud == (Total(m.Tam) - 1) / 8 + 1 &&
           ini <= m.Bytes && static_cast<std::size_t>(m.Longitud) <= m.Bytes - ini;
}
inline bool Bit(const unsigned char* datos, int i) noexcept
{
    return (datos[i >> 3] & (1u << (i & 7))) != 0;
}
inline bool Dentro(const FMascara& m, F3 q) noexcept
{
    if (q.X < m.Origen.X || q.Y < m.Origen.Y || q.Z < m.Origen.Z) return false;
    const F3 loc {q.X - m.Origen.X, q.Y - m.Origen.Y, q.Z - m.Origen.Z};
    return Caja(m.Tam, loc) && Bit(m.Datos + m.Inicio, Lineal(m.Tam, loc));
}
inline int Unos(unsigned val) noexcept
{
    val -= (val >> 1) & 0x55u;
    val = (val & 0x33u) + ((val >> 2) & 0x33u);
    return static_cast<int>((val + (val >> 4)) & 0x0fu);
}
inline int Tramo(const unsigned char* datos, int i, int n) noexcept
{
    int cuenta = 0;
    while (n && (i & 7)) { cuenta += Bit(datos, i); ++i; --n; }
    while (n >= 8) { cuenta += Unos(datos[i >> 3]); i += 8; n -= 8; }
    if (n) cuenta += Unos(datos[i >> 3] & ((1u << n) - 1u));
    return cuenta;
}
// Sólo el recorte de la pieza, en orden X,Y,Z con Z contiguo, bits LSB primero.
inline int Seccion(const FMascara& m, int p, int corte) noexcept
{
    const unsigned char* const datos = m.Datos + m.Inicio;
    const F3 d = m.Tam;
    if (p == 0)
    {
        const int z = corte - m.Origen.Z;
        if (z < 0 || z >= d.Z) return 0;
        int cuenta = 0;
        const int xy = d.X * d.Y;
        for (int i = 0; i < xy; ++i) cuenta += Bit(datos, i * d.Z + z);
        return cuenta;
    }
    if (p == 1)
    {
        const int y = corte - m.Origen.Y;
        if (y < 0 || y >= d.Y) return 0;
        int cuenta = 0;
        for (int x = 0; x < d.X; ++x)
            cuenta += Tramo(datos, (x * d.Y + y) * d.Z, d.Z);
        return cuenta;
    }
    const int x = corte - m.Origen.X;
    if (x < 0 || x >= d.X) return 0;
    return Tramo(datos, x * d.Y * d.Z, d.Y * d.Z);
}

struct FRegistro
{
    const char *Caso, *Id;
    F3 Dim;
    int Inicio, Longitud;
    F3 Origen, Tam, Punto;
};
// Centro de un cubo máximo relleno de la máscara, con desempate por centroide e IJK.
// El cubo describe geometría de la etiqueta. No es una medida de densidad en HU.
inline constexpr FRegistro Centros[] = {
    {"s0667","lung_upper_lobe_right",{295,295,454},0,151402,{145,89,314},{91,110,121},{188,135,390}},
    {"s0667","lung_middle_lobe_right",{295,295,454},151402,68172,{145,125,271},{92,76,78},{202,169,317}},
    {"s0667","lung_lower_lobe_right",{295,295,454},219574,175263,{148,74,255},{94,113,132},{204,113,310}},
    {"s0667","lung_upper_lobe_left",{295,295,454},394837,218550,{57,106,251},{94,100,186},{100,145,392}},
    {"s0667","lung_lower_lobe_left",{295,295,454},613387,150801,{51,77,253},{83,95,153},{91,110,306}},
    {"s0667","trachea",{295,295,454},764188,40145,{114,128,353},{62,70,74},{151,147,380}},
    {"s0667","heart",{295,295,454},804333,98262,{81,125,269},{106,72,103},{114,163,301}},
    {"s0667","atrial_appendage_left",{295,295,454},902595,1094,{103,141,322},{27,18,18},{114,150,330}},
    {"s0667","aorta",{295,295,454},903689,107744,{115,110,172},{52,74,224},{152,168,349}},
    {"s0667","pulmonary_vein",{295,295,454},1011433,17357,{100,116,316},{87,38,42},{133,142,345}},
    {"s0667","superior_vena_cava",{295,295,454},1028790,3273,{154,146,331},{19,26,53},{164,154,361}},
    {"s0667","inferior_vena_cava",{295,295,454},1032063,12617,{145,128,160},{31,22,148},{154,138,169}},
    {"s0667","brachiocephalic_trunk",{295,295,454},1044680,656,{143,164,385},{23,12,19},{149,170,391}},
    {"s0667","portal_vein_and_splenic_vein",{295,295,454},1045336,34594,{75,122,222},{125,54,41},{150,152,233}},
    {"s0667","kidney_left",{295,295,454},1079930,13737,{74,96,179},{37,45,66},{84,115,210}},
    {"s0667","kidney_right",{295,295,454},1093667,16792,{176,93,177},{43,44,71},{206,111,217}},
    {"s0667","urinary_bladder",{295,295,454},1110459,19701,{117,98,58},{62,82,31},{146,147,73}},
    {"s0667","liver",{295,295,454},1130160,240597,{105,88,169},{134,114,126},{195,153,268}},
    {"s0667","gallbladder",{295,295,454},1370757,2768,{180,150,186},{20,27,41},{189,163,203}},
    {"s0667","pancreas",{295,295,454},1373525,23051,{85,131,190},{89,37,56},{155,152,219}},
    {"s0667","stomach",{295,295,454},1396576,113193,{71,113,193},{107,91,93},{104,160,253}},
    {"s0667","esophagus",{295,295,454},1509769,31262,{127,122,273},{29,56,154},{140,130,350}},
    {"s0667","duodenum",{295,295,454},1541031,19710,{116,134,175},{73,36,60},{176,145,200}},
    {"s0667","colon",{295,295,454},1560741,451605,{65,82,46},{161,110,204},{203,167,148}},
    {"s0667","small_bowel",{295,295,454},2012346,247294,{81,89,77},{121,109,150},{134,166,101}},
    {"s0667","thyroid_gland",{295,295,454},2259640,4905,{132,162,407},{41,29,33},{162,179,421}},
    {"s0667","adrenal_gland_left",{295,295,454},2264545,993,{107,118,233},{19,19,22},{117,127,245}},
    {"s0667","adrenal_gland_right",{295,295,454},2265538,912,{165,112,245},{16,19,24},{173,124,258}},
    {"s0667","spleen",{295,295,454},2266450,18144,{56,96,233},{48,56,54},{71,114,262}},
    {"s0667","spinal_cord",{295,295,454},2284594,77292,{136,77,115},{19,96,339},{147,96,149}},
    {"s0667","prostate",{295,295,454},2361886,2496,{132,123,39},{32,26,24},{148,135,52}},
    {"s0667","costal_cartilages",{295,295,454},2364382,345072,{57,137,205},{182,79,192},{135,207,284}},
    {"s0667","sternum",{295,295,454},2709454,23661,{130,181,259},{43,31,142},{150,200,355}},
    {"s0667","sacrum",{295,295,454},2733115,66690,{103,63,34},{90,52,114},{175,98,122}},
    {"s0667","brachiocephalic_vein_right",{295,295,454},2799805,1247,{159,157,384},{21,19,25},{170,166,395}},
    {"s0667","common_carotid_artery_right",{295,295,454},2801052,2493,{158,168,402},{17,23,51},{170,176,425}},
    {"s0667","subclavian_artery_right",{295,295,454},2803545,2723,{160,158,396},{66,11,30},{184,165,422}},
    {"s0667","iliac_artery_right",{295,295,454},2806268,69070,{137,119,43},{74,57,131},{185,134,101}},
    {"s0667","iliac_vena_right",{295,295,454},2875338,46991,{152,113,45},{51,63,117},{170,126,138}},
    {"s0667","clavicula_right",{295,295,454},2922329,22825,{164,147,392},{111,47,35},{174,186,401}},
    {"s0667","scapula_right",{295,295,454},2945154,227205,{85,61,355},{204,110,81},{257,130,390}},
    {"s0667","femur_right",{295,295,454},3172359,35139,{196,104,0},{68,53,78},{216,137,57}},
    {"s0667","humerus_right",{295,295,454},3207498,22952,{260,109,323},{35,61,86},{280,150,386}},
    {"s0667","hip_right",{295,295,454},3230450,236756,{148,61,9},{104,116,157},{203,123,89}},
    {"s0667","iliopsoas_right",{295,295,454},3467206,184319,{162,87,26},{76,89,218},{180,117,169}},
    {"s0667","autochthon_right",{295,295,454},3651525,240529,{143,59,97},{55,98,357},{177,77,162}},
    {"s0667","gluteus_maximus_right",{295,295,454},3892054,115107,{155,59,0},{111,61,136},{185,81,27}},
    {"s0667","gluteus_medius_right",{295,295,454},4007161,71760,{199,78,55},{69,80,104},{244,117,106}},
    {"s0667","gluteus_minimus_right",{295,295,454},4078921,19926,{210,109,60},{41,54,72},{236,144,97}},
    {"s0667","rib_right_1",{295,295,454},4098847,12177,{170,149,373},{33,41,72},{186,177,392}},
    {"s0667","rib_right_2",{295,295,454},4111024,36894,{169,129,355},{52,66,86},{215,146,407}},
    {"s0667","rib_right_3",{295,295,454},4147918,68442,{170,109,331},{61,88,102},{225,146,387}},
    {"s0667","rib_right_4",{295,295,454},4216360,96954,{173,97,308},{66,104,113},{192,102,416}},
    {"s0667","rib_right_5",{295,295,454},4313314,129904,{171,88,283},{71,119,123},{237,136,357}},
    {"s0667","rib_right_6",{295,295,454},4443218,128865,{171,80,256},{71,110,132},{235,127,342}},
    {"s0667","rib_right_7",{295,295,454},4572083,134914,{169,73,240},{77,107,131},{236,121,325}},
    {"s0667","rib_right_8",{295,295,454},4706997,117936,{166,69,225},{81,91,128},{197,73,345}},
    {"s0667","rib_right_9",{295,295,454},4824933,93122,{163,67,219},{82,79,115},{195,70,325}},
    {"s0667","rib_right_10",{295,295,454},4918055,70737,{165,67,214},{76,73,102},{195,70,304}},
    {"s0667","rib_right_11",{295,295,454},4988792,33300,{164,69,218},{72,50,74},{209,77,261}},
    {"s0667","rib_right_12",{295,295,454},5022092,4080,{169,72,220},{48,17,40},{190,75,243}},
    {"s0667","brachiocephalic_vein_left",{295,295,454},5026172,3741,{120,165,375},{45,19,35},{158,175,384}},
    {"s0667","common_carotid_artery_left",{295,295,454},5029913,3870,{130,163,387},{14,33,67},{135,172,422}},
    {"s0667","subclavian_artery_left",{295,295,454},5033783,10101,{63,150,393},{78,28,37},{135,156,397}},
    {"s0667","iliac_artery_left",{295,295,454},5043884,54600,{88,119,44},{56,60,130},{112,139,109}},
    {"s0667","iliac_vena_left",{295,295,454},5098484,46826,{99,116,53},{57,62,106},{116,124,115}},
    {"s0667","clavicula_left",{295,295,454},5145310,27789,{29,149,392},{110,47,43},{128,189,407}},
    {"s0667","scapula_left",{295,295,454},5173099,108066,{9,66,352},{83,112,93},{38,135,396}},
    {"s0667","femur_left",{295,295,454},5281165,34362,{30,113,0},{69,48,83},{79,141,62}},
    {"s0667","humerus_left",{295,295,454},5315527,21033,{0,123,336},{38,54,82},{16,158,395}},
    {"s0667","hip_left",{295,295,454},5336560,227360,{50,63,12},{98,116,160},{93,126,93}},
    {"s0667","iliopsoas_left",{295,295,454},5563920,181485,{57,91,27},{74,90,218},{112,127,158}},
    {"s0667","autochthon_left",{295,295,454},5745405,241920,{89,61,94},{56,96,360},{119,70,267}},
    {"s0667","gluteus_maximus_left",{295,295,454},5987325,115830,{28,63,0},{104,66,135},{66,96,54}},
    {"s0667","gluteus_medius_left",{295,295,454},6103155,66736,{30,82,67},{64,86,97},{52,125,112}},
    {"s0667","gluteus_minimus_left",{295,295,454},6169891,17663,{47,114,69},{37,57,67},{65,141,101}},
    {"s0667","rib_left_1",{295,295,454},6187554,11868,{93,154,379},{32,43,69},{115,183,399}},
    {"s0667","rib_left_2",{295,295,454},6199422,37039,{74,133,360},{51,70,83},{99,139,437}},
    {"s0667","rib_left_3",{295,295,454},6236461,66926,{63,114,332},{57,93,101},{68,157,391}},
    {"s0667","rib_left_4",{295,295,454},6303387,90838,{58,102,307},{59,109,113},{63,141,383}},
    {"s0667","rib_left_5",{295,295,454},6394225,118078,{54,93,281},{63,119,126},{57,148,354}},
    {"s0667","rib_left_6",{295,295,454},6512303,116708,{52,86,257},{65,108,133},{57,137,338}},
    {"s0667","rib_left_7",{295,295,454},6629011,116455,{49,78,237},{67,103,135},{56,124,324}},
    {"s0667","rib_left_8",{295,295,454},6745466,104788,{46,72,219},{68,92,134},{99,75,346}},
    {"s0667","rib_left_9",{295,295,454},6850254,78854,{48,70,214},{66,81,118},{91,73,323}},
    {"s0667","rib_left_10",{295,295,454},6929108,58013,{53,71,210},{65,70,102},{88,74,298}},
    {"s0667","rib_left_11",{295,295,454},6987121,28396,{59,74,213},{61,49,76},{79,83,258}},
    {"s0667","rib_left_12",{295,295,454},7015517,2550,{77,78,230},{47,14,31},{104,80,248}},
    {"s0667","vertebrae_C5",{295,295,454},7018067,800,{132,174,444},{40,16,10},{151,182,450}},
    {"s0667","vertebrae_C6",{295,295,454},7018867,2838,{129,161,432},{43,24,22},{150,175,444}},
    {"s0667","vertebrae_C7",{295,295,454},7021705,7456,{123,139,423},{52,37,31},{149,166,436}},
    {"s0667","vertebrae_T1",{295,295,454},7029161,12210,{120,118,415},{55,48,37},{147,154,428}},
    {"s0667","vertebrae_T2",{295,295,454},7041371,11700,{121,108,404},{50,48,39},{145,142,418}},
    {"s0667","vertebrae_T3",{295,295,454},7053071,14749,{123,89,393},{45,57,46},{145,131,408}},
    {"s0667","vertebrae_T4",{295,295,454},7067820,12488,{123,79,382},{45,60,37},{146,120,395}},
    {"s0667","vertebrae_T5",{295,295,454},7080308,12385,{122,70,368},{47,62,34},{147,112,382}},
    {"s0667","vertebrae_T6",{295,295,454},7092693,14570,{121,65,345},{47,62,40},{145,107,366}},
    {"s0667","vertebrae_T7",{295,295,454},7107263,18682,{120,62,330},{49,61,50},{144,101,349}},
    {"s0667","vertebrae_T8",{295,295,454},7125945,12420,{118,61,315},{46,60,36},{142,99,333}},
    {"s0667","vertebrae_T9",{295,295,454},7138365,10800,{118,60,301},{45,60,32},{141,97,317}},
    {"s0667","vertebrae_T10",{295,295,454},7149165,9951,{121,61,286},{45,61,29},{143,97,300}},
    {"s0667","vertebrae_T11",{295,295,454},7159116,10498,{124,63,266},{43,63,31},{145,98,281}},
    {"s0667","vertebrae_T12",{295,295,454},7169614,11624,{126,63,240},{41,63,36},{145,100,260}},
    {"s0667","vertebrae_L1",{295,295,454},7181238,17437,{117,61,215},{58,65,37},{146,102,237}},
    {"s0667","vertebrae_L2",{295,295,454},7198675,19095,{116,61,191},{60,67,38},{146,102,213}},
    {"s0667","vertebrae_L3",{295,295,454},7217770,22780,{114,63,166},{67,68,40},{147,105,190}},
    {"s0667","vertebrae_L4",{295,295,454},7240550,18148,{116,65,148},{61,70,34},{147,109,166}},
    {"s0667","vertebrae_L5",{295,295,454},7258698,18159,{111,65,131},{71,66,31},{147,111,145}},
    {"s0667","vertebrae_S1",{295,295,454},7276857,10200,{124,69,114},{48,50,34},{147,100,127}},
    {"s0187","brain",{180,180,125},7287057,114125,{47,27,14},{83,110,100},{88,70,68}},
};
static_assert(sizeof(Centros) / sizeof(Centros[0]) == 110, "Catalogo TC incompleto");
inline constexpr const FRegistro& Encefalo = Centros[109];
inline bool Identica(const FMascara& m, const FRegistro& r) noexcept
{
    return m.Inicio == r.Inicio && m.Longitud == r.Longitud &&
           Igual(m.Origen, r.Origen) && Igual(m.Tam, r.Tam);
}
} // namespace Detalle

inline bool Valido(F3 dim, F3 ijk) noexcept
{
    return Detalle::Dim(dim) && Detalle::Caja(dim, ijk);
}
inline FPlano Plano(F3 dim, int p) noexcept
{
    if (Detalle::Dim(dim))
    {
        if (p == 0) return {dim.X, dim.Y, dim.Z, "D", "I", "A", "P"};
        if (p == 1) return {dim.X, dim.Z, dim.Y, "D", "I", "S", "Inf"};
        if (p == 2) return {dim.Y, dim.Z, dim.X, "A", "P", "S", "Inf"};
    }
    return {0, 0, 0, "", "", "", ""};
}
inline FCorte Proyectar(F3 dim, int p, F3 ijk) noexcept
{
    if (Valido(dim, ijk))
    {
        if (p == 0) return {dim.X - 1 - ijk.X, dim.Y - 1 - ijk.Y, ijk.Z};
        if (p == 1) return {dim.X - 1 - ijk.X, dim.Z - 1 - ijk.Z, ijk.Y};
        if (p == 2) return {dim.Y - 1 - ijk.Y, dim.Z - 1 - ijk.Z, ijk.X};
    }
    return {-1, -1, -1};
}
inline F3 Desproyectar(F3 dim, int p, FCorte pantalla) noexcept
{
    const FPlano d = Plano(dim, p);
    if (Detalle::Caja({d.W, d.H, d.N}, {pantalla.Col, pantalla.Fila, pantalla.Corte}))
    {
        if (p == 0) return {dim.X - 1 - pantalla.Col, dim.Y - 1 - pantalla.Fila, pantalla.Corte};
        if (p == 1) return {dim.X - 1 - pantalla.Col, pantalla.Corte, dim.Z - 1 - pantalla.Fila};
        if (p == 2) return {pantalla.Corte, dim.Y - 1 - pantalla.Col, dim.Z - 1 - pantalla.Fila};
    }
    return {-1, -1, -1};
}
inline bool Valida(F3 dim, const FMascara& m) noexcept
{
    return Detalle::Dim(dim) && Detalle::Bloque(m) &&
           m.Origen.X <= dim.X - m.Tam.X &&
           m.Origen.Y <= dim.Y - m.Tam.Y &&
           m.Origen.Z <= dim.Z - m.Tam.Z;
}
inline bool Contiene(const FMascara& m, F3 ijk) noexcept
{
    return Detalle::Bloque(m) && Detalle::Dentro(m, ijk);
}
inline bool Inicial(const char* caso, const char* id, F3 dim, const FMascara& m, F3& ijk) noexcept
{
    ijk = {-1, -1, -1};
    if (!caso || !id || !Valida(dim, m)) return false;
    for (const auto& r : Detalle::Centros)
    {
        if (Detalle::Identica(m, r) && Detalle::Igual(dim, r.Dim) &&
            std::strcmp(caso, r.Caso) == 0 && std::strcmp(id, r.Id) == 0 &&
            Detalle::Dentro(m, r.Punto))
        {
            ijk = r.Punto;
            return true;
        }
    }
    return false;
}
// Un punto exterior a la pieza puede definir tres cortes con áreas positivas.
// Dentro indica la pertenencia del punto, Mm2 mide todas las islas de cada corte.
inline bool Medir(F3 dim, const FMascara& m, F3 ijk, FMedidas& salida) noexcept
{
    salida = {};
    if (!Valido(dim, ijk) || !Valida(dim, m)) return false;
    salida.Dentro = Detalle::Dentro(m, ijk);
    const int cortes[3] = {ijk.Z, ijk.Y, ijk.X};
    for (int p = 0; p < 3; ++p)
    {
        salida.Pixeles[p] = Detalle::Seccion(m, p, cortes[p]);
        salida.Mm2[p] = AreaPixelMm2 * salida.Pixeles[p];
    }
    return true;
}
// Rellena N recuentos, corte 0..N-1, para el plano elegido. Multiplicar por AreaPixelMm2.
// Basta recalcular al cambiar de pieza o plano, pues el perfil es independiente del cursor.
inline bool Perfil(F3 dim, const FMascara& m, int p, int* pixeles, std::size_t n) noexcept
{
    const int cuenta = Plano(dim, p).N;
    if (!pixeles || cuenta <= 0 || n < static_cast<std::size_t>(cuenta) || !Valida(dim, m))
        return false;
    for (int c = 0; c < cuenta; ++c) pixeles[c] = Detalle::Seccion(m, p, c);
    return true;
}
// Sólo entre centros válidos de la misma serie.
inline double Distancia(F3 a, F3 b) noexcept
{
    const double dx = static_cast<double>(a.X) - b.X;
    const double dy = static_cast<double>(a.Y) - b.Y;
    const double dz = static_cast<double>(a.Z) - b.Z;
    return PasoMm * std::sqrt(dx * dx + dy * dy + dz * dz);
}
// Lectura cruda del archivo .vox de 3*N bytes. Incluye el relleno sintético.
inline bool HU(const unsigned char* vox, std::size_t bytes, F3 dim, F3 ijk, int& valor) noexcept
{
    valor = 0;
    if (!vox || !Valido(dim, ijk) ||
        static_cast<std::uint64_t>(bytes) != 3ull * static_cast<std::uint64_t>(Detalle::Total(dim)))
        return false;
    const auto i = 2u * static_cast<std::size_t>(Detalle::Lineal(dim, ijk));
    const unsigned u = vox[i] + 256u * vox[i + 1u];
    valor = static_cast<int>(u) - (u >= 32768u ? 65536 : 0);
    return true;
}
// El soporte s0187 es brain con dos dilataciones de conectividad 6. Radio Manhattan 2.
// Decidir por la geometría de soporte evita clasificar una lectura real por su valor.
inline bool ConservaHU(const char* caso, const FMascara& m, F3 ijk) noexcept
{
    if (!caso) return false;
    if (std::strcmp(caso, "s0667") == 0) return Detalle::Caja(Detalle::Centros[0].Dim, ijk);
    const auto& r = Detalle::Encefalo;
    if (std::strcmp(caso, "s0187") != 0 || !Detalle::Caja(r.Dim, ijk) ||
        !Detalle::Identica(m, r) || !Valida(r.Dim, m)) return false;
    if (ijk.X < r.Origen.X - 2 || ijk.Y < r.Origen.Y - 2 || ijk.Z < r.Origen.Z - 2 ||
        ijk.X >= r.Origen.X + r.Tam.X + 2 || ijk.Y >= r.Origen.Y + r.Tam.Y + 2 ||
        ijk.Z >= r.Origen.Z + r.Tam.Z + 2) return false;
    if (Detalle::Dentro(m, ijk)) return true;
    for (int dx = -2; dx <= 2; ++dx)
    {
        const int ry = 2 - (dx < 0 ? -dx : dx);
        for (int dy = -ry; dy <= ry; ++dy)
        {
            const int rz = ry - (dy < 0 ? -dy : dy);
            for (int dz = -rz; dz <= rz; ++dz)
                if (Detalle::Dentro(m, {ijk.X + dx, ijk.Y + dy, ijk.Z + dz})) return true;
        }
    }
    return false;
}
// Para el texto mostrado al usuario. Si falla, ocultar el número de HU.
inline bool HUObservado(const char* caso, const FMascara& m, const unsigned char* vox,
                        std::size_t bytes, F3 dim, F3 ijk, int& valor) noexcept
{
    valor = 0;
    if (!caso || !Valida(dim, m)) return false;
    const bool completo = std::strcmp(caso, "s0667") == 0;
    const F3 esperado = completo ? Detalle::Centros[0].Dim : Detalle::Encefalo.Dim;
    return Detalle::Igual(dim, esperado) && ConservaHU(caso, m, ijk) &&
           HU(vox, bytes, dim, ijk, valor);
}
} // namespace AstraMpr

