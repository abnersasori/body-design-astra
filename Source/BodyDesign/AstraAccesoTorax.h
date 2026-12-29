#pragma once
#include "CoreMinimal.h"

struct FAstraDibujo;

// Coordenadas del atlas. +X corresponde a la izquierda de la persona,
// +Y a la cara anterior, +Z a la cabeza. No necesita Capas del atlas.
namespace AstraAccesoTorax
{
    // El anfitrión llama a Inicia() una sola vez antes de construir el plano.
    // Secuencia frontal 0 ubicación, 1 piel, 6 esternotomía, 2 separación,
    // 7 pericardio. Vista 3 posterior independiente. 4 cierre y 5 cicatriz.
    // La fase 6 usa E.Piel[1] translúcida desde U=0,58 hasta antes de 0,90.
    void Construir(FAstraDibujo& E, int32 Fase, double U, double Segundos,
                   FVector& CentroCM, double& AltoCM, double& GiroGrados, double& ElevGrados);
}
