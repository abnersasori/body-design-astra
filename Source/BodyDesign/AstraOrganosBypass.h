#pragma once
#include "CoreMinimal.h"

struct FAstraDibujo;

// Misma referencia corporal que AstraAccesoTorax y AstraInjerto, en cm.
// 0 orientación anterior, 1 retorno pulmonar desde atrás, 2 perfusión renal.
// El anfitrión inicia E y pasa sólo los lóbulos 2242–2246 a fantasma (fase 0).
namespace AstraOrganosBypass
{
    void Construir(FAstraDibujo& E,int32 Fase,double U,double Segundos,
                   FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados,
                   double PAorta=-1.,double PVenosa=-1.,double PAuricula=-1.,double Pulso=-1.,bool Puente=false);
}
