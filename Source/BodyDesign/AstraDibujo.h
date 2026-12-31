#pragma once
#include "AstraEscena.h"
#include "ProceduralMeshComponent.h"

inline FLinearColor AstraColor(uint32 X,float Alfa=1.f){
    FLinearColor C=FLinearColor::FromSRGBColor(FColor((X>>16)&255,(X>>8)&255,X&255));
    C.A=Alfa;return C;
}
struct FAstraRango {FVector Ancla; FString Texto; int32 Lado; double Altura;uint32 Color;};
struct FAstraValor {FString Clave, Valor;uint32 Color;};
struct FAstraPiel {
    TArray<FVector> V,N;
    TArray<int32> I;
    TArray<FColor> C;
    // Opcional. En un tramo móvil de pared mantener las coordenadas
    // de muestreo en reposo, incluso al desplazar el resto de la escena.
    TArray<FVector> MapaLocal;
    void MarcarReposo(int32 inicio,const TArray<FVector>& base){
        if(inicio<0||inicio+base.Num()>V.Num()||inicio<MapaLocal.Num())return;
        if(inicio>MapaLocal.Num())MapaLocal.Append(V.GetData()+MapaLocal.Num(),inicio-MapaLocal.Num());
        MapaLocal.Append(base);
    }
    int32 Anterior=-1;uint32 Suma=0;
    void Inicia(){V.Reset(); N.Reset(); I.Reset(); C.Reset(); MapaLocal.Reset();}
    void Vertice(FVector P,FVector Normal,FColor Color){V.Add(P);N.Add(Normal);C.Add(Color);}
    void Cara(int32 A,int32 B,int32 K){I.Add(A);I.Add(K);I.Add(B);}
    void Subir(UProceduralMeshComponent* M,int32 Id){
        if (!M) return;
        if (V.Num()==0 || I.Num()==0) {
            if (Anterior>0) M->ClearMeshSection(Id);
            Anterior=0;return;
        }
        const uint32 Hash=FCrc::MemCrc32(I.GetData(),I.Num()*sizeof(int32));
        if (Anterior==V.Num() && Hash==Suma)
            M->UpdateMeshSection(Id,V,N,{},C,{});
        else
            M->CreateMeshSection(Id,V,I,N,{},C,{},false);
        Suma=Hash;Anterior=V.Num();
    }
};
struct FAstraDibujo final:FAstraEscena
{
#if WITH_EDITOR
    // Estado ya alcanzado en el plano previo de un montaje. Se reasigna incluso en tomas sin enlace.
    enum class ERetoma : uint8 { Ninguna, SuturaCompleta, LuzAbierta };
    ERetoma Retoma=ERetoma::Ninguna;
#endif
    FAstraPiel Piel[2];
    int32 Capa=0;
    TFunction<void(const FString&,FVector,double,uint32)> TC;
    void Tomografia(const FString& Key,FVector Centro,double EscalaMayor,uint32 Color=0)override{if(TC)TC(Key,Centro,EscalaMayor,Color);}
    TArray<FAstraRango> Rotulos;
    TArray<FAstraValor> Valores;
    TArray<int32> Organos;FVector CentroCam{0,0,0};double DistanciaCam=42.,YawCam=-90.,PitchCam=0.;
    int32 ModoCam=0;
    void Inicia();
    void Bola(FVector Centro,FVector Radios,uint32 RGB,FRotator Ang=FRotator::ZeroRotator,int32 N=16) override;
    void Tubo(const TArray<FVector>& Puntos,double Radio,uint32 RGB,int32 N=10) override;
    void Caja(FVector Centro,FVector Semitamanos,uint32 RGB,FRotator Ang=FRotator::ZeroRotator) override;
    void Hematie(FVector Centro,double Radio,double Saturacion,FRotator Ang=FRotator::ZeroRotator) override;
    void Malla(const TArray<FVector>& Vertices,const TArray<int32>& Indices,uint32 RGB) override;
    void Rotulo(FVector Ancla,const FString& Texto,int32 Lado,double Altura,uint32 RGB=0x87DBCF) override;
    void Dato(const FString& Clave,const FString& Valor,uint32 RGB=0x91DFCE) override;
    void Anatomia(const TArray<int32>& Ids,FVector Centro,double Distancia,double Yaw=-90,double Pitch=0,int32 Modo=0) override;
    // Una superficie precomputada en milímetros y su normal deben transformarse por separado.
    void Superficie(const TArray<FVector>& V,const TArray<FVector>& N,const TArray<int32>& I,uint32 Color,FVector Desplazamiento,FVector Escala,FRotator Rot=FRotator::ZeroRotator);
    void Camara(FVector Centro,double Distancia,double Yaw=-90,double Pitch=0);
};
