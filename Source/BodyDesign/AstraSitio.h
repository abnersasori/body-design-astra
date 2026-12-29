#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;

namespace AstraSitio
{
    struct FEstado;
    bool Tiene(const FString& Caso);
    FString NombreCorto(const FString& Caso);
    FString Clave(const FAstraAtlas&);
    bool Atajo(FAstraAtlas&,const FString&);
    bool Tocar(FAstraAtlas&,const FString&,double);
    void Mover(FAstraAtlas&,double Dt);
    bool Arrastrar(FAstraAtlas&,const FString&,const FVector2D&);
    bool Escena(FAstraAtlas&,double Fase=-1.);
    void Pintar(FAstraPintor&);
    bool Foco(FAstraPintor&,const FString&,FVector2D&,FVector2D&);
    bool Comprobar(const FAstraAtlas&,int32 Modo=-1,int32 Nivel=-1);
    double Franja(double Ancho);
    constexpr double Margen=285.;
}

