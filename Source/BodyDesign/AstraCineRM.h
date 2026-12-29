#pragma once

#include "CoreMinimal.h"

struct FAstraAtlas;
struct FAstraPintor;
struct FAstraCineRM;

// Panel auxiliar del atlas. Se abre desde el selector de mediciones.
// Conserva el reloj, el audio y el capítulo en manos de FAstraAtlas.
namespace AstraCineRM
{
    void Abrir(FAstraAtlas& Atlas);
    void Pintar(FAstraPintor& Pintor);
    bool Tocar(FAstraAtlas& Atlas,const FString& Codigo,double Frac);
#if !UE_BUILD_SHIPPING
    int32 FaseDePrueba(FAstraAtlas& Atlas);
#endif
}

