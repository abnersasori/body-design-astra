// Muestras del atlas corporal de Anatomy Astra. Base BodyParts3D / DBCLS, CC BY 4.0.
// Las alturas de los testigos son cualitativas. No se calcula presión a partir de
// caudal coronario. No se cambia la luz vascular ni se asigna lesión al riñón.
#include "AstraOrganosBypass.h"
#include "AstraDibujo.h"
#include "AstraInjerto.h"
#include "AstraRinonFocal.h"
#include "AstraVenasPulmonares.h"

namespace AstraOrganosBypass
{
namespace Referencias
{
using V=FVector;
static constexpr uint32 Arterial=0xFF9F85,Venoso=0x86C9FC,Tejido=0xF9C1AA;
static constexpr uint32 Lectura=0xFADF9B,VenaPulmonar=0xFFC587,Diferencia=0x97EDDA;

static double Suave(double a,double b,double x){return FMath::SmoothStep(a,b,x);}

struct FPlano
{
    V C;
    double Alto,Giro,Elev;
    V Frente() const {return FRotator(-Elev,Giro,0.).Vector();}
    V Derecha() const {return FRotator(0.,Giro+90.,0.).Vector();}
};

// Marcha de la mirada desde el ostio hacia el pulmón, no del flujo sanguíneo.
// Muestras[144,140,...,84] de AstraVenasDatos.inl. Las flechas originales del
// atlas mantienen el flujo fisiológico hacia la aurícula en toda la secuencia.
static const V HaciaPulmon[]={
    V(4.34498,-2.38939,44.96442),V(4.87901,-2.22860,44.90919),
    V(5.26318,-2.05519,44.74661),V(5.63517,-1.88185,44.55647),
    V(6.00142,-1.69945,44.36281),V(6.35862,-1.50584,44.16033),
    V(6.70301,-1.31386,43.92731),V(7.04599,-1.11996,43.69309),
    V(7.58688,-.80827,43.18439),V(8.14774,-.46241,42.61765),
    V(8.69118,-.12401,42.03564),V(9.22211,.19719,41.43741),
    V(9.70995,.48721,40.79575),V(10.14115,.75790,40.10659),
    V(10.51377,1.00883,39.36842),V(10.85332,1.25827,38.60687)
};

// Centros de secciones de 1257, 878 y 879 hasta la bifurcación hacia 910.
static const V HaciaRinon[]={
    V(1.236,1.090,52.146),V(1.875,-.576,52.478),V(2.250,-2.242,51.927),
    V(2.352,-3.075,51.463),V(1.967,-3.565,50.189),V(1.901,-3.742,48.499),
    V(1.799,-3.569,45.118),V(1.684,-3.219,43.428),V(1.435,-2.317,40.047),
    V(1.317,-1.824,38.357),V(1.205,-1.314,36.666),V(1.066,-.805,35.230),
    V(1.015,-.293,33.647),V(.985,.340,31.793),V(.941,.868,29.940),
    V(.913,1.378,28.086),V(.841,1.875,26.232),V(1.511,1.240,26.297),
    V(2.181,.952,26.195),V(2.851,.592,26.119),V(3.186,.391,26.081)
};

template<int32 N>
static V Punto(const V (&p)[N],double t)
{
    double total=0.;
    for(int32 j=1;j<N;++j)total+=(p[j]-p[j-1]).Size();
    double d=total*t;
    for(int32 j=1;j<N;++j){
        const double s=(p[j]-p[j-1]).Size();
        if(d<=s)return FMath::Lerp(p[j-1],p[j],d/s);
        d-=s;
    }
    return p[N-1];
}

// Dos arcos abiertos siguen la proyección del punto, sin punta de flecha ni
// partícula intraluminal. La profundidad cambia para no ocultarlos detrás de
// una pared. La distancia corresponde al visor centrado de 42° y 1,15:1.
static void Foco(FAstraDibujo& e,const FPlano& c,V punto,double u)
{
    const double v=Suave(.315,.36,u)*(1.-Suave(.69,.743,u));
    if(v<.02)return;
    const V f=c.Frente(),d=c.Derecha(),a=f^d;
    const double dist=c.Alto*1.15/(2.*FMath::Tan(FMath::DegreesToRadians(21.)));
    const V ojo=c.C-f*dist;
    const double plano=dist*.56;
    const V centro=ojo+(punto-ojo)*(plano/((punto-ojo)|f));
    const double r=.56*c.Alto*.044;
    for(double k:{0.,UE_DOUBLE_PI}){
        TArray<V> linea;
        linea.Reserve(17);
        for(int32 j=0;j<=16;++j){
            const double ang=k+(j-8)*.112*v;
            linea.Add(centro+(d*FMath::Cos(ang)+a*FMath::Sin(ang))*r);
        }
        e.Tubo(linea,r*.069*v,Lectura,8);
    }
}

// Escala local sin unidades. Un tallo fino une la base al vaso. La referencia
// inicial se conserva con una raya corta al lado de la columna ascendente.
static V Columna(FAstraDibujo& e,V origen,V base,double inicial,double final,
                 double aparece,double cambio,uint32 color)
{
    const double h=FMath::Lerp(inicial,final,cambio);
    const V p=base+V(0.,0.,h);
    if(aparece<.017)return p;
    const double w=.088*aparece;
    const V z=V(0.,0.,1.);
    e.Tubo({origen,base},.32*w,0xB6CDC9,8);
    e.Bola(origen,V(w*1.19),color,FRotator::ZeroRotator,9);
    e.Tubo({base-z*.05,p},w,color,12);
    e.Bola(p,V(w*1.82,w*1.82,w*1.33),color,FRotator::ZeroRotator,12);
    const V pie=V(.22*aparece,0.,0.);
    e.Tubo({base-pie,base+pie},w*.56,0xC0D5D5,9);
    if(final>inicial){
        const V referencia=base+z*inicial;
        e.Tubo({referencia-pie,referencia+pie},w*.42,0xFFEDD1,8);
    }
    return p;
}

struct FAnclas
{
    V Corazon=V(3.50339,7.15338,44.40012);
    // Triángulo 23 de la arteria izquierda (910). El punto se apoya en la pared anterior,
    // suficientemente lejos del cruce aparente con la vena en el encuadre de la cámara.
    V RenalA=V(2.10,1.4292288252,26.35);
    V RenalV=V(.79342,3.17158,25.38941);
    V Rinon=V(6.19503,-.29022,25.97805);
    V Cava=V(-.62986,2.26480,27.26165);
    V Aorta=V(.47744,1.62067,29.98782);
};

static FAnclas Troncos(FAstraDibujo& e,double segundos,bool pulmones,double pulso,bool conPuente)
{
    FAnclas r;
    auto& g=e.Piel[0];
    const int32 antes=e.Rotulos.Num(),n=g.V.Num();
    // El corazón, la aorta ascendente y el tronco pulmonar comparten latido.
    AstraInjerto::EnTorax(e,segundos,conPuente,pulso,true);
    // Vértice anterior del modelo ACORON03. Evitar fijar una etiqueta al aire
    // si el orden de la superficie cambia en una versión posterior del atlas.
    if(g.V.IsValidIndex(n+24787)&&(g.V[n+24787]-r.Corazon).SizeSquared()<.8)
        r.Corazon=g.V[n+24787];

    // La malla ASTREN02 trae la aorta abdominal y la cava inferior caudal.
    // El mismo nivel 1,53 conserva ambos riñones y el árbol vascular sin corte.
    e.Organos={878,1257,1675,1745};
    if(AstraRinonFocal::Listo())
        AstraRinonFocal::Construir(e,true,1.53,segundos,0,0.);
    else
        e.Organos.Append({879,1758,904,910,1687,1718,2172,2174});
    if(pulmones){
        e.Organos.Append({2242,2243,2244,2245,2246,2054,1963,2052,1183,1236});
        for(int32 j=1549;j<=1640;++j)e.Organos.Add(j);
    }
    e.Rotulos.SetNum(antes,EAllowShrinking::No);
    return r;
}

static FPlano Conjunto(FAstraDibujo& e,double u,double segundos,double pulso,bool conPuente)
{
    const FAnclas a=Troncos(e,segundos,true,pulso,conPuente);
    const double t=Suave(0.,1.,u);
    e.Rotulo(V(7.70011,4.38462,49.70025),TEXT("Pulmón izq."),1,3.46,Tejido);
    e.Rotulo(a.Corazon,TEXT("Corazón"),-1,1.57,Arterial);
    if(u<.54)e.Rotulo(a.Cava,TEXT("Cava inferior"),-1,-2.34,Venoso);
    else e.Rotulo(a.Aorta,TEXT("Aorta"),-1,-1.84,Arterial);
    e.Rotulo(a.Rinon,TEXT("Riñón izq."),1,-3.07,Tejido);
    return {V(.2,0.,38.4),50.4-1.5*t,-99.+9.*t,4.-3.*t};
}

static FPlano Pulmon(FAstraDibujo& e,double u,double segundos,double auricula)
{
    const int32 antes=e.Rotulos.Num();
    AstraVenasPulmonares::Construir(e,0.,segundos,1);
    e.Rotulos.SetNum(antes,EAllowShrinking::No);

    const double t=Suave(.36,.69,u),aparece=Suave(.57,.69,u),cambio=Suave(.69,.92,u);
    const FPlano c={FMath::Lerp(V(2.18,-2.10,45.8),V(7.35,-.65,42.52),t),
                    15.65-.46*t,90.5-2.*t,.2+1.7*t};
    Foco(e,c,Punto(HaciaPulmon,t),u);
    const V presion=Columna(e,HaciaPulmon[7],V(7.69,-8.9,44.01),.8,auricula>0.?.1*auricula:1.8,
                            aparece,auricula>0.?1.:cambio,VenaPulmonar);
    e.Rotulo(V(1.161,-2.741,46.392),TEXT("Aurícula izq."),1,2.3,Arterial);
    e.Rotulo(HaciaPulmon[3],TEXT("Vena pulm. izq."),t<.45?-1:1,t<.45?-.73:-.85,VenaPulmonar);
    if(t>.60)e.Rotulo(V(11.45305,-4.89993,41.89999),TEXT("Pulmón izq."),-1,-2.45,Tejido);
    if(aparece>.48)e.Rotulo(presion,TEXT("Presión venosa"),-1,3.14,VenaPulmonar);
    return c;
}

static FPlano Rinon(FAstraDibujo& e,double u,double segundos,double aorta,double venosa,double pulso,bool conPuente)
{
    const FAnclas a=Troncos(e,segundos,false,pulso,conPuente);
    // El primer tramo del relato sigue la aorta. Al nombrar la arteria y la vena ya estamos en la cara anterior.
    // La escala de presión aparece después, cuando se plantea el gradiente. La sala conserva las mismas entradas.
    const double t=Suave(.032,.234,u),aparece=Suave(.555,.69,u),cambio=Suave(.69,.92,u);
    const V p=Punto(HaciaRinon,t);
    const V linea=FMath::Lerp(HaciaRinon[0],HaciaRinon[20],t);
    const V centro=FMath::Lerp(V(1.35,-1.26,46.2),V(3.08,1.04,25.80),t)
                  +(p-linea)*(.36*FMath::Sin(UE_DOUBLE_PI*t));
    const FPlano c={centro,24.2-7.8*t,157.+109.*Suave(.016,.226,u),8.+6.*t};
    // La guía indica posición en pantalla, no rapidez de la sangre. Se extingue tras identificar la estructura.
    if(u<.25)Foco(e,c,p,.30+.45*Suave(.01,.25,u));
    else if(u<.36)Foco(e,c,a.Rinon,.307+.45*Suave(.25,.36,u));
    else if(u<.43)Foco(e,c,a.RenalA,.307+.45*Suave(.36,.43,u));
    else if(u<.55)Foco(e,c,a.RenalV,.307+.45*Suave(.43,.55,u));
    // Ambas columnas nacen en el mismo plano y usan la misma escala gráfica en mmHg.
    constexpr double factor=.036;
    const V pv=Columna(e,a.RenalV,V(1.93,3.48,27.37),factor*5.,factor*(venosa>0.?venosa:18.),aparece,venosa>0.?1.:cambio,Venoso);
    const V pa=Columna(e,a.RenalA,V(3.29,3.48,27.37),factor*85.,factor*(aorta>0.?aorta:85.),aparece,aorta>0.?1.:cambio,Arterial);
    if(aparece>.017){
        const V desde=V(2.61,3.48,pv.Z),hasta=V(2.61,3.48,pa.Z);
        const V pie=V(.146*aparece,0.,0.);
        e.Tubo({desde-pie,desde+pie},.039*aparece,Diferencia,8);
        e.Tubo({hasta-pie,hasta+pie},.039*aparece,Diferencia,8);
        e.Tubo({desde,hasta},.044*aparece,Diferencia,8);
    }

    if(t<.14){
        e.Rotulo(V(2.23453,-2.2842,53.28791),TEXT("Arco aórtico"),1,3.32,Arterial);
        e.Rotulo(a.Corazon,TEXT("Corazón"),-1,-1.5,Tejido);
    }else if(t<.74){
        e.Rotulo(p,TEXT("Aorta"),1,1.72,Arterial);
        e.Rotulo(t<.55?V(-1.23659,2.51636,35.85261):a.Cava,
                 TEXT("Cava inferior"),-1,-2.13,Venoso);
    }else{
        e.Rotulo(a.RenalA,TEXT("Arteria renal"),1,1.86,Arterial);
        e.Rotulo(a.RenalV,TEXT("Vena renal"),-1,-1.62,Venoso);
        e.Rotulo(a.Rinon,TEXT("Riñón izq."),1,-2.46,Tejido);
        if(u>=.43&&u<.555)e.Rotulo(a.Cava,TEXT("Cava inferior"),-1,.63,Venoso);
        if(u<.69)e.Rotulo(a.Aorta,TEXT("Aorta"),-1,2.38,Arterial);
        else e.Rotulo((pa+pv)*.5,TEXT("Gradiente"),-1,2.72,Diferencia);
    }
    return c;
}
} // Referencias

void Construir(FAstraDibujo& E,int32 Fase,double U,double Segundos,
               FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados,double PAorta,double PVenosa,double PAuricula,double Pulso,bool Puente)
{
    const double u=FMath::IsFinite(U)?FMath::Clamp(U,0.,1.):0.;
    const double s=FMath::IsFinite(Segundos)&&FMath::Abs(Segundos)<1.e7?Segundos:0.;
    const int32 previa=E.Capa;
    E.Capa=0;
    E.Organos.Reset();
    const Referencias::FPlano c=Fase<=0?Referencias::Conjunto(E,u,s,Pulso,Puente):
                               Fase==1?Referencias::Pulmon(E,u,s,PAuricula):Referencias::Rinon(E,u,s,PAorta,PVenosa,Pulso,Puente);
    CentroCM=c.C;AltoCM=c.Alto;GiroGrados=c.Giro;ElevGrados=c.Elev;
    E.Capa=previa;
}
} // AstraOrganosBypass
