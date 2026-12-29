#pragma once
#include "AstraDibujo.h"

// Las posiciones y alturas son centímetros del atlas, no aumentos de microscopio.
// Al nivel 2 el anfitrión aún presenta el GLB. Al superar 2.05 sustituye
// el exterior por las caras de ese mismo archivo que rodean el área elegida.
namespace AstraFocosAtlas
{
    bool Disponible(const FString& Zona);
    FVector Centro(const FString& Zona,int Nivel);
    double Alto(const FString& Zona,int Nivel);
    double Giro(const FString& Zona,int Nivel);
    double Elevacion(const FString& Zona,int Nivel);
    void Construir(FAstraDibujo& E,const FString& Zona,double Nivel,double Tiempo);
}

