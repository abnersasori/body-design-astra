#pragma once
#include "AstraProteinas.h"

struct FAstraPepsina {
    using L=FAstraProteinas;
    using P=FAstraPintor;
    static bool Orden(L&,FAstraAtlas&,const FString&,double);
    static bool TresD(const L&);
    static int Referencia(const L&);
    static double Fraccion(double PH);
    static bool Ocupada(const L&);
    static bool SinTapa(const L&);
    static bool Reglas(const L&);
    static FString Explicar(const L&);
    static void Dibujar(L&,P&);
    static void Componer(L&,FAstraAtlas&);
    static void Estructura(L&,FAstraDibujo&);
    static void Reaccion(L&,FAstraDibujo&);
    static void Instrumentos(L&,P&);
};
