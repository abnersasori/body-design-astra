#include "AstraCanalCOX.h"
#include "AstraVolumen.h"

// El detalle está en un marco local de Å. Sólo se convierten a cm las posiciones
// que se entregan al atlas. Las normales se calcularon antes de la conversión.
namespace AstraCanalCOX
{
namespace ModeloCOX
{
using V = FVector;
constexpr double CmPorAngstrom = 1.e-8;
constexpr uint32 Oro = 0xFFD280;
constexpr uint32 Aqua = 0x91E4D8;
constexpr uint32 Lila = 0xC3C4FF;
constexpr uint32 Coral = 0xFFA58B;

enum EPieza : int32
{
    Dimero, SitioHumano, ParedHumana, SitioOvino, ParedOvina, Salicilato,
    EnvolventeHumana, EnvolventeOvina, NumPiezas
};
enum EAncla : int32
{
    Subunidad, Simetrica, SerHumana, Pared, SerOvina, Bromoacetilo, Bromo, Sal, NumAnclas
};

struct FPunto
{
    V Pos, N;
    FColor C;
};

struct FSuperficie
{
    TArray<FPunto> Vertices;
    TArray<int32> Indices;
};

// El binario tiene enteros y floats IEEE754 little endian. Las lecturas no
// requieren alineación de 4 bytes. El último vértice lleva el mismo formato.
struct FLector
{
    const TArray<uint8>& Datos;
    int32 Offset = 0;
    bool Cabe(int32 N) const {return N>=0 && N<=Datos.Num()-Offset;}
    uint32 Entero()
    {
        uint32 N = 0;
        FMemory::Memcpy(&N, Datos.GetData()+Offset, 4);
        Offset += 4;
        return N;
    }
    bool Punto(V& Pos)
    {
        float P[3];
        FMemory::Memcpy(P, Datos.GetData()+Offset, 12);
        Offset += 12;
        for(float C:P)
            if(!FMath::IsFinite(C) || FMath::Abs(C)>120.f) return false;
        Pos = V(P[0],P[1],P[2]);
        return true;
    }
    bool Cargar(FSuperficie& S)
    {
        if(!Cabe(8)) return false;
        const uint32 NV=Entero(), NT=Entero();
        if(!NV || !NT || NV>100000u || NT>200000u || !Cabe(int32(NV*18u+NT*12u))) return false;
        S.Vertices.Reserve(int32(NV));
        for(uint32 I=0; I<NV; ++I)
        {
            FPunto Q;
            if(!Punto(Q.Pos)) return false;
            int8 Direccion[3];
            FMemory::Memcpy(Direccion,Datos.GetData()+Offset,3);
            Offset+=3;
            Q.N = V(Direccion[0],Direccion[1],Direccion[2]);
            if(!Q.N.Normalize()) return false;
            const uint8* RGB=Datos.GetData()+Offset;
            Q.C=FLinearColor::FromSRGBColor(FColor(RGB[0],RGB[1],RGB[2])).ToFColor(false);
            Offset+=3;
            S.Vertices.Add(Q);
        }
        S.Indices.Reserve(int32(3*NT));
        for(uint32 K=0; K<3*NT; K++)
        {
            const uint32 J=Entero();
            if(J>=NV) return false;
            S.Indices.Add(int32(J));
        }
        return true;
    }
};

struct FCristales
{
    FSuperficie Secciones[NumPiezas];
    V Marca[NumAnclas];
    bool Valido=false;

