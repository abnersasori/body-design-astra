#pragma once
#include "AstraPerspectiva.h"

// Un punto es un vértice del GLB de la pieza que se está dibujando.
// Todos los datos están en cm del atlas. No se transforman coordenadas de la TC.
struct FAstraReferencias3D{
    struct FSenal{
        int32 Id=-1;
        FString Nombre;
        FVector P=FVector::ZeroVector,Centro=FVector::ZeroVector,D=FVector::ZeroVector;
        uint32 Tinte=0x85E5D4;
        FVector2D En=FVector2D::ZeroVector;
        bool Delante=false;
    };
    struct FRealce{
        int32 Id=-1;
        uint32 Color=0;
        TArray<FVector> V,N;
        TArray<int32> I;
    };
    TArray<FSenal> Senales;
    TArray<FRealce> Mallas;
    FString Zona;
    int32 Foco=-1;
    double Cercania=0.;
    bool Nombres=true,Amplia=false,Preparada=false,Aisla=false;
    static void Cargar(FAstraAtlas& A,FAstraPerspectiva& D);
    void Preparar(FAstraAtlas& A,FAstraPerspectiva& D,double Dt);
    bool Reemplaza(int32 K)const;
    void Pintar(FAstraPintor& P,FAstraPerspectiva& D,double L,double Fin);
    void Enfoque(FVector& Centro,FVector& Ext)const;
    bool Orden(FAstraPerspectiva& D,const FString& O);
    void Retirar(FAstraPerspectiva& D,bool Ahora=false);
};
