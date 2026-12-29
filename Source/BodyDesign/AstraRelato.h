#pragma once
#include "AstraAtlas.h"
#include "Circulacion.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/FileManager.h"
#include "Serialization/Archive.h"

struct FAstraRelato {
    TSharedPtr<struct FAstraReto> Ejercicio;
    FString Nombre;
    TArray<FString> Frases;
    TArray<double> Inicio;
    TArray<uint8> PCM;
    // El libro largo se lee por tramos. Siguiente es un desplazamiento absoluto, incluidos los saltos.
    TUniquePtr<FArchive> Lector;
    int64 Siguiente=0;
    bool PrepararArchivo(const FString& Ruta){
        Lector.Reset(IFileManager::Get().CreateFileReader(*Ruta));
        return Lector&&Lector->TotalSize()>0&&!(Lector->TotalSize()&1)&&FMath::Abs(double(Lector->TotalSize())/44100.-Total)<.02;
    }
    TStrongObjectPtr<UAudioComponent> Audio;
    TStrongObjectPtr<USoundWaveProcedural> Onda;
    double T=0.,Total=0.,Origen=0.;
    int32 Frase=0;
    bool Pausa=false,Voz=true,Fin=false;
    void Parar(){
        if(Audio.IsValid()){Audio->Stop();Audio->DestroyComponent();}
        Audio.Reset();Onda.Reset();
    }
    ~FAstraRelato(){Parar();}
    bool Abastecer(){
        if(!Lector||!Onda.IsValid()||Lector->IsError())return false;
        if(Onda->GetAvailableAudioByteCount()>=2*44100||Siguiente>=Lector->TotalSize())return true;
        const int32 Cantidad=int32(FMath::Min<int64>(Lector->TotalSize()-Siguiente,4*44100));
        PCM.SetNumUninitialized(Cantidad,EAllowShrinking::No);
        Lector->Serialize(PCM.GetData(),Cantidad);
        if(Lector->IsError())return false;
        Onda->QueueAudio(PCM.GetData(),Cantidad);
        Siguiente+=Cantidad;
        return true;
    }
    double Leido(){
        if(Lector&&!Abastecer()){Parar();return T;}
        return double((Lector?Siguiente:int64(PCM.Num()))-Onda->GetAvailableAudioByteCount())/44100.;
    }
    void Sonar(FAstraAtlas& A){
        Parar();
        if(!Voz||A.Silenciar||A.Grabador||Fin)return;
        const int32 Pos=2*FMath::RoundToInt32(T*22050.);
        if(Lector){
            if(Pos<0||Pos>=Lector->TotalSize()||Lector->IsError())return;
            Lector->Seek(Pos);Siguiente=Pos;
        }else if(!PCM.IsValidIndex(Pos))return;
        Onda.Reset(NewObject<USoundWaveProcedural>(A.A));
        Onda->SetSampleRate(22050);Onda->NumChannels=1;Onda->Duration=float(Total-T)+.15f;
        Onda->bLooping=false;Onda->SoundGroup=SOUNDGROUP_Voice;
        if(Lector){if(!Abastecer()){Parar();return;}}
        else Onda->QueueAudio(PCM.GetData()+Pos,PCM.Num()-Pos);
        Audio.Reset(UGameplayStatics::CreateSound2D(A.A,Onda.Get(),1.f,1.f,0.f,nullptr,false,false));
        if(Audio.IsValid()){Audio->bIsUISound=true;Audio->Play();if(Pausa)Audio->SetPaused(true);}
    }
};
