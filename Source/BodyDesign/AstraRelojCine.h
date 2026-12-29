#pragma once
#include "AstraRedLocal.h"

namespace AstraRelojCine {
    // Devuelve true si la entrada corresponde al reloj, incluso si está fuera de rango.
    bool Resolver(const FAstraRedLocal&,const FString& Consulta,FString& Destino,int32& N,FString& Nota);
    FString Pistas(const FString& Id,double TiempoLocal);
    int32 Comprobar(const FAstraRedLocal&,int32& Previstas);
}
