#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;
namespace AstraArbol {
    void Abrir(FAstraAtlas&);
    bool Orden(FAstraAtlas&,const FString&,double);
    void Mostrar(FAstraPintor&);
    bool Foco(FAstraPintor&,const FString&,FVector2D&,FVector2D&);
    bool Mover(FAstraAtlas&,const FString&,FVector2D,FVector2D);
    bool Validar(const FAstraAtlas&,int altura=0,int hu=0);
}

