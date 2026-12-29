// Atlas de Anatomy Astra, base BodyParts3D / DBCLS, CC BY 4.0.
// Los contornos son del atlas. Las texturas, la banda de gas y el movimiento
// representan relaciones anatómicas. No se reconstruye a una persona del estudio.
// Contexto fisiológico: https://pubmed.ncbi.nlm.nih.gov/15681942/
// https://pmc.ncbi.nlm.nih.gov/articles/PMC9885487/
#include "AstraAbdomenRespira.h"
#include "AstraDibujo.h"
#include "AstraVolumen.h"
#include "Serialization/MemoryReader.h"

namespace AstraAbdomenRespira
{
namespace AtlasF7
{
using V=FVector;

struct FVertice
{
    float X,Y,Z,NX,NY,NZ,W,DX,DY,DZ;
    uint8 R,G,B,A;
};
struct FParte
{
    int32 Id=0,Vistas=0;
    TArray<FVertice> P;
    TArray<int32> T;
};
struct FBorde {float Y,Z;};
struct FHueco {float Y,Inferior,Superior;};
static_assert(sizeof(FVertice)==44 && sizeof(FBorde)==8 && sizeof(FHueco)==12,"Formato toracoabdomen.bin");

struct FAtlas
{
    TArray<FParte> Partes;
    TArray<FBorde> Base;
    TArray<FHueco> Espacio;
    int32 Puntos[5]={},Indices[5]={};
    float Corte=0.f;

