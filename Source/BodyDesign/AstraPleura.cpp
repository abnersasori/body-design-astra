#include "AstraPantalla.h"
#include "Misc/Compression.h"
#include "RHITypes.h"

// Gillman y Kirkpatrick, Scand J Trauma Resusc Emerg Med 20, 18 (2012).
// Identificador del estudio, licencia CC BY 2.0 y transformaciones en eco/Pleura-LICENCIA.txt.
// Los cuerpos del panel derecho explican la mecánica. No son una reconstrucción de la persona ecografiada.
namespace AstraUS
{
constexpr int32 NX=372,NY=350,N=166;
constexpr double Tasa=30000./1001.;
struct FSerie
{
    TArray<uint8> Datos;
    int32 Inicio[N]={},Longitud[N]={};
    bool Lista=false;
    FSerie()
    {
        if(!FFileHelper::LoadFileToArray(Datos,*AstraDatos::Ruta(TEXT("eco/pleura.astra")))||Datos.Num()<24)return;
        uint32 Cab[6]; FMemory::Memcpy(Cab,Datos.GetData(),24);
        if(Cab[0]!=0x31524c50u||Cab[1]!=NX||Cab[2]!=NY||Cab[3]!=N||Cab[4]!=30000||Cab[5]!=1001)return;
        int32 Pos=24;
        for(int32 I=0;I<N;++I){
            if(Pos>Datos.Num()-4)return;
            FMemory::Memcpy(&Longitud[I],Datos.GetData()+Pos,4);Pos+=4;
            if(Longitud[I]<8||Longitud[I]>NX*NY*2||Longitud[I]>Datos.Num()-Pos)return;
            Inicio[I]=Pos;Pos+=Longitud[I];
        }
        Lista=Pos==Datos.Num();
    }
};
struct FCopia
{
    FUpdateTextureRegion2D Rect{0,0,0,0,NX,NY};
    TArray<uint8> Imagen;
};
static int32 FaseUS(const FAstraAtlas& A)
{
    double Vel=A.Capaz(TEXT("pleuravel"))?1.:.25;
    return FMath::FloorToInt32(FMath::Max(0.,A.E.T)*Vel*Tasa)%N;
}
static bool Subir(FAstraAtlas& A){
    static const FSerie S;
    if(!S.Lista)return false;
    const int32 I=FaseUS(A);
    FString Clave=FString::Printf(TEXT("@pleura/%03d"),I);
    if(Clave==A.IdFoto&&A.Foto.IsValid())return true;
    TArray<uint8> Y;Y.SetNumUninitialized(NX*NY);
    if(!FCompression::UncompressMemory(NAME_Zlib,Y.GetData(),Y.Num(),S.Datos.GetData()+S.Inicio[I],S.Longitud[I]))return false;
    auto Envio=MakeShared<FCopia,ESPMode::ThreadSafe>();
    auto& Pix=Envio->Imagen;Pix.SetNumUninitialized(NX*NY*4);
    for(int32 J=0;J<Y.Num();++J){
        Pix[J*4]=Pix[J*4+1]=Pix[J*4+2]=Y[J];Pix[J*4+3]=255;
    }
    UTexture2D* T=A.Foto.Get();
    if(!T||!A.IdFoto.StartsWith(TEXT("@pleura/"))||!T->GetResource()){
        T=UTexture2D::CreateTransient(NX,NY,PF_B8G8R8A8,NAME_None,TConstArrayView64<uint8>(Pix.GetData(),Pix.Num()));
        if(!T)return false;
        A.Foto.Reset(T);T->SRGB=true;T->NeverStream=true;T->UpdateResource();
        A.PincelFoto.SetResourceObject(T);A.PincelFoto.DrawAs=ESlateBrushDrawType::Image;
    }else{
        T->UpdateTextureRegions(0,1,&Envio->Rect,NX*4,4,Pix.GetData(),[Envio](uint8*,const FUpdateTextureRegion2D*){(void)Envio;});
    }
    A.IdFoto=Clave;return true;
}
static double Liquido(const FAstraAtlas& A)
{
    if(auto* B=A.Capas.Find(TEXT("pleuraderrame")))return *B?1.:0.;
    const double Q=A.E.Frase+A.E.Fase;
    return FMath::SmoothStep(6.06,6.76,Q)*(1.-FMath::SmoothStep(8.,8.5,Q));
}
}

