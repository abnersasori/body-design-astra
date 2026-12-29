#pragma once
#include "AstraDibujo.h"

// 2P16 · sitio activo de factor Xa humano con apixabán (CCD GG2).
// Coordenadas moleculares locales en cm, FVector en doble precisión.
// La geometría del ligando es la pose unida en los tres encuadres.
namespace AstraFactorXa {
    FVector Centro(int32 Etapa);
    double Alto(int32 Etapa);
    double Giro(int32 Etapa);
    double Elevacion(int32 Etapa);
    // 0 dominio, 1 bolsillos, 2 contacto. Realce sólo regula una luz de lectura.
    // CampoMicras opcional usa la altura del plano en µm al viajar entre escenas.
    void Construir(FAstraDibujo& E,double Segundos,int32 Etapa,
                   double Realce=1.,double CampoMicras=0.);
}
