#pragma once
#include "CoreMinimal.h"

struct FAstraAtlas;
struct FAstraPintor;

// Un estado por inventario. El catálogo se comparte solo para lectura.
namespace AstraFormas
{
    struct FCorteActual {
        int32 Id=INDEX_NONE;
        bool Valida=false,Seccion=false,Igual=false;
        double Altura=0.,AreaAtlas=0.,AreaTC=0.;
    };
    FCorteActual Leer(const FAstraAtlas& Atlas);
    struct FMesa;
    struct FEstado
    {
        TSharedPtr<FMesa> Mesa;
        FCorteActual Corte() const;
        bool Mando(FAstraAtlas& Atlas,const FString& Codigo,int32 Pieza);
        bool Filtrar(FAstraAtlas& Atlas);
        bool Escena(FAstraAtlas& Atlas);
        bool Pintar(FAstraPintor& Pintor);
        void Cancelar(FAstraAtlas& Atlas);
    };

    bool Tiene(int32 Id);
    bool Foco(FAstraPintor& P,const FString& Clave,FVector2D& Posicion,FVector2D& Lado);
    bool Atajo(FAstraAtlas& Atlas,const FString& Texto);
    void TituloTC(FAstraPintor& Pintor,const FString& Clave,const FString& Nombre,double Iz,double An);
}

