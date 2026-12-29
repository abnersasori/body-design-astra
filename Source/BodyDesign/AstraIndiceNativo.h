#pragma once
#include "AstraRedLocal.h"

struct FAstraAtlas;

// Los identificadores pertenecen a la misma instancia de la red que utiliza F2.
namespace AstraIndiceNativo
{
    bool Es(const FAstraRedLocal::FNodo& F);
    bool Admite(const FAstraRedLocal& Red,const FAstraRedLocal::FNodo& F,int32 N);
    FString Peticion(const FAstraRedLocal& Red,const FString& Texto,int32& N,FString& Alternativa);
    bool Abrir(FAstraAtlas& A,const FAstraRedLocal& Red,const FAstraRedLocal::FNodo& F,int32 N);
    FString Aqui(const FAstraAtlas& A,const FAstraRedLocal& Red,int32& N,bool SoloSiVisitada);
    FString Clave(const FAstraRedLocal::FNodo& F,int32 N);
}

