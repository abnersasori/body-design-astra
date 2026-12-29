#pragma once
#include "CoreMinimal.h"

struct FAstraAtlas;
struct FAstraParalelo;
struct FAstraPintor;

struct FAstraEstudioOptico{
    struct FRegistro;
    struct FEndoscopio;
    TSharedPtr<FRegistro> Registro;
    TSharedPtr<FEndoscopio> Lente,Preparada;
    bool Guia=true,Llenar=false,AutoZoom=true,Recorrido=true;
    int Paso=-1;
    double Ampliacion=1.,Yaw=0.,Pitch=0.,Fov=1.,FaseLocal=-1.,Escala=1.;
    FVector2D Centro=FVector2D(.5,.5),PanActual=FVector2D::ZeroVector,Recorte=FVector2D::ZeroVector;
    int UltimoModelo=-1;
    FString Tipo;
    bool Cargada=false;
    void Actualizar(FAstraAtlas& A,FAstraParalelo& D);
    void Mostrar(FAstraParalelo& D,FAstraPintor& P,double X,double Y,double An,double Al);
    void Modelo(FAstraAtlas& A,FAstraParalelo& D);
    bool Orden(FAstraAtlas& A,FAstraParalelo& D,const FString& O,double Frac);
    void Arrastrar(FAstraAtlas& A,FAstraParalelo& D,FVector2D Delta);
    bool TieneMedio()const;
    bool TieneLente()const;
};