    FCristales()
    {
        TArray<uint8> Datos;
        const FString Ruta=AstraDatos::Ruta(TEXT("origenes/canal_cox.bin"));
        if(!FFileHelper::LoadFileToArray(Datos,*Ruta) || Datos.Num()<16 ||
           FMemory::Memcmp(Datos.GetData(),"ASTCOX01",8)!=0) return;
        FLector L{Datos,8};
        if(L.Entero()!=uint32(NumAnclas) || L.Entero()!=uint32(NumPiezas) || !L.Cabe(12*NumAnclas)) return;
        for(V& P:Marca) if(!L.Punto(P)) return;
        for(FSuperficie& M:Secciones) if(!L.Cargar(M)) return;
        Valido=L.Offset==Datos.Num();
    }
};

static double Suave(double A,double B,double X)
{
    const double T=FMath::Clamp((X-A)/(B-A),0.,1.);
    return T*T*(3.-2.*T);
}

static FColor Intensidad(FColor C,double Factor)
{
    if(Factor>.99999) return C;
    return FColor(uint8(C.R*Factor+.5),uint8(C.G*Factor+.5),uint8(C.B*Factor+.5));
}

static void Emitir(FAstraPiel& G,const FSuperficie& M)
{
    const int32 Base=G.V.Num(), Final=Base+M.Vertices.Num();
    G.V.Reserve(Final);
    G.N.Reserve(Final);
    G.C.Reserve(Final);
    G.I.Reserve(G.I.Num()+M.Indices.Num());
    for(const FPunto& P:M.Vertices)
        G.Vertice(P.Pos*CmPorAngstrom,P.N,P.C);
    for(int32 I=0; I<M.Indices.Num(); I+=3)
        G.Cara(Base+M.Indices[I],Base+M.Indices[I+1],Base+M.Indices[I+2]);
}

// Recorte geométrico exacto. Un borde que se desplaza entre dos átomos no
// traslada sus centros ni convierte una pose en otra.
static void Recortar(FAstraPiel& G,const FSuperficie& M,int32 Eje,double Corte,double Luz)
{
    const int32 Final=G.V.Num()+M.Vertices.Num();
    G.V.Reserve(Final);
    G.N.Reserve(Final);
    G.C.Reserve(Final);
    G.I.Reserve(G.I.Num()+M.Indices.Num());
    TArray<int32> Indice;
    Indice.Reserve(M.Vertices.Num());
    for(const FPunto& P:M.Vertices)
    {
        if(P.Pos[Eje]>Corte) {Indice.Add(-1);continue;}
        Indice.Add(G.V.Num());
        G.Vertice(P.Pos*CmPorAngstrom,P.N,Intensidad(P.C,Luz));
    }
    for(int32 I=0; I<M.Indices.Num(); I+=3)
    {
        const int32* T=M.Indices.GetData()+I;
        const int32 A=Indice[T[0]], B=Indice[T[1]], C=Indice[T[2]];
        if(A<0 && B<0 && C<0) continue;
        if(A>=0 && B>=0 && C>=0) {G.Cara(A,B,C);continue;}
        int32 Puntos[4], Num=0;
        for(int32 J=0; J<3; J++)
        {
            const int32 X=T[J], Y=T[(J+1)%3];
            const bool Dentro=Indice[X]>=0;
            if(Dentro) Puntos[Num++]=Indice[X];
            if(Dentro==(Indice[Y]>=0)) continue;
            const FPunto& U=M.Vertices[X];
            const FPunto& W=M.Vertices[Y];
            const double T0=(Corte-U.Pos[Eje])/(W.Pos[Eje]-U.Pos[Eje]);
            Puntos[Num++]=G.V.Num();
            const V N=FMath::Lerp(U.N,W.N,T0).GetSafeNormal();
            G.Vertice(FMath::Lerp(U.Pos,W.Pos,T0)*CmPorAngstrom,N,Intensidad(T0<.5?U.C:W.C,Luz));
        }
        G.Cara(Puntos[0],Puntos[1],Puntos[2]);
        if(Num==4) G.Cara(Puntos[0],Puntos[2],Puntos[3]);
    }
}
} // ModeloCOX


void Construir(FAstraDibujo& e,double frase,double segundos,FVector& centro,
               double& alto,double& giro,double& eleva)
{
    using namespace ModeloCOX;
    // El reloj de frase es la única fuente de animación. Pausar o volver a una
    // frase reproduce el mismo corte incluso con otro reloj de reproducción.
    (void)segundos;
    static const FCristales D;
    const double F=FMath::Clamp(frase,2.,4.);
    const bool Ovino=F>=3.;
    const double U=F-(Ovino?3.:2.);
    // El ácido salicílico completo queda por encima del pie de procedencia.
    const V Sitio(-.45,.30,-2.80);
    if(!Ovino)
    {
        const double Viaje=Suave(.115,.67,U);
        const double Acerca=Suave(.67,.985,U);
        const double Orbita=Suave(0.,.78,U);
        const double H=104.*FMath::Pow(17.9/104.,Viaje);
        // En un acercamiento exponencial el desplazamiento lineal en pantalla
        // resulta de interpolar el centro en proporción al campo restante.
        centro=FMath::Lerp(Sitio,V(18.,5.,5.),(H-17.9)/(104.-17.9))*CmPorAngstrom;
        alto=(H-Acerca)*CmPorAngstrom;
        giro=-71.-16.*Orbita;
        eleva=10.-7.*Orbita;
    }
    else
    {
        // Nuevo cristal a partir de un corte directo, sin transformar el humano.
        // El primer instante comparte exactamente la última cámara de 6Y3C.
        const double S=Suave(.025,.96,U);
        centro=FMath::Lerp(Sitio,V(-.85,.50,-3.34),S)*CmPorAngstrom;
        alto=(16.9-1.35*S)*CmPorAngstrom;
        giro=-87.+11.*S;
        eleva=3.-5.5*S;
    }
    if(!D.Valido)
    {
        e.Rotulo(centro,TEXT("COX-1 sin datos"),1,0.,Coral);
        return;
    }
    auto Marca=[&](EAncla A,const TCHAR* Nombre,int32 Lado,double Alt,uint32 Color)
    {
        e.Rotulo(D.Marca[A]*CmPorAngstrom,Nombre,Lado,Alt,Color);
    };
    FAstraPiel& G=e.Piel[0];
    const FSuperficie* M=D.Secciones;
    if(!Ovino)
    {
        const double Frontal=Suave(.145,.432,U);
        const double Revelado=Suave(.588,.722,U);
        if(Frontal<=0.) Emitir(G,M[Dimero]);
        else if(Revelado<1.)
            Recortar(G,M[Dimero],1,54.-54.78*Frontal,1.-.96*Revelado);
        if(Revelado>=1.) Emitir(G,M[ParedHumana]);
        else if(Revelado>0.)
            Recortar(G,M[ParedHumana],0,-14.+28.*Revelado,1.);
        Emitir(G,M[SitioHumano]);
        if(U>=.79) Emitir(e.Piel[1],M[EnvolventeHumana]);

        if(U<.238)
        {
            Marca(Subunidad,TEXT("Subunidad 1"),-1,2.2,Aqua);
            Marca(Simetrica,TEXT("Subunidad 2"),1,2.5,Lila);
        }
        if(U>.411) Marca(SerHumana,TEXT("Serina 529"),1,.6,Oro);
        if(U>.705) Marca(Pared,TEXT("Pared del canal"),-1,3.,Aqua);
    }
    else
    {
        Emitir(G,M[ParedOvina]);
        Emitir(G,M[SitioOvino]);
        Emitir(G,M[Salicilato]);
        Emitir(e.Piel[1],M[EnvolventeOvina]);
        Marca(SerOvina,TEXT("Serina 530"),1,.48,Oro);
        Marca(Bromoacetilo,TEXT("Bromoacetilo"),-1,2.68,Coral);
        Marca(Sal,TEXT("Ácido salicílico"),-1,-2.40,Lila);
    }
}
} // AstraCanalCOX