void AstraPleura3D(FAstraAtlas& A)
{
    using V=FVector;auto& E=A.E;
    if(!AstraUS::Subir(A)){A.Foto.Reset();A.IdFoto.Reset();}
    double L=AstraUS::Liquido(A);
    const double Resp=FMath::Clamp(E.Flujo.Volumen/.50,0.,1.);
    const double Z=.3+.26*Resp,X=(Resp-.5)*1.38,Separa=.37+L*1.94;
    constexpr uint32 Tinte=0x93E8DD,Ambar=0xF9C284,Rosa=0xEDAB94;
    auto Caja=[&](V C,V R,uint32 Color){E.Caja(C,R,Color);};
    Caja(V(0.,0.,3.34+Z),V(4.55,1.97,.21),0xD68974);
    Caja(V(0.,0.,2.73+Z),V(4.54,1.85,.39),0xD89650);
    for(int32 I=0;I<19;++I){
        E.Bola(V((I-9)*.468,1.89,Z+2.69+.036*FMath::Cos(I*1.63)),V(.295,.24,.4),I%3?0xE5AA51:0xEEBA6C,FRotator::ZeroRotator,10);
    }
    Caja(V(0.,0.,Z+1.34),V(4.52,1.84,.96),0x9E4845);
    for(int32 I=-6;I<=6;++I){
        E.Tubo({V(.36*I-.15,1.87,Z+1.42),V(.36*I+.15,1.87,Z+2.18)},.125,0xBF5E52,9);
        E.Tubo({V(.36*I+.15,1.87,Z+.54),V(.36*I-.15,1.87,Z+1.17)},.125,0xC9655A,9);
    }
    for(int32 I:{-1,1}){
        double K=I*3.56;
        E.Bola(V(K,0,Z+1.44),V(.94,2.49,1.24),0xEFD4B1,FRotator(9.*I,0.,0.),24);
        E.Bola(V(K,2.12,Z+1.44),V(.81,.43,1.09),0xE2BA93,FRotator(9.*I,0.,0.),24);
        E.Bola(V(K,2.43,Z+1.44),V(.59,.2,.75),0xA16A54,FRotator(9.*I,0.,0.),19);
    }
    Caja(V(0.,0.,Z+.18),V(4.57,1.98,.13),Tinte);
    E.Capa=1;Caja(V(0.,0.,Z-Separa*.5),V(4.55,1.91,Separa*.48),0x398DC2);E.Capa=0;
    for(int32 I=-5;I<=5;++I)E.Bola(V(.79*I,1.86,Z-Separa*.5),V(.04,.055,.04),0xA0E7F1,FRotator::ZeroRotator,8);
    Caja(V(X,0.,Z-Separa-.15),V(4.98,2.02,.125),Rosa);
    Caja(V(X,0.,Z-Separa-1.6),V(4.94,1.8,1.25),0x953A44);
    for(int32 Y=0;Y<3;Y++)for(int32 I=0;I<14;++I)
        E.Bola(V(X+(I-6.5)*.697+.094*(Y%2),1.81,Z-Separa-.76-Y*.8+.08*FMath::Sin(I*1.7+Y)),V(.54,.27,.53),
            (Y+I)%2?0xC86462:0xB95356,FRotator::ZeroRotator,12);
    if(E.Frase<4){
        E.Rotulo(V(3.56,2.47,Z+1.44),TEXT("Costilla"),1,4.25,Ambar);
        E.Rotulo(V(1.84,2.,Z+.18),TEXT("Interfaz pleural"),1,1.1,Tinte);
        E.Rotulo(V(X+2.87,1.99,Z-Separa-1.57),TEXT("Pulmón"),1,-3.62,Rosa);
    }else{
        E.Rotulo(V(1.69,2.,Z+.18),TEXT("Parietal"),1,3.53,Tinte);
        E.Rotulo(V(X+1.94,2.,Z-Separa-.15),TEXT("Visceral"),1,-3.96,Rosa);
        E.Rotulo(V(2.67,2.,Z-Separa*.5),L>.32?TEXT("Derrame"):TEXT("Líquido"),1,.08,0x91D4ED);
    }
    E.Camara(V(0.,0.,-.37*L),45.5+4.3*L,-86.+4.3*FMath::Sin(.16*E.T),8.6);
}

