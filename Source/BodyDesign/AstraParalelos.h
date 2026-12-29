#pragma once
#include "CoreMinimal.h"

struct FAstraAtlas;
struct FAstraPintor;
struct FAstraPerspectiva;
struct FAstraParalelo;
struct FKey;

namespace AstraParalelos {
    bool Doble(FAstraAtlas&,FVector2D);
    bool EsNombre(const FString& Palabra);
    bool Abrir(FAstraAtlas&,const FString& Palabra);
    bool Orden(FAstraAtlas&,const FString& Codigo,double Frac);
    bool Tecla(FAstraAtlas&,const FKey&);
    bool Rueda(FAstraAtlas&,double Delta);
    void Actualizar(FAstraAtlas&,double Dt);
    void Pintar(FAstraPintor&);
    FString Contexto(FAstraAtlas&,int32& Paso);
    void MoverLente(FAstraAtlas&,const FVector2D& Delta);
    void Girar(FAstraAtlas&,const FVector2D& Delta);
    bool ComprobarCalculos(int32& Pruebas,double& Error);
#if !UE_BUILD_SHIPPING
    bool Filmar(FAstraAtlas&,const FString& Nombre,double Tiempo);
#endif
}
