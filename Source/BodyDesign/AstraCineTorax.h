#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;
struct FAstraParalelo;
struct FAstraCineTorax{
    struct FDatos;
    TSharedPtr<FDatos> Datos;
    bool Preparar(FAstraAtlas& A);
    bool Mostrar(FAstraAtlas& A,FAstraParalelo& D);
    void Pintar(FAstraParalelo& D,FAstraPintor& P);
    bool Orden(FAstraAtlas& A,FAstraParalelo& D,const FString& Codigo,double Frac);
    FString Escoger(FAstraAtlas&,FAstraParalelo&,FVector2D)const;
    bool Lista() const;
    int Canal=0;
    bool CanalManual=false,Liso=false,Panel=false,Medidas=false,ConPulmon=true,ConCorazon=true,ConVasos=true,EscalaReal=false;
    double Separar=-1.,Exposicion=1.,Aspereza=1.,Luz=0.;
};
