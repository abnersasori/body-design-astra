#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;
namespace AstraMesaAire {
    void Abrir(FAstraAtlas& A,bool Modelo);
    void Pintar(FAstraPintor& P);
    bool Tocar(FAstraAtlas& A,const FString& Cod,double Frac);
    bool Verificar(FAstraAtlas& A);
}
