#pragma once
#include "AstraDibujo.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonReader.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"

namespace AstraDatos {
using FObjeto=TSharedPtr<FJsonObject>;
FString ArchivoRed(const FString& Rel);
inline FString Ruta(const FString& Rel){
    const bool EsRed=Rel==TEXT("red_atlas.json")||Rel==TEXT("red_vectores.bin");
    return FPaths::ProjectContentDir()/TEXT("Datos/Astra")/(EsRed?ArchivoRed(Rel):Rel);
}
inline FObjeto Leer(const FString& Rel){
    FObjeto J;FString S;
    if(FFileHelper::LoadFileToString(S,*Ruta(Rel)))FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(S),J);
    return J;
}
inline FString Cadena(const FObjeto& J,const TCHAR* Clave,FString Defecto=TEXT("")){
    FString S;return J && J->TryGetStringField(Clave,S)?S:Defecto;
}
inline FVector Vector(const FObjeto& J,const TCHAR* Clave){
    auto& A=J->GetArrayField(Clave);return FVector(A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber());
}
struct FPiezaTC {
    FString Id,Nombre,Caso;
    int32 Grupo=0,Indice=0,Inicio=0,NV=0,NT=0;
    uint32 Color=0;
    FVector Centro=FVector::ZeroVector,Tam=FVector::ZeroVector,Corte=FVector::ZeroVector;
    // La máscara conserva todos los vóxeles. El encuadre admite artefactos aislados.
    FVector CentroVista=FVector::ZeroVector,TamVista=FVector::ZeroVector;
    double Ml=0,MallaMl=0,Error=0,D95=0;
    bool Parcial=false;
    FIntVector OrigenMascara{0,0,0},TamMascara{0,0,0};
    int32 InicioMascara=-1,BytesMascara=0;
    TArray<FVector> V,N;TArray<int32> I;
};
struct FSerie {
    TArray<FPiezaTC> Lista; TMap<FString,int32> PorId;
    TArray<uint8> Bin,Voxel,Mascaras;
    TMap<FString,FIntVector> Dimensiones;
    FString CasoActivo; int32 Plano=0, Pos=-1,Activo=0,Anterior=-1,PlanoAnterior=-1,PiezaAnterior=-1,Ventana=0,VentanaAnt=-1;
    bool Mascara=true,MaskAnt=false,Contexto=false;
    TStrongObjectPtr<UTexture2D> Textura;
    int32 W=0,H=0;
    bool Abrir();
    FPiezaTC* Busca(const FString& Key);
    void Eligir(int32 Indice);
    void CambiarPlano(int32 Nuevo);
    void Desplazar(int32 N);
    void Actualizar();
    int32 Limite()const;
    int32 Eje()const {return Plano==0?2:Plano==1?1:0;}
    void Dibujar(FAstraDibujo& Mundo,const FString& Key,FVector Centro,FVector Escala,uint32 Tinte=0,FVector Delta=FVector::ZeroVector,FRotator Rot=FRotator::ZeroRotator);
};
}
