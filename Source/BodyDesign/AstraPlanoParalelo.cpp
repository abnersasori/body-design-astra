#include "AstraPlanoParalelo.h"
#include "AstraPantalla.h"
#include "AstraVolumen.h"
#include "Engine/Texture2D.h"
#include "HAL/FileManager.h"
#include "IImageWrapperModule.h"
#include "ImageCore.h"
#include "Misc/FileHelper.h"
#include "Modules/ModuleManager.h"
#include "RHITypes.h"
#include "UObject/StrongObjectPtr.h"

// APJ1. Ocho uint32 little-endian y N+1 posiciones absolutas en bytes.
// La última posición es el tamaño total. Cada tramo contiene un JPEG completo.
// Se conserva únicamente el paquete activo. Un salto de fase no exige leer ni
// descomprimir los fotogramas anteriores. No hay espera del hilo de render.
namespace AstraPanelEnParalelo
{
    constexpr uint32 Firma=0x314A5041u;
    constexpr int32 Ancho=960,Alto=480,Hz=12;
    constexpr int32 Maximo=24*1024*1024,MaxFrames=720,MaxJpeg=1024*1024;
    struct FEnvio
    {
        FUpdateTextureRegion2D Region{0,0,0,0,Ancho,Alto};
        FImage Imagen;
    };
    // Sólo JPEG secuencial de tres componentes y 8 bits. Verificar el tamaño
    // antes de dar al decodificador un paquete truncado o de otra resolución.
    static bool Dimensiones(const uint8* J,int32 N)
    {
        if(N<32 || N>MaxJpeg || J[0]!=0xff || J[1]!=0xd8 || J[N-2]!=0xff || J[N-1]!=0xd9)return false;
        int32 B=2;
        while(B+4<=N)
        {
            if(J[B++]!=0xff)return false;
            while(B<N && J[B]==0xff)++B;
            if(B+3>N)return false;
            const uint8 Marca=J[B++];
            const int32 L=(int32(J[B])<<8)+J[B+1];
            if(L<2 || L>N-B)return false;
            if(Marca==0xc0)
                return L==17 && J[B+2]==8 && ((int32(J[B+3])<<8)+J[B+4])==Alto &&
                       ((int32(J[B+5])<<8)+J[B+6])==Ancho && J[B+7]==3;
            // Tablas y metadatos previos a SOF0.
            if(Marca!=0xc4 && Marca!=0xdb && Marca!=0xdd && Marca!=0xfe && (Marca<0xe0 || Marca>0xef))return false;
            B+=L;
        }
        return false;
    }
}

struct FAstraPlanoParalelo::FEstado
{
    TArray<uint8> Datos;
    TArray<int32> Offset;
    TStrongObjectPtr<UTexture2D> Textura;
    FSlateBrush Pincel;
    IImageWrapperModule* Modulo=nullptr;
    int32 Paso=INDEX_NONE,Mostrar=INDEX_NONE,Pedido=INDEX_NONE;

    int32 Total()const{return Offset.IsEmpty()?0:Offset.Num()-1;}
    void Vaciar()
    {
        Mostrar=Pedido=INDEX_NONE;
        Offset.Empty();
        Datos.Empty();
    }

    bool Leer(int32 Uno)
    {
        using namespace AstraPanelEnParalelo;
        const FString Nombre=AstraDatos::Ruta(FString::Printf(TEXT("origenes/par_%03d.bin"),Uno));
        const int64 Tam=IFileManager::Get().FileSize(*Nombre);
        if(Tam<72 || Tam>Maximo || !FFileHelper::LoadFileToArray(Datos,*Nombre) || Datos.Num()!=Tam)return false;
        uint32 H[8];
        FMemory::Memcpy(H,Datos.GetData(),sizeof(H));
        if(H[0]!=Firma || H[1]!=Ancho || H[2]!=Alto || H[3]==0 || H[3]>MaxFrames ||
           H[4]!=uint32(Uno) || H[5]!=Hz || H[6]>1u || H[7]!=uint32(Datos.Num()))return false;
        const int32 N=int32(H[3]);
        if((H[6]==1u)!=(N==1))return false;
        const int32 Inicio=32+4*(N+1);
        if(Inicio>Datos.Num())return false;
        Offset.SetNumUninitialized(N+1);
        FMemory::Memcpy(Offset.GetData(),Datos.GetData()+32,4*(N+1));
        if(Offset[0]!=Inicio || Offset[N]!=Datos.Num())return false;
        for(int32 I=0;I<N;++I)
        {
            const int32 A=Offset[I],B=Offset[I+1];
            if(A<Inicio || B<=A || B>Datos.Num() || B-A>MaxJpeg)return false;
        }
        if(!Modulo)Modulo=FModuleManager::LoadModulePtr<IImageWrapperModule>(TEXT("ImageWrapper"));
        return Modulo!=nullptr;
    }

    bool Subir(int32 Fotograma)
    {
        using namespace AstraPanelEnParalelo;
        const uint8* JPEG=Datos.GetData()+Offset[Fotograma];
        const int32 Bytes=Offset[Fotograma+1]-Offset[Fotograma];
        if(!Modulo || !Dimensiones(JPEG,Bytes))return false;
        auto Envio=MakeShared<FEnvio,ESPMode::ThreadSafe>();
        FImage& Img=Envio->Imagen;
        if(!Modulo->DecompressImage(JPEG,Bytes,Img) || Img.SizeX!=Ancho || Img.SizeY!=Alto || Img.NumSlices!=1)return false;
        if(Img.Format!=ERawImageFormat::BGRA8 || Img.GammaSpace!=EGammaSpace::sRGB)
            Img.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        if(Img.RawData.Num()!=Ancho*Alto*4)return false;
        UTexture2D* T=Textura.Get();
        if(T && T->GetResource())
        {
            T->UpdateTextureRegions(0,1,&Envio->Region,Ancho*4,4,Img.RawData.GetData(),
                [Envio](uint8*,const FUpdateTextureRegion2D*){(void)Envio;});
            return true;
        }
        T=UTexture2D::CreateTransient(Ancho,Alto,PF_B8G8R8A8,NAME_None,
            TConstArrayView64<uint8>(Img.RawData.GetData(),Img.RawData.Num()));
        if(!T)return false;
        Textura.Reset(T);
        T->SRGB=true;
        T->NeverStream=true;
        T->UpdateResource();
        Pincel.SetResourceObject(T);
        Pincel.DrawAs=ESlateBrushDrawType::Image;
        return true;
    }
};

void FAstraPlanoParalelo::Preparar(int32 PasoGlobalUno,double Fase)
{
    if(PasoGlobalUno<1 || PasoGlobalUno>999 || !FMath::IsFinite(Fase)){Soltar();return;}
    if(!Estado)Estado=MakeShared<FEstado>();
    FEstado& D=*Estado;
    if(PasoGlobalUno!=D.Paso)
    {
        // Primero ocultar el plano saliente. Si falta el nuevo, se muestra la
        // reserva y no se vuelve a tocar el disco en cada tick de ese paso.
        D.Vaciar();
        D.Paso=PasoGlobalUno;
        if(!D.Leer(PasoGlobalUno)){D.Vaciar();return;}
    }
    const int32 N=D.Total();
    if(N==0)return;
    const int32 I=FMath::Min(N-1,FMath::FloorToInt32(FMath::Clamp(Fase,0.,1.)*N));
    if(I==D.Pedido)return;
    D.Pedido=I;
    D.Mostrar=INDEX_NONE;
    if(D.Subir(I))D.Mostrar=I;
}

bool FAstraPlanoParalelo::Listo()const
{
    return Estado && Estado->Mostrar!=INDEX_NONE && Estado->Textura.Get()!=nullptr;
}
int32 FAstraPlanoParalelo::Indice()const{return Listo()?Estado->Mostrar:INDEX_NONE;}
int32 FAstraPlanoParalelo::Cantidad()const{return Estado?Estado->Total():0;}
void FAstraPlanoParalelo::Pintar(FAstraPintor& P,double X,double Y,double An,double Al)
{
    if(!Listo() || An<=0. || Al<=0.)return;
    P.Imagen(Estado->Pincel,X,Y,An,Al,2.);
}
void FAstraPlanoParalelo::Soltar()
{
    Estado.Reset();
}

