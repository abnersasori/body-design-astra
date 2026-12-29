#include "AstraAtlas.h"

// El volumen, la superficie abierta y los cortes se derivan de CTR2, control humano.
// El binario incluye la malla en micrómetros. El informe .json conserva la ventana,
// el umbral, el recorte, el comprobante de la descarga y la atribución de los datos.
namespace AstraAcino
{
struct FParenquimaDatos
{
    int32 NV=0,NT=0,L=0,W=0,N=0;
    double Salto=0;
    TArray<uint8> Bytes;
    TArray<FVector> V,Normales;
    TArray<int32> I;
    TArray<FColor> Colores;
    const uint8* Gris=nullptr;
    const uint8* Mascara=nullptr;
    bool Listo=false;

    FParenquimaDatos()
    {
        if(!FFileHelper::LoadFileToArray(Bytes,*AstraDatos::Ruta(TEXT("microtomografia.astra")))||
           Bytes.Num()<36||FMemory::Memcmp(Bytes.GetData(),"ACN1",4)!=0) return;
        auto Entero=[&](int64 P){int32 K=0;FMemory::Memcpy(&K,Bytes.GetData()+P,4);return K;};
        auto Real=[&](int64 P){float K=0;FMemory::Memcpy(&K,Bytes.GetData()+P,4);return K;};
        NV=Entero(4);NT=Entero(8);L=Entero(12);W=Entero(16);N=Entero(20);Salto=Real(24);
        if(NV<3||NV>300000||NT<1||NT>500000||W!=416||L!=208||N<2||N>256||
           !FMath::IsNearlyEqual(Salto,2.6,.001))return;
        int64 P=36;
        const int64 Cuenta=P+28LL*NV+12LL*NT+int64(N)*(W*W+L*L);
        if(Cuenta!=Bytes.Num())return;
        V.Reserve(NV);Normales.Reserve(NV);Colores.Reserve(NV);
        const FLinearColor Rubi=AstraColor(0xA05050),Nacar=AstraColor(0xEDA690);
        for(int32 K=0;K<NV;++K,P+=28)
        {
            const FVector Pt(Real(P),Real(P+4),Real(P+8)),Nm(Real(P+12),Real(P+16),Real(P+20));
            if(Pt.ContainsNaN()||Nm.ContainsNaN()||Pt.GetAbsMax()>500.||!FMath::IsFinite(Real(P+24)))return;
            V.Add(Pt);Normales.Add(Nm);
            const float Fr=FMath::Clamp(.88f-.78f*Real(P+24),.08f,.96f);
            Colores.Add((Rubi*(1.f-Fr)+Nacar*Fr).ToFColor(false));
        }
        I.SetNumUninitialized(3*NT);FMemory::Memcpy(I.GetData(),Bytes.GetData()+P,12LL*NT);
        for(int32 K:I)if(K<0||K>=NV)return;
        Gris=Bytes.GetData()+P+12LL*NT;Mascara=Gris+W*W*N;Listo=true;
    }

