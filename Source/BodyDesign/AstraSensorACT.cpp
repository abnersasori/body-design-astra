#include "AstraSensorACT.h"
#include "AstraDibujo.h"

// Corte didáctico de un detector electromecánico. Eje Y a lo largo del tubo.
// La muestra y el imán se ven desde el extremo del tubo omitido en el corte.
namespace AstraSensorACT {
namespace Detalle {
using V=FVector;
using E=FAstraDibujo;
constexpr double vuelta=2.*UE_DOUBLE_PI;
constexpr uint32 acero=0x8EAEC0,claro=0xC9E0E8,noche=0x1B3444,oceano=0x26506A,
    oro=0xFFC069,verde=0x79EAD2,vino=0x85031A,rojo=0xDF454A;
static V Radial(double a,double r,double y){return V(r*FMath::Sin(a),y,-r*FMath::Cos(a));}
static FColor Color(uint32 c,double f=1.){
    FColor out=(AstraColor(c)*float(f)).ToFColor(false);out.A=255;return out;
}
struct Punto {double R,Y;};
static void Torno(E& e,uint32 c,const TArray<Punto>& perfil,V origen=V::ZeroVector,
                  double desde=0.,double hasta=vuelta,int n=96,double pulido=.4){
    auto& g=e.Piel[e.Capa];const int base=g.V.Num(),s=n+1;
    for(int j=0;j<perfil.Num();++j){
        const auto& ant=perfil[FMath::Max(0,j-1)];
        const auto& sig=perfil[FMath::Min(perfil.Num()-1,j+1)];
        const double dr=sig.R-ant.R,dy=sig.Y-ant.Y;
        for(int i=0;i<=n;i++){
            const double a=FMath::Lerp(desde,hasta,double(i)/n);
            const V normal=Radial(a,dy,-dr).GetSafeNormal();
            const double f=.91+.085*FMath::Cos(a*3.-1.1)+pulido*(
                FMath::Pow(FMath::Max(0.,FMath::Cos(2.*a-.78)),34.)+
                .82*FMath::Pow(FMath::Max(0.,FMath::Cos(2.*a+1.7)),54.));
            g.Vertice(origen+Radial(a,perfil[j].R,perfil[j].Y),normal,Color(c,f));
            if(!j||!i)continue;
            const int k=base+j*s+i;
            g.Cara(k-s-1,k-1,k);g.Cara(k-s-1,k,k-s);
        }
    }
}

static void Anillo(E& e,uint32 c,double r,double z,double esp,double largo,V eje=V::ZeroVector){
    const double d=FMath::Min(esp*.29,largo*.13);
    Torno(e,c,{{r-d,z-largo},{r,z-largo+d},{r,z-d},{r-d,z},{r-esp+d,z},{r-esp,z-d},{r-esp,z-largo},{r-d,z-largo}},eje);
}
static void Rodillo(E& e,V eje,double angulo){
    Torno(e,noche,{{.01,-2.68},{.345,-2.68},{.361,-2.63},{.361,-.08},{.335,-.03},{.001,-.03}},eje);
    for(int i=0;i<5;++i)Anillo(e,oceano,.363,-.37-i*.41,.02,.066,eje);
    Anillo(e,acero,.313,.022,.10,.084,eje);
    Anillo(e,noche,.208,.021,.177,.062,eje);
    Torno(e,claro,{{.142,.025},{.126,.052},{.005,.052}},eje,angulo,angulo+vuelta,6);
    Torno(e,verde,{{.32,.022},{.221,.022}},eje,angulo,angulo+.42,8);
}
static void Mecanismo(E& e,Estado m){
    // Casete posterior, dos rodillos y ventana de lectura. El soporte sigue fijo.
    const uint32 luz=m.Detectado?verde:oro;
    Torno(e,noche,{{.001,-3.05},{1.703,-3.05},{1.804,-2.94},{1.804,-2.63},{1.747,-2.55},{.001,-2.55}});
    Anillo(e,oceano,1.712,-2.52,.238,.066);
    Anillo(e,acero,1.593,-2.506,.024,.041);
    Anillo(e,noche,1.325,-2.39,.113,.173);
    Anillo(e,claro,1.272,-2.383,.041,.08);
    for(int i=0;i<8;++i){
        V pos=Radial((i+.5)*vuelta/8,1.593,-2.483);
        Torno(e,acero,{{.081,-.051},{.084,0.},{.072,.017},{.001,.017}},pos,0.,vuelta,24);
        Torno(e,noche,{{.043,.018},{.001,.018}},pos,.192,.192+vuelta,6);
    }
    for(double lado:{-1.,1.}){
        const V eje=Radial(lado*.789,1.523,0.);
        Rodillo(e,eje,-3.21*m.Tubo+lado*.36);
        e.Caja(V(eje.X,-1.46,-1.553),V(.208,1.13,.261),noche);
        e.Caja(V(eje.X,-1.46,-1.655),V(.218,1.144,.042),acero);
    }
    // Un lector fuera del tubo permite relacionar el imán con su posición.
    e.Caja(V(0.,-1.035,-1.83),V(1.472,1.61,.127),noche);
    e.Caja(V(0.,-1.045,-1.699),V(1.472,1.594,.018),acero);
    e.Caja(V(0.,-.118,-1.539),V(.387,.786,.176),oceano);
    e.Caja(V(0.,-.118,-1.352),V(.354,.752,.035),acero);
    e.Caja(V(0.,-.118,-1.262),V(.291,.719,.067),noche);
    e.Caja(V(0.,.675,-1.53),V(.292,.022,.051),0x071320);
    e.Caja(V(0.,.702,-1.53),V(.251,.01,.033),luz);
    for(int i=-2;i<=2;++i)e.Caja(V(.113*i,.61,-1.267),V(.024,.011,.042),luz);
}
static void Tubo(E& e,Estado m){
    Anillo(e,acero,1.15,-1.97,.119,.464);
    Anillo(e,oceano,1.164,-2.132,.079,.153);
    e.Capa=1;
    Torno(e,0x739DAF,{{1.127,-2.04},{1.127,.66},{1.111,.687},{1.044,.687},{1.028,.657},{1.028,-2.04}});
    e.Capa=0;
    Torno(e,noche,{{1.036,-2.021},{.001,-2.021}});
    Anillo(e,oceano,1.161,-1.392,.126,.143);
    Anillo(e,acero,1.157,-.047,.064,.086);
    Anillo(e,0x95B2C4,1.134,.68,.105,.095);
    Torno(e,claro,{{1.128,.675},{1.115,.707},{1.078,.707},{1.07,.692}},V::ZeroVector,0.,vuelta,144,1.23);
    for(int i=0;i<18;i++){
        const double a=m.Tubo+i*vuelta/18.;
        const bool referencia=!i;
        Torno(e,referencia?0xFFE5B2:oceano,{{1.124,.71},{1.061,.71}},V::ZeroVector,a-.015,a+(referencia?.181:.015),4);
        if(i%3==0)Torno(e,referencia?oro:acero,{{1.137,.286},{1.137,.627}},V::ZeroVector,a-.013,a+(referencia?.161:.013),6);
    }
    // Reflejos lineales conservan la continuidad del vidrio.
    for(double a:{-1.63,1.91,2.32,3.71})
        Torno(e,0xB0CDDD,{{1.133,-1.884},{1.133,.59}},V::ZeroVector,a,a+.015,4,1.27);
}
static V Girar(V pos,double angulo){
    const double si=FMath::Sin(angulo),co=FMath::Cos(angulo);
    return V(pos.X*co-pos.Z*si,pos.Y,pos.X*si+pos.Z*co);
}
static void Muestra(E& e,Estado m){
    const double a=m.Iman;
    // Semicilindro visible en sección. El menisco se une con su borde.
    Torno(e,vino,{{.001,-1.99},{1.022,-1.99},{1.022,.46},{1.01,.496},{.988,.507},{.012,.502},{.001,.499}},V::ZeroVector,
        a-.25*vuelta,a+.25*vuelta,114,.54);
    // Gradiente de profundidad de la superficie hacia el fondo.
    auto& g=e.Piel[0];const int base=g.V.Num();
    const int n=38;
    for(int j=0;j<=n;j++){
        const double q=double(j)/n;
        const V normal=Girar(V(0.,0.,1.),a);
        for(int i=0;i<=n;i++){
            const double x=2.*i/n-1.;
            const double z=.045*FMath::Pow(FMath::Abs(x),11.)+.022*FMath::Pow(q,13.);
            g.Vertice(Girar(V(x*1.022,-1.992+q*2.498,z),a),normal,Color(0xAC1A25,.54+q*.46+.24*FMath::Sin(5.*q+3.*x)));
            if(j&&i){
                const int k=base+j*(n+1)+i;
                g.Cara(k-n-2,k-n-1,k);g.Cara(k-n-2,k,k-1);
            }
        }
    }
    e.Tubo({Girar(V(-1.02,.512,.018),a),Girar(V(-.78,.512,0.),a),Girar(V(.8,.512,.005),a),Girar(V(1.02,.512,.018),a)},.012,0xD35255,8);
    // Fibras esquemáticas. Nunca se interpretan como una micrografía de la muestra.
    if(m.Fibrina>.004){
        for(int i=0;i<34;++i){
            const double u=FMath::Clamp(1.9*m.Fibrina-(i%13)*.067,0.,1.);
            if(u<.004)continue;
            V ini=Radial(.089*(i%9-4),.902,.544);
            const double dest=-1.44+2.88*((i*37)%43)/42.;
            const V fin=Radial(dest,.34+.592*((i*31)%37)/36.,.543);
            TArray<V> fibra;
            for(int j=0;j<=9;j++){
                const double t=u*j/9.;
                const V linea=FMath::Lerp(ini,fin,t);
                const double desv=.038*FMath::Sin(9.*t+.85*i);
                fibra.Add(Girar(linea+V(desv,((i%4)-2)*.008,-.3*desv),a));
            }
            e.Tubo(fibra,.005+.003*(i%3),i%4?0xCC494B:0xE59378,6);
        }
    }
    // El frente del imán queda en el plano del corte.
    const V iman=Radial(a,.811,.63);
    Torno(e,0xC5833E,{{.02,-1.482},{.191,-1.482},{.205,-1.443},{.205,-.039},{.196,.005},{.172,.018},{.001,.018}},iman);
    Anillo(e,oro,.195,.029,.043,.058,iman);
    Anillo(e,noche,.138,.035,.025,.028,iman);
    Torno(e,0xFFF1BB,{{.095,.026},{.078,.055},{.001,.056}},iman);
}
}
void Construir(FAstraDibujo& e,double frase,FVector& centro,double& alto,double& giro,double& eleva){
    using namespace Detalle;
    const auto m=En(frase);
    Mecanismo(e,m);
    Tubo(e,m);
    Muestra(e,m);
    const double k=FMath::SmoothStep(4.07,5.076,frase);
    const double b=FMath::SmoothStep(6.1,7.,frase);
    centro=V(0.,FMath::Lerp(-.96,.13,k),-.245);
    alto=5.6-1.44*k+.17*b;
    giro=-37.-33.*k+8.*b;eleva=12.1-9.*k+2.32*b;
    e.Rotulo(Radial(2.22,1.128,.709),TEXT("Tubo giratorio"),1,.64,claro);
    e.Rotulo(Girar(V(-.526,.548,-.292),m.Iman),m.Fibrina>.92?TEXT("Coágulo"):TEXT("Sangre"),-1,.13,0xFF9C96);
    e.Rotulo(Radial(m.Iman,.811,.685),TEXT("Imán"),1,-.02,oro);
    e.Rotulo(V(0.,.727,-1.515),TEXT("Detector fijo"),-1,-.26,verde);
}
}