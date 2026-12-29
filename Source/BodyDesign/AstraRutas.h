#pragma once
#include "CoreMinimal.h"
struct FAstraPintor;
struct FAstraAtlas;
namespace AstraRutas {
    bool Abrir(FAstraAtlas& A,const FString& Clave);
    bool Mando(FAstraAtlas& A,const FString& Codigo);
    bool Preparar(FAstraAtlas& A);
    bool Paso(FAstraAtlas& A,int Dir,bool Fin);
    bool EsFinal(FAstraAtlas& A);
    void Lateral(FAstraPintor& P);
    void Mostrar(FAstraPintor& P);
    FString Etiqueta(FAstraAtlas& A,int32 K);
}
