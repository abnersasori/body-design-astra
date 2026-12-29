#pragma once
#include "CoreMinimal.h"

struct FAstraDibujo;

// Corte sagital desde la izquierda de la persona. Cámara y unidades del atlas.
namespace AstraViaETE
{
    // 0 contexto en el cuello, 1 recorrido ilustrado hasta la vista ETE.
    void Construir(FAstraDibujo& E,int32 Fase,double U,double Segundos,
                   FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados);
}