    void Corte(FAstraAtlas& A,int32 Plano,bool Contorno)const
    {
        FString Leyenda=FString::Printf(TEXT("CTR2   ·   corte %02d / %d   ·   %s"),Plano+1,N,
            Contorno?TEXT("Contorno estimado"):TEXT("Señal"));
        if(A.TexturaRM.IsValid()&&A.LeyendaRM==Leyenda)return;
        if(!A.TexturaRM.IsValid())
        {
            A.TexturaRM.Reset(UTexture2D::CreateTransient(W,W,PF_B8G8R8A8));
            if(!A.TexturaRM.IsValid())return;
            A.TexturaRM->NeverStream=true;A.TexturaRM->SRGB=true;
        }
        auto& Mem=A.TexturaRM->GetPlatformData()->Mips[0].BulkData;
        FColor* Pixel=static_cast<FColor*>(Mem.Lock(LOCK_READ_WRITE));
        const uint8* D=Gris+Plano*W*W;
        const uint8* M=Mascara+Plano*L*L;
        for(int32 J=0;J<W;++J)
        {
            for(int32 X=0;X<W;++X)
            {
                const int32 K=J*W+X,U=(J/2)*L+X/2;const uint8 B=D[K];
                const bool Borde=Contorno&&M[U]&&((X>0&&X%2==0&&!M[U-1])||
                    (X+1<W&&X%2==1&&!M[U+1])||(J>0&&J%2==0&&!M[U-L])||(J+1<W&&J%2==1&&!M[U+L]));
                Pixel[K]=Borde?FColor(45,250,215):FColor(B,B,B);
            }
        }
        Mem.Unlock();A.TexturaRM->UpdateResource();
        A.PincelRM.SetResourceObject(A.TexturaRM.Get());A.PincelRM.DrawAs=ESlateBrushDrawType::Image;
        A.LeyendaRM=Leyenda;
    }
};
}
void FAstraAtlas::MicroTC()
{
    static const AstraAcino::FParenquimaDatos D;
    if(!D.Listo){E.Dato(TEXT("Microtomografía"),TEXT("Datos no disponibles"));return;}
    const bool Dual=E.Id==TEXT("p_microtc");
    const double Guion=.5+.41*FMath::Sin(E.T*(Dual?.175:.25));
    const int32 K=FMath::Clamp(FMath::RoundToInt32((D.N-1)*(CorteRM<0?Guion:.01*CorteRM)),0,D.N-1);
    if(Dual)D.Corte(*this,K,MascaraRM&&(E.Frase>=7||CorteRM>=0||!VistaLimpia));
    const double M=(Dual?10.45:12.5)/540.8;
    const FVector Centro(Dual?-5.4:0.,0,Dual?.3:0.);
    const double H=D.L*D.Salto*M*.5;
    const double Profundidad=(K-.5*(D.N-1))*D.Salto*M;
    auto& G0=E.Piel[0];
    const int32 Inicio=G0.V.Num();
    G0.V.Reserve(Inicio+D.NV);G0.N.Reserve(Inicio+D.NV);G0.C.Reserve(Inicio+D.NV);
    G0.I.Reserve(G0.I.Num()+3*D.NT);
    for(int32 J=0;J<D.NV;++J)G0.Vertice(Centro+D.V[J]*M,D.Normales[J],D.Colores[J]);
    const bool Cortar=Dual&&(CorteRM>=0||(E.Frase>=4&&E.Frase<=5));
    for(int32 J=0;J<D.I.Num();J+=3)
    {
        const int32 A0=D.I[J],A1=D.I[J+1],A2=D.I[J+2];
        if(Cortar&&M*(D.V[A0].Y+D.V[A1].Y+D.V[A2].Y)>3.*Profundidad)continue;
        G0.Cara(Inicio+A0,Inicio+A1,Inicio+A2);
    }
    const FVector P=Centro+FVector(0,Profundidad,0);
    if(Dual)
    {
        const uint32 Tinta=0x5ED2C2;
        TArray<FVector> Marco;
        for(const FVector& V0:{FVector(-H,0,H),FVector(H,0,H),FVector(H,0,-H),FVector(-H,0,-H),FVector(-H,0,H)})Marco.Add(P+V0);
        E.Tubo(Marco,.035,Tinta,7);
        if(Cortar){E.Capa=1;E.Caja(P,FVector(H,.007,H),0x408E98);E.Capa=0;}
        E.Rotulo(P+FVector(-H,0,2.8),TEXT("Plano de corte"),-1,4.5,Tinta);
        E.Dato(TEXT("Paso original"),TEXT("0,65 µm"));
        E.Dato(TEXT("Malla a partir de vóxeles"),TEXT("2,6 µm por lado"),0xFFB9A3);
        E.Dato(TEXT("Muestra de control"),TEXT("Salditt y cols. · CC BY 4.0"));
        E.Camara(FVector(0,0,0),44.,-67.+15.*FMath::Sin(.09*E.T),14.+7.*FMath::Cos(.12*E.T));
    }
    else
    {
        E.Rotulo(Centro+FVector(-H*.7,0,H*.65),TEXT("Tejido segmentado"),-1,4.8,0xFFB9A3);
        E.Rotulo(Centro+FVector(H,0,-1),TEXT("Borde del recorte"),1,-3.3);
        E.Dato(TEXT("Microtomografía"),TEXT("Control humano · CTR2"));
        E.Dato(TEXT("Ancho del campo"),TEXT("540,8 µm"));
        E.Dato(TEXT("Superficie en falso color"),TEXT("Salditt y cols. · CC BY 4.0"));
        const double V=FMath::SmoothStep(11.,32.,E.T);
        E.Camara(FVector(0,0,0),43.-4.*FMath::Sin(V*UE_DOUBLE_PI),-110.+55.*V,5.+12.*V);
    }
}

