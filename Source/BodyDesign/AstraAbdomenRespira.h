#pragma once
#include "CoreMinimal.h"

struct FAstraDibujo;

// El anfitrión inicia E. Avance recorre la toma local. Carga e inspiracion
// son independientes y normalizadas. Una inspiración completa vale 1.
// Referencia corporal de AstraOrganosBypass. Carga NO equivale a presión
// ni a volumen y el desplazamiento de la cúpula no es una medición.
namespace AstraAbdomenRespira
{
    void Construir(FAstraDibujo& e,int32 plano,double avance,double carga,double inspiracion,
                   FVector& centro,double& alto,double& giro,double& eleva);
}
