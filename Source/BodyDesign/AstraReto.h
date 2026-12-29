#pragma once
#include "AstraRelato.h"

struct FAstraReto{
    TArray<AstraDatos::FObjeto> Lista;
    TFunction<void(FAstraAtlas&)> Recuperar;
    double Segundo=0.;
    bool Pausa=false,Fin=false,Copiado=false;
    int Indice=0,Opcion=-1;
    static bool Orden(FAstraAtlas& A,const FString& Codigo);
    static bool Tecla(FAstraAtlas& A,FKey Tecla);
    static bool Activo(FAstraAtlas& A);
    static bool Pulsar(FAstraAtlas& A,FVector2D M);
    static void Ver(FAstraPintor& P);
};
FAstraRelato* AstraVozDeCorte(FAstraAtlas& A);
void AstraFraseDeUbicacion(FAstraAtlas& A,double Tiempo);