    bool Leer()
    {
        TArray<uint8> bytes;
        if(!FFileHelper::LoadFileToArray(bytes,*AstraDatos::Ruta(TEXT("operacion/toracoabdomen.bin")))||
           bytes.Num()<64||bytes.Num()>20000000||FMemory::Memcmp(bytes.GetData(),"ASTTOR02",8)!=0)return false;
        FMemoryReader r(bytes,true);r.Seek(8);
        auto bloque=[&](void* datos,int64 n)->bool{
            if(n<=0||r.IsError()||r.Tell()+n>r.TotalSize())return false;
            r.Serialize(datos,n);return !r.IsError();
        };
        int32 partes=0,nr=0,ng=0;
        r<<partes<<Corte<<nr<<ng;
        if(partes!=84||nr!=97||ng!=105||
           !FMath::IsFinite(Corte)||FMath::Abs(Corte-8.12f)>.001f)return false;
        Partes.Reserve(partes);
        for(int32 j=0;j<partes;++j){
            auto& m=Partes.AddDefaulted_GetRef();
            int32 nv=0,nt=0;
            r<<m.Id<<m.Vistas<<nv<<nt;
            if(r.IsError()||m.Id<431||m.Id>2246||nv<3||nv>64000||nt<1||nt>80000||
               (m.Vistas!=1&&m.Vistas!=3&&m.Vistas!=12&&m.Vistas!=16&&m.Vistas!=19))return false;
            m.P.SetNumUninitialized(nv);
            m.T.SetNumUninitialized(3*nt);
            if(!bloque(m.P.GetData(),int64(nv)*sizeof(FVertice))||!bloque(m.T.GetData(),int64(nt)*12))return false;
            for(int32 i:m.T)if(i<0||i>=nv)return false;
            for(const auto& p:m.P){
                if(!(FMath::Abs(p.X)<75.f&&FMath::Abs(p.Y)<75.f&&FMath::Abs(p.Z)<75.f&&
                     FMath::Abs(p.NX)<=1.001f&&FMath::Abs(p.NY)<=1.001f&&FMath::Abs(p.NZ)<=1.001f&&
                     p.W>=0.f&&p.W<=1.001f&&FMath::Abs(p.DX)<1.f&&FMath::Abs(p.DY)<1.f&&
                     FMath::Abs(p.DZ)<.16f))return false;
            }
            for(int32 k=0;k<5;++k)if(m.Vistas&(1<<k)){
                Puntos[k]+=nv;
                Indices[k]+=3*nt;
            }
        }
        Base.SetNumUninitialized(nr);Espacio.SetNumUninitialized(ng);
        if(!bloque(Base.GetData(),int64(nr)*sizeof(FBorde))||
           !bloque(Espacio.GetData(),int64(ng)*sizeof(FHueco))||r.Tell()!=r.TotalSize())return false;
        for(const auto& p:Base)if(!(FMath::Abs(p.Y)<12.f&&p.Z>22.f&&p.Z<44.f))return false;
        for(const auto& p:Espacio)if(!(FMath::Abs(p.Y)<12.f&&p.Inferior>25.f&&p.Superior>p.Inferior&&p.Superior<44.f))return false;
        for(int32 k=0;k<5;++k)if(!Puntos[k]||!Indices[k])return false;
        return true;
    }
};

static const FAtlas& Datos()
{
    static const FAtlas a=[](){
        FAtlas atlas;
        if(!atlas.Leer()){
            UE_LOG(LogTemp,Error,TEXT("Astra F7: falta operacion/toracoabdomen.bin o su formato es incompatible"));
            return FAtlas{};
        }
        return atlas;
    }();
    return a;
}

static double S(double a,double b,double x){return FMath::SmoothStep(a,b,x);}
static double Limitado(double x){return FMath::IsFinite(x)?FMath::Clamp(x,0.,1.):0.;}
static double Peso(V p)
{
    return (1.-.73*S(7.6,12.45,FMath::Abs(p.X)))
          *(.19+.81*S(-8.,-.9,p.Y))*(1.-.75*S(5.8,10.5,p.Y))
          *S(23.,34.,p.Z)*(1.-S(40.,53.,p.Z));
}
static V Mover(V p,double d)
{
    p.Z+=d*Peso(p);
    return p;
}

struct FRespiracion
{
    double Carga,SinGas,Torax,Abdomen;
    FRespiracion(double c,double f):Carga(c),SinGas(-1.08*f),Torax(SinGas+2.32*c),Abdomen(SinGas+.22*c){}
    double Desplazamiento(int32 id) const
    {
        if(id>=432&&id<722)return 0.;
        if(id==431||id>=2242||id==1963||id==2052||id==2054)return Torax;
        return Abdomen;
    }
};

static void Atlas(FAstraPiel& g,const FAtlas& a,const FRespiracion& r,int32 k)
{
    const int32 total=g.V.Num()+a.Puntos[k]+1600;
    g.V.Reserve(total);g.N.Reserve(total);g.C.Reserve(total);g.I.Reserve(g.I.Num()+a.Indices[k]+6000);
    for(const auto& m:a.Partes){
        if(!(m.Vistas&(1<<k)))continue;
        const int32 ini=g.V.Num();
        const double d=r.Desplazamiento(m.Id);
        // Una única deformación vertical en cúpula y parénquima adyacente.
        // W y su gradiente se calcularon en reposo. Se corrige la normal con
        // la inversa transpuesta del mismo campo para conservar la iluminación.
        for(const auto& p:m.P){
            const double nz=p.NZ/(1.+d*p.DZ);
            const V n=V(p.NX-d*p.DX*nz,p.NY-d*p.DY*nz,nz).GetSafeNormal();
            g.Vertice(V(p.X,p.Y,p.Z+d*p.W),n,FColor(p.R,p.G,p.B,p.A));
        }
        for(int32 j=0;j<m.T.Num();j+=3)g.Cara(ini+m.T[j],ini+m.T[j+1],ini+m.T[j+2]);
    }
}

static constexpr uint32 Musculo=0xFFAB86,Pulmon=0xFFBED1,Estomago=0xFFDCA3,
    Hueso=0xEFE1C8,Via=0xFFE3BC,Gas=0x71ECD8,Referencia=0xFFE6AB;

// Color de lectura sobre la cara del corte. El CO2 real es incoloro.
// Los límites son las intersecciones de la envolvente EXTERIOR del estómago
// y la cara abdominal del diafragma con el mismo plano sagital izquierdo.
static V Peritoneo(FAstraPiel& g,const FAtlas& a,const FRespiracion& r,bool detalle)
{
    const int32 n=a.Espacio.Num();
    const int32 marca=2*n/3;
    V punto=V::ZeroVector;
    const int32 inicio=g.V.Num();
    constexpr int32 Filas=6;
    const double t[Filas]={0.,.065,.32,.68,.94,1.};
    const uint32 colores[Filas]={0x68D7C5,0x379FA7,0x276F84,0x2C798A,0x3DA4AB,0x75D9C9};
    FLinearColor paleta[Filas];
    for(int32 j=0;j<Filas;++j){
        const float valor=float(.63+.37*S(.015,.32,r.Carga));
        paleta[j]=AstraColor(colores[j])*valor;
    }
    for(int32 i=0;i<n;++i){
        const auto& h=a.Espacio[i];
        const double u=double(i)/(n-1);
        const double arriba=Mover(V(a.Corte,h.Y,h.Superior),r.Torax).Z-.035;
        const double abajo=Mover(V(a.Corte,h.Y,h.Inferior),r.Abdomen).Z+.055;
        // Desvanecer el extremo del resaltado. No hay una pared lateral
        // anatómica que cierre el espacio peritoneal en esos dos puntos.
        const double margen=FMath::Min(1.,FMath::Min(u/.18,(1.-u)/.14));
        const double arco=.008+.992*FMath::Sqrt(margen*(2.-margen));
        const double franja=FMath::Max(0.,arriba-abajo)*r.Carga;
        const double amplitud=franja*arco;
        const double pie=arriba-franja*(.53+.47*arco);
        const float luz=float(.17+.83*S(0.,.23,u)*S(0.,.21,1.-u));
        // En detalle se identifica la zona superior de la banda para que
        // el rótulo no se confunda con la línea de la cúpula de referencia.
        const double fraccion=detalle?.79-.10*S(.30,1.,r.Carga):.53;
        if(i==marca)punto=V(a.Corte+.016,h.Y,pie+fraccion*amplitud);
        for(int32 j=0;j<Filas;++j){
            FColor tinte=(paleta[j]*luz).ToFColor(false);
            tinte.A=255;
            g.Vertice(V(a.Corte+.016,h.Y,pie+amplitud*t[j]),V(1.,0.,0.),tinte);
            if(j&&i){
                const int32 k=inicio+i*Filas+j;
                g.Cara(k-Filas-1,k-1,k-Filas);
                g.Cara(k-Filas,k-1,k);
            }
        }
    }
    return punto;
}

// La referencia superpuesta comparte fase respiratoria con la silueta actual.
// Señala la misma arista superior del músculo antes de añadir la carga.
static V Guia(FAstraDibujo& e,const FAtlas& a,const FRespiracion& r)
{
    const auto antes=[&](int32 j){
        const auto& b=a.Base[j];
        return Mover(V(a.Corte,b.Y,b.Z),r.SinGas)+V(.088,0.,0.);
    };
    const double radio=.030*S(.25,.46,r.Carga);
    if(radio>.004){
        for(int32 j=0;j+2<a.Base.Num();j+=4){
            e.Tubo({antes(j),antes(j+1),antes(j+2)},radio,Referencia,8);
        }
    }
    return antes(29);
}

static void Camara(int32 k,double u,V& centro,double& alto,double& giro,double& eleva)
{
    struct FVista {V Centro;double Alto,Giro,Eleva;};
    // La proyección del visor desplaza el eje óptico a la izquierda. Cerca
    // de -80° se ve el torso de frente y cerca de -170° el perfil izquierdo.
    static const FVista inicio[]={
        {V(.1,.6,41.7),49.,-81.,2.},
        {V(3.4,3.55,33.2),26.,-91.,-2.},
        {V(7.45,.8,37.75),28.,-154.,3.},
        {V(7.76,.9,38.8),18.2,-168.,1.},
        {V(.3,1.,43.2),38.,-90.,-10.}
    };
    static const FVista fin[]={
        {V(1.48,3.55,33.5),30.,-86.,-1.8},
        {V(5.,3.5,34.5),23.5,-113.,-5.},
        {V(7.76,.8,38.55),24.5,-171.,1.},
        {V(7.76,.6,39.2),15.,-177.,-2.},
        {V(.12,.2,44.5),40.5,-76.,-4.5}
    };
    const auto& p=inicio[k];
    const auto& q=fin[k];
    const double t=S(0.,1.,u);
    centro=FMath::Lerp(p.Centro,q.Centro,t);
    alto=FMath::Lerp(p.Alto,q.Alto,t);
    giro=FMath::Lerp(p.Giro,q.Giro,t);
    eleva=FMath::Lerp(p.Eleva,q.Eleva,t);
}

static void Rotular(FAstraDibujo& e,const FAtlas& a,const FRespiracion& r,int32 k)
{
    if(k==0){
        e.Rotulo(Mover(V(-6.70004,8.89997,41.89668),r.Torax),TEXT("Pulmón derecho"),-1,2.6,Pulmon);
        e.Rotulo(Mover(V(-5.92510,9.19781,31.27552),r.Abdomen),TEXT("Hígado"),-1,-2.4,0xF5B6A2);
        e.Rotulo(V(12.02039,6.34995,34.33558),TEXT("Costilla"),1,3.1,Hueso);
        e.Rotulo(Mover(V(5.11349,9.39127,29.86800),r.Abdomen),TEXT("Estómago"),1,-2.2,Estomago);
        return;
    }
    if(k==1){
        e.Rotulo(Mover(V(4.18377,5.25,39.23287),r.Torax),TEXT("Diafragma"),-1,.9,Musculo);
        e.Rotulo(Mover(V(8.63980,4.10003,40.70020),r.Torax),TEXT("Base pulmonar"),1,1.2,Pulmon);
        e.Rotulo(Mover(V(4.93909,8.61867,32.43968),r.Abdomen),TEXT("Estómago"),1,-1.2,Estomago);
        return;
    }
    if(k==4){
        e.Rotulo(Mover(V(-.00338,.06003,55.18946),r.Torax),TEXT("Tráquea"),-1,1.2,Via);
        e.Rotulo(Mover(V(-7.09987,7.73989,43.30010),r.Torax),TEXT("Pulmón derecho"),-1,2.3,Pulmon);
        e.Rotulo(Mover(V(8.69988,4.10003,40.62920),r.Torax),TEXT("Base pulmonar"),1,2.2,Pulmon);
        e.Rotulo(Mover(V(4.43673,8.74323,38.57184),r.Torax),TEXT("Diafragma"),1,-2.3,Musculo);
        return;
    }

    // Puntos interiores a las caras de sección que genera generar.py.
    const bool detalle=k==3;
    e.Rotulo(Mover(V(a.Corte,-1.7,38.55),r.Torax),TEXT("Base pulmonar"),1,detalle?1.55:2.35,Pulmon);
    e.Rotulo(Mover(V(a.Corte,2.5,38.32),r.Torax),TEXT("Diafragma"),-1,1.21,Musculo);
    if(!detalle)
        e.Rotulo(Mover(V(a.Corte,1.15,33.15),r.Abdomen),TEXT("Estómago"),1,-1.94,Estomago);
    if(r.Carga>.015){
        const V p=Peritoneo(e.Piel[0],a,r,detalle);
        if(r.Carga>.10)e.Rotulo(p,TEXT("Gas peritoneal"),-1,detalle?.12:-1.12,Gas);
    }
    if(detalle&&r.Carga>.25){
        const V p=Guia(e,a,r);
        if(r.Carga>.36)e.Rotulo(p,TEXT("Cúpula sin gas"),1,-.10,Referencia);
    }
}
} // AtlasF7

void Construir(FAstraDibujo& e,int32 plano,double avance,double carga,double inspiracion,
               FVector& centro,double& alto,double& giro,double& eleva)
{
    using namespace AtlasF7;
    const int32 k=FMath::Clamp(plano,0,4);
    Camara(k,Limitado(avance),centro,alto,giro,eleva);
    const auto& a=Datos();
    if(a.Partes.IsEmpty())return;
    const FRespiracion r(Limitado(carga),Limitado(inspiracion));
    e.Capa=0;
    Atlas(e.Piel[0],a,r,k);
    Rotular(e,a,r,k);
}
} // AstraAbdomenRespira
