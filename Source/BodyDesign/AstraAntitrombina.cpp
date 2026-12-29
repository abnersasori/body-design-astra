// RCSB PDB 1TB6, Li y cols. (2004), doi:10.1038/nsmb811.
// Complejo cristalográfico con el mimético SR123781 y trombina S195A.
// No se añaden factor Xa, moléculas del preparado clínico ni pasos de reacción.
#include "AstraAntitrombina.h"
#include "AstraVolumen.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"

namespace AstraAntitrombina
{
namespace Archivo1TB6
{
constexpr double AngstromCM=1.e-8;
constexpr int32 Inicio=52;

static uint32 U32(const uint8* P)
{
    return uint32(P[0])|(uint32(P[1])<<8)|(uint32(P[2])<<16)|(uint32(P[3])<<24);
}

static int32 U16(const uint8* P)
{
    return int32(P[0])|(int32(P[1])<<8);
}

static double Normal(const uint8* P)
{
    const int32 Valor=U16(P);
    return (Valor<32768?Valor:Valor-65536)/32767.;
}

static double Real(const uint8* P)
{
    static_assert(sizeof(float)==4,"1TB6 requiere floats de 32 bits");
    const uint32 Bits=U32(P);
    float R;
    FMemory::Memcpy(&R,&Bits,sizeof(float));
    return double(R);
}

static FVector Punto(const uint8* P)
{
    return FVector(Real(P),Real(P+4),Real(P+8));
}

static bool Valido(const FVector& V)
{
    return FMath::Abs(V.X)<120. && FMath::Abs(V.Y)<120. && FMath::Abs(V.Z)<120.;
}

static uint32 Adler(const uint8* P,int32 N)
{
    // Igual que zlib.adler32 en el generador. Se omite la propia suma.
    uint32 A=1,B=0;
    auto Tramo=[&](int32 Desde,int32 Hasta)
    {
        for(int32 I=Desde;I<Hasta;){
            const int32 Fin=FMath::Min(I+4096,Hasta);
            for(;I<Fin;++I){ A+=P[I]; B+=A; }
            A%=65521;
            B%=65521;
        }
    };
    Tramo(0,36);
    Tramo(40,N);
    return (B<<16)|A;
}

struct FCamara
{
    FVector Centro=FVector::ZeroVector;
    double Alto=0.,Giro=0.,Elev=0.;
};

struct FCristal
{
    FAstraPiel Malla;
    TArray<FCamara> Planos;
    int32 Ancla[3]={};
    bool Listo=false;

    bool Leer()
    {
        const FString Ruta=AstraDatos::Ruta(TEXT("operacion/antitrombina.bin"));
        const int64 Tam=IFileManager::Get().FileSize(*Ruta);
        if(Tam<=Inicio || Tam>20000000)return false;
        TArray<uint8> Datos;
        if(!FFileHelper::LoadFileToArray(Datos,*Ruta) || int64(Datos.Num())!=Tam)return false;
        const uint8* D=Datos.GetData();
        if(FMemory::Memcmp(D,"AST1TB6",8)!=0 || U32(D+8)!=1)return false;
        const uint32 NV=U32(D+12),NF=U32(D+16),NI=U32(D+20),NT=U32(D+24);
        const uint32 NB=U32(D+28),NP=U32(D+32);
        if(NV<3 || NV>250000 || NF<1 || NF>500000 || NP<2 || NP>1201)return false;
        if(!NI || !NT || !NB || uint64(NI)+NT+NB>=NV)return false;
        if(Inicio+24LL*NV+12LL*NF+24LL*NP!=Tam || Adler(D,Datos.Num())!=U32(D+36))return false;
        const uint32 A=U32(D+40),B=U32(D+44),C=U32(D+48);
        if(A>=NI || B<NI || B>=NI+NT || C<NI+NT || C>=NI+NT+NB)return false;
        Ancla[0]=int32(A);
        Ancla[1]=int32(B);
        Ancla[2]=int32(C);
        Malla.V.Reserve(int32(NV));
        Malla.N.Reserve(int32(NV));
        Malla.C.Reserve(int32(NV));
        Malla.I.Reserve(int32(NF)*3);
        const uint8* P=D+Inicio;
        constexpr int32 Maximos[]={3271,2413,278,293};
        for(uint32 I=0;I<NV;++I,P+=24){
            const int32 Grupo=I<NI?0:I<NI+NT?1:I<NI+NT+NB?2:3;
            const int32 Origen=U16(P+22);
            if(P[21]!=Grupo || Origen<1 || Origen>Maximos[Grupo])return false;
            const FVector V=Punto(P);
            const FVector N(Normal(P+12),Normal(P+14),Normal(P+16));
            if(!Valido(V) || FMath::Abs(N.SizeSquared()-1.)>.002)return false;
            const uint32 RGB=uint32(P[18])<<16|uint32(P[19])<<8|uint32(P[20]);
            Malla.Vertice(V*AngstromCM,N.GetSafeNormal(),AstraColor(RGB).ToFColor(false));
        }
        for(uint32 I=0;I<NF;++I,P+=12){
            const uint32 J=U32(P),K=U32(P+4),L=U32(P+8);
            if(J>=NV || K>=NV || L>=NV || J==K || K==L || L==J)return false;
            Malla.Cara(int32(J),int32(K),int32(L));
        }
        Planos.Reserve(int32(NP));
        for(uint32 I=0;I<NP;++I,P+=24){
            FCamara V;
            V.Centro=Punto(P);
            V.Alto=Real(P+12);
            V.Giro=Real(P+16);
            V.Elev=Real(P+20);
            if(!Valido(V.Centro) || !(V.Alto>14. && V.Alto<200. &&
               FMath::Abs(V.Giro)<85. && FMath::Abs(V.Elev)<85.))return false;
            V.Centro*=AngstromCM;
            V.Alto*=AngstromCM;
            Planos.Add(V);
        }
        return P==D+Tam;
    }

