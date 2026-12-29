#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;
namespace AstraTaller {
    bool Iniciar(FAstraAtlas&,const FString& Id=TEXT(""),int32 InicioFrase=-1);
    bool Tocar(FAstraAtlas&,const FString& Orden);
    void Cerrar(FAstraAtlas&);
    void Paso(FAstraAtlas&,double Dt,double Cinema=-1.);
    void Dibujar(FAstraPintor&);
    bool Terminado(const FAstraAtlas&);
    FString Posicion(const FAstraAtlas&,int32& Frase);
    bool EnMarcha(const FAstraAtlas&);
}
