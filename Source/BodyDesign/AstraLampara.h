#pragma once
#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Rendering/Texture2DResource.h"

// Conserva la textura entre dos lecturas y entrega a RHI su propia copia.
// Los tonos grises se desarrollan en los tres canales antes de llegar a Slate.
struct FAstraLampara {
    TStrongObjectPtr<UTexture2D> Recurso;
    FSlateBrush Brocha;
    bool Subir(const void* Pix,int W,int H,bool Filtrar=true){
        if(W<1||H<1||W>4096||H>4096||!Pix)return false;
        if(!Recurso.IsValid()||Recurso->GetSizeX()!=W||Recurso->GetSizeY()!=H){
            Brocha.SetResourceObject(nullptr);
            Recurso.Reset(UTexture2D::CreateTransient(W,H,PF_B8G8R8A8));if(!Recurso.IsValid())return false;
            Recurso->SRGB=true;Recurso->NeverStream=true;
            Recurso->Filter=Filtrar?TF_Bilinear:TF_Nearest;
            auto& bytes=Recurso->GetPlatformData()->Mips[0].BulkData;
            void* ptr=bytes.Lock(LOCK_READ_WRITE);
            FMemory::Memcpy(ptr,Pix,W*H*4);bytes.Unlock();Recurso->UpdateResource();
            Brocha.DrawAs=ESlateBrushDrawType::Image;
            Brocha.SetResourceObject(Recurso.Get());Brocha.SetImageSize(FVector2D(W,H));
        }else{
            auto* datos=static_cast<uint8*>(FMemory::Malloc(W*H*4));
            FMemory::Memcpy(datos,Pix,W*H*4);
            auto* caja=new FUpdateTextureRegion2D(0,0,0,0,W,H);
            Recurso->UpdateTextureRegions(0,1,caja,W*4,4,datos,[](uint8* t,const FUpdateTextureRegion2D* r){FMemory::Free(t);delete r;});
        }
        return true;
    }
};

