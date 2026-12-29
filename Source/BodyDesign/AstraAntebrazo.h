#pragma once
#include "AstraPerspectiva.h"

// Recorte de la superficie 2247, en las mismas coordenadas de los huesos 604 y 613.
struct FTejidoAstra {
    struct FCubierta {TArray<FVector> P,N;TArray<int32> I;};
    FCubierta M[2];
    int Modo=-1;double Reloj=0.;
    bool Cargado=false,Entera=false;
    FTejidoAstra();
    static void Actualizar(FAstraAtlas& A,FAstraPerspectiva& D,double Dt);
    static void Vista(FAstraPintor& P,FAstraPerspectiva& D,double L);
};