void AstraPleuraPanel(FAstraPintor& P,double Iz,double T,double An,double B)
{
    auto& A=P.A;
    const double X=Iz+21.,Y=T+(A.VistaLimpia?115.:61.);
    const double CajaW=.439*An,Alto=B-Y-(A.VistaLimpia?51.:86.);
    const double Ratio=double(AstraUS::NX)/AstraUS::NY;
    const double Tam=FMath::Min(CajaW-24.,(Alto-62.)*Ratio),Alt=Tam/Ratio;
    const double X0=X+(CajaW-Tam)*.5,Y0=Y+44.+(Alto-58.-Alt)*.5;
    const bool Normal=A.Capaz(TEXT("pleuravel")),Super=A.Capaz(TEXT("pleuraguia"));
    const double Acum=AstraUS::Liquido(A);
    const int32 F=AstraUS::FaseUS(A);
    P.Caja(X,Y,CajaW,Alto,0x091521,.98f);
    P.Txt(X+15.,Y+11.,TEXT("ECOGRAFÍA REAL   /   REFERENCIA"),12,P.Menta,true,CajaW-185.);
    P.Txt(X+CajaW-173.,Y+11.,FString::Printf(TEXT("%03d / %03d   ·   %s"),F+1,AstraUS::N,Normal?TEXT("1,00 ×"):TEXT("0,25 ×")),11,P.Gris,true,157.,2);
    if(A.Foto.IsValid()){
        double Zoom=FMath::Clamp(A.Zoom,1.,3.5);
        const double LimX=Tam*(Zoom-1.)*.5,LimY=Alt*(Zoom-1.)*.5;
        const FVector2D Pan(FMath::Clamp(A.MoverFoto.X,-LimX,LimX),FMath::Clamp(A.MoverFoto.Y,-LimY,LimY));
        P.Imagen(A.PincelFoto,X0,Y0,Tam,Alt,Ratio,Zoom,Pan);
        if(A.VerCapas&&Super){
            auto Apunta=[&](double U,double V,double Fx,double Fy,const FString& Nombre,uint32 Color){
                const double Px=X0+Tam*(.5+Zoom*(U-.5))+Pan.X,Py=Y0+Alt*(.5+Zoom*(V-.5))+Pan.Y;
                if(Px<X0||Px>X0+Tam||Py<Y0||Py>Y0+Alt)return;
                const double W0=P.Mide(Nombre,11,true)+24.;
                const double Tx=X0+Fx*(Tam-W0),Ty=Y0+Alt*Fy;
                P.Linea2(Px,Py,Tx+W0*.5,Ty+13.,Color,1.22);
                P.Caja(Px-3,Py-3,6.,6.,Color);
                P.Caja(Tx,Ty,W0,28.,P.Fondo,.91f);
                P.Txt(Tx+8.,Ty+5.,Nombre,11,Color,true,W0-16.,1);
            };
            if(A.E.Frase==1)Apunta(.53,.19,.13,.035,TEXT("Pared torácica"),P.Blanco);
            if(A.E.Frase==2){
                Apunta(.055,.656,.067,.80,TEXT("Sombra"),P.Oro);
                Apunta(.89,.621,.892,.804,TEXT("Sombra"),P.Oro);
            }else Apunta(.637,.523,.35,.725,TEXT("Línea pleural"),P.Menta);
        }
    }else P.Txt(X0,Y0+60.,TEXT("No se pudo cargar el registro"),16,P.Rojo,true,Tam,1);
    P.Caja(X,Y+Alto-4.,CajaW*(F+1.)/AstraUS::N,3.,P.Menta);
    P.Txt(X+4,Y+Alto+7.,TEXT("Gillman y Kirkpatrick   ·   2012   ·   CC BY 2.0   /   Recorte en bucle"),10,P.Gris,false,CajaW-8.);
    const double Der=X+CajaW+26.,DerW=P.W-Der-30.;
    P.Txt(Der,Y+7.,TEXT("MODELO 3D    /    SEPARACIÓN AMPLIADA"),11,P.Gris,true,DerW);
    P.Txt(Der,B-(A.VistaLimpia?57.:91.),Acum>.32?TEXT("Líquido acumulado en el modelo"):TEXT("Deslizamiento ilustrativo"),15,Acum>.32?P.Azul:P.Menta,true,DerW);
    if(!A.VistaLimpia){
        const double Bar=B-48.;
        P.Boton(X,Bar,123.,31.,TEXT("Línea pleural"),TEXT("capa.pleuraguia"),Super,10);
        P.Boton(X+129.,Bar,126.,31.,TEXT("Cámara lenta"),TEXT("capa.pleuravel"),!Normal,10);
        P.Boton(Der,Bar,155.,31.,TEXT("Simular derrame"),TEXT("capa.pleuraderrame"),Acum>.32,10);
        P.Boton(Der+162.,Bar,117.,31.,TEXT("Seguir guion"),TEXT("pleuraauto"),!A.Capas.Contains(TEXT("pleuraderrame")),10);
    }
}