    FCristal()
    {
        Listo=Leer();
        if(!Listo){
            Malla.V.Empty();
            Malla.N.Empty();
            Malla.C.Empty();
            Malla.I.Empty();
            Planos.Empty();
        }
    }

    void Agregar(FAstraPiel& G) const
    {
        // El visor reescala V al transferir la malla. Cada actualización
        // recibe una copia limpia en cm y conserva los buffers de la vista.
        const int32 Desplazamiento=G.V.Num();
        G.V.Append(Malla.V);
        G.N.Append(Malla.N);
        G.C.Append(Malla.C);
        if(!Desplazamiento)G.I.Append(Malla.I);
        else{
            G.I.Reserve(G.I.Num()+Malla.I.Num());
            for(const int32 I:Malla.I)G.I.Add(Desplazamiento+I);
        }
    }
};
} // namespace Archivo1TB6

bool Construir(FAstraDibujo& E,double Frase,double Segundos,FVector& CentroCM,
               double& AltoCM,double& GiroGrados,double& ElevGrados)
{
    using namespace Archivo1TB6;
    // La locución determina el recorrido. Pausar y volver a un instante
    // reproduce la misma escena sin modificar el reloj de la aplicación.
    (void)Segundos;
    if(!(Frase>=2. && Frase<4.))return false;
    static const FCristal Cristal;
    if(!Cristal.Listo)return false;
    const int32 Fin=Cristal.Planos.Num()-1;
    const double Paso=(Frase-2.)*.5*Fin;
    const int32 Id=FMath::Min(int32(Paso),Fin-1);
    const double U=Paso-Id;
    const FCamara& A=Cristal.Planos[Id];
    const FCamara& B=Cristal.Planos[Id+1];
    CentroCM=FMath::Lerp(A.Centro,B.Centro,U);
    AltoCM=FMath::Lerp(A.Alto,B.Alto,U);
    GiroGrados=FMath::Lerp(A.Giro,B.Giro,U);
    ElevGrados=FMath::Lerp(A.Elev,B.Elev,U);

    Cristal.Agregar(E.Piel[0]);
    const auto& V=Cristal.Malla.V;
    E.Rotulo(V[Cristal.Ancla[0]],TEXT("Antitrombina"),-1,+.130*AltoCM,0x72E9D1);
    E.Rotulo(V[Cristal.Ancla[1]],TEXT("Trombina"),+1,+.065*AltoCM,0xFFB574);
    E.Rotulo(V[Cristal.Ancla[2]],TEXT("Mimético SR123781"),+1,-.145*AltoCM,0xD0BDFF);
    return true;
}
} // namespace AstraAntitrombina
