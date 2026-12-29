#pragma once
#include "CoreMinimal.h"

struct FAstraAtlas;
struct FAstraPintor;

namespace AstraRetornoCardio
{
    // Apertura síncrona de un destino que la red ya identificó y validó.
    bool Origen(const FAstraAtlas& A);
    bool Visitar(FAstraAtlas& A,TFunctionRef<bool()> Abrir);
    bool Orden(FAstraAtlas& A,const FString& Codigo);
    bool Boton(FAstraPintor& P,bool Guia=false);
#if !UE_BUILD_SHIPPING
    // Solo desde VerificarAtlas en la sesión de diagnóstico -AstraPruebaRetornoCardio.
    bool Verificar(FAstraAtlas& A,int32 F,TFunctionRef<void(bool,const FString&)> Verifica,
                   TFunctionRef<void(const FString&)> Foto);
#endif
}
