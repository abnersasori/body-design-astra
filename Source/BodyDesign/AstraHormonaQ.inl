// Se incluye una vez en el anfitrión de la lección de gastrectomía.
// Las unidades locales son µm en 9, cm en 12 y Å en las escenas moleculares.
// La conversión a cm se hace UNA vez, al final. Así se conservan las normales
// y los radios de las primitivas también al dibujar a escala nanométrica.
#include "AstraDibujo.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace AstraHormonaQ
{
namespace DetalleQ
{
using V=FVector;
using D=FAstraDibujo;
enum PiezaQ : int32
{
    R6, Hormona, ProteinaG, R7, Farmaco, Fragmento,
    BordeIzq, FondoIzq, BordeDer, FondoDer, BicapaPosterior,
    Encefalo, Epitelio, Granulos, Capilar, CantidadQ
};
constexpr uint32 OroQ=0xFFC169, AguaQ=0x79E0CD, LilaQ=0xDDA5FD;
constexpr uint32 CieloQ=0xA1D6F1, RosaQ=0xF9AF99, MentaQ=0xB0E782;
static double S(double a,double b,double v){return FMath::SmoothStep(a,b,v);}
static double Dos(double a,double b,double u){return a+(b-a)*u;}
static double Pulso(double a,double b,double u)
{
    const double q=FMath::Clamp((u-a)/(b-a),0.,1.);
    return 16.*q*q*(1.-q)*(1.-q);
}
struct ClaveQ {int N; double U,X,Y,Z,H,G,E;};
static const ClaveQ TomasQ[]={
    {9,0.,2.25,0.,13.63,38.3,-98.,6.2},
    {9,.27,.66,0.,13.15,36.7,-96.,4.8},
    {9,.41,0.,0.,12.74,34.25,-94.,4.6},
    {9,.71,0.,0.,5.25,21.4,-88.,3.5},
    {9,1.,.37,0.,2.31,14.9,-83.,2.2},
    {10,0.,0.,0.,3.7,178.,-106.,18.},
    {10,.28,0.,0.,5.,125.,-95.,12.},
    {10,.57,-5.6,0.,3.1,81.,-83.,6.},
    {10,1.,0.,0.,17.,119.,-94.,9.},
    {11,0.,0.,0.,17.,119.,-94.,9.},
    {11,.27,0.,0.,24.,81.,-103.,10.},
    {11,.5,-1.1,0.,22.,70.,-110.,14.},
    {11,.72,0.,0.,3.,111.,-94.,6.},
    {11,1.,0.,0.,-9.,213.,-81.,4.},
    {12,0.,-2.4,0.,0.,23.5,-113.,9.},
    {12,.42,-2.25,0.,.25,21.45,-92.,6.},
    {12,.78,-1.83,0.,.41,20.65,-80.,5.},
    {12,1.,-1.93,0.,0.,22.47,-72.,7.},
    {13,0.,0.,0.,20.,141.,-106.,9.},
    {13,.32,0.,0.,24.,96.,-98.,7.},
    {13,.64,-1.2,0.,26.,72.,-81.,5.},
    {13,1.,0.,0.,21.,142.,-90.,4.},
    {14,0.,0.,0.,21.,142.,-90.,4.},
    {14,.30,0.,0.,22.5,116.,-90.,7.},
    {14,.51,0.,0.,25.,101.,-90.,10.},
    {14,.70,0.,0.,25.,104.,-90.,11.},
    {14,1.,0.,0.,21.,141.,-90.,5.}
};
static void CamaraQ(int n,double u,V& centro,double& alto,double& giro,double& eleva)
{
    for(int i=1;i<int(UE_ARRAY_COUNT(TomasQ));++i)
    {
        const auto& a=TomasQ[i-1];const auto& b=TomasQ[i];
        if(a.N!=n||b.N!=n||u>b.U)continue;
        const double s=S(a.U,b.U,u);
        alto=a.H*FMath::Pow(b.H/a.H,s);
        const double v=FMath::Abs(b.H-a.H)<1.e-6?s:(alto-a.H)/(b.H-a.H);
        centro=V(Dos(a.X,b.X,v),Dos(a.Y,b.Y,v),Dos(a.Z,b.Z,v));
        giro=Dos(a.G,b.G,s);
        eleva=Dos(a.E,b.E,s);
        return;
    }
}
struct VerticeQ {V Pos,Normal;FColor Color;};
struct GrupoQ
{
    TArray<VerticeQ> P;
    TArray<int32> I;
    V Ancla[2]={V::ZeroVector,V::ZeroVector};
};
static uint32 EnteroQ(const uint8* p)
{
    return uint32(p[0])|(uint32(p[1])<<8)|(uint32(p[2])<<16)|(uint32(p[3])<<24);
}
static double RealQ(const uint8* p)
{
    const uint32 n=EnteroQ(p);
    float r=0.f;FMemory::Memcpy(&r,&n,4);
    return double(r);
}
static V VectorQ(const uint8* p){return V(RealQ(p),RealQ(p+4),RealQ(p+8));}
static uint32 IntegridadQ(const uint8* p,int32 tam)
{
    uint32 a=1,b=0;
    while(tam>0)
    {
        const int32 fin=FMath::Min(tam,5050);
        for(int32 j=0;j<fin;++j){a+=*p++;b+=a;}
        tam-=fin;a%=65521u;b%=65521u;
    }
    return (b<<16)|a;
}
struct DatosQ
{
    GrupoQ G[CantidadQ];
    bool Valido=false;
    DatosQ(){Valido=Leer();}
    bool Leer()
    {
        TArray<uint8> bytes;
        const FString nombre=FPaths::ProjectContentDir()/TEXT("Datos/Astra/operacion/hormona_q.bin");
        if(!FFileHelper::LoadFileToArray(bytes,*nombre)||bytes.Num()<20||bytes.Num()>12000000)return false;
        const uint8* p=bytes.GetData();const uint8* fin=p+bytes.Num();
        if(FMemory::Memcmp(p,"AHQ1",4)!=0||EnteroQ(p+4)!=CantidadQ)return false;
        const uint32 nv=EnteroQ(p+8),nf=EnteroQ(p+12);
        if(nv>200000||nf>400000||20LL+20LL*CantidadQ+28LL*nv+12LL*nf!=bytes.Num())return false;
        if(IntegridadQ(p+20,bytes.Num()-20)!=EnteroQ(p+16))return false;
        p+=20;uint32 vtotal=0,ftotal=0;
        for(int32 k=0;k<CantidadQ;++k)
        {
            if(fin-p<20||EnteroQ(p)!=uint32(k))return false;
            const uint32 n=EnteroQ(p+4),f=EnteroQ(p+8),a=EnteroQ(p+12),b=EnteroQ(p+16);
            if(n<3||n>100000||f<1||f>200000||a>=n||b>=n||fin-p<20LL+28LL*n+12LL*f)return false;
            p+=20;vtotal+=n;ftotal+=f;
            GrupoQ& g=G[k];g.P.Reserve(int32(n));g.I.Reserve(int32(3*f));
            for(uint32 i=0;i<n;++i,p+=28)
            {
                const V v=VectorQ(p),normal=VectorQ(p+12);
                if(v.ContainsNaN()||normal.ContainsNaN()||v.SizeSquared()>100000.||FMath::Abs(normal.SizeSquared()-1.)>.005||p[27]!=255)return false;
                const uint32 c=(uint32(p[24])<<16)|(uint32(p[25])<<8)|uint32(p[26]);
                g.P.Add(VerticeQ{v,normal,AstraColor(c).ToFColor(false)});
            }
            g.Ancla[0]=g.P[int32(a)].Pos;g.Ancla[1]=g.P[int32(b)].Pos;
            for(uint32 i=0;i<3*f;++i,p+=4)
            {
                const uint32 j=EnteroQ(p);
                if(j>=n)return false;
                g.I.Add(int32(j));
            }
        }
        return p==fin&&vtotal==nv&&ftotal==nf;
    }
};
struct PoseQ
{
    double C=1.,Seno=0.,X=0.;
    PoseQ()=default;
    PoseQ(double x,double angulo)
    {
        const double r=FMath::DegreesToRadians(angulo);
        X=x;C=FMath::Cos(r);Seno=FMath::Sin(r);
    }
    V Eje(const V& v)const{return V(C*v.X-Seno*v.Y,Seno*v.X+C*v.Y,v.Z);}
    V Punto(const V& v)const{return Eje(v)+V(X,0.,0.);}
};
static FColor LuzQ(FColor a,double m)
{
    if(m==1.)return a;
    return FColor(uint8(FMath::Min(255.,a.R*m+.5)),uint8(FMath::Min(255.,a.G*m+.5)),uint8(FMath::Min(255.,a.B*m+.5)),255);
}
struct PlanoQ
{
    D& E;const DatosQ& Datos;int N;double U,T,H;
    V Sitio(int k,int i=0,const PoseQ& forma=PoseQ())const
    {
        return forma.Punto(Datos.G[k].Ancla[i]);
    }
    void Nombre(const V& p,const TCHAR* s,int lado,double despl,uint32 rgb)const
    {
        E.Rotulo(p,FString(s),lado,despl*H,rgb);
    }
    // Las piezas de los depósitos reciben solo movimientos rígidos. La franja
    // de luz orienta la mirada y no representa una trayectoria molecular.
    void Pieza(int k,const PoseQ& forma=PoseQ(),double luz=1.,double z=0.,double realce=0.,double ancho=10.)const
    {
        const GrupoQ& g=Datos.G[k];auto& mesh=E.Piel[0];
        const int32 b=mesh.V.Num();
        const bool mov=forma.X!=0.||forma.Seno!=0.;
        for(const auto& v:g.P)
        {
            const double extra=realce>0.?realce*Pulso(z-ancho,z+ancho,v.Pos.Z):0.;
            mesh.Vertice(mov?forma.Punto(v.Pos):v.Pos,mov?forma.Eje(v.Normal):v.Normal,LuzQ(v.Color,luz+extra));
        }
        for(int32 j=0;j<g.I.Num();j+=3)mesh.Cara(b+g.I[j],b+g.I[j+1],b+g.I[j+2]);
    }
    void Tejido()const
    {
        Pieza(Epitelio);Pieza(Capilar);
        Pieza(Granulos,PoseQ(),1.,5.-6.*S(.29,.70,U),.38,2.35);
        // Los nutrientes se quedan en el lado que mira a la luz intestinal.
        // El tamaño de las marcas se exagera, el de una molécula sería invisible.
        V nutriente=V::ZeroVector;
        for(int j=-6;j<=6;++j)
        {
            const double x=4.67*j-.51+.66*FMath::Sin(1.76*j+T*.71);
            const double h=25.78+1.05*FMath::Cos(.273*x)+.32*FMath::Sin(1.9*j+T*.61);
            const V p(x,.4*FMath::Cos(j*2.8),h+1.76*(1.-S(.022,.315,U)));
            if(j==-1)nutriente=p;
            E.Bola(p,V(.45,.39,.41),0xACC96E,FRotator::ZeroRotator,9);
            E.Bola(p+V(.46,.13,.27),V(.32,.30,.33),0xC3E186,FRotator::ZeroRotator,8);
            if(j%2)E.Bola(p+V(-.46,-.05,.14),V(.30,.24,.285),0x9FBF69,FRotator::ZeroRotator,8);
        }
        if(U<.33)Nombre(nutriente,TEXT("Nutrientes"),-1,.023,MentaQ);
        if(U<.56)Nombre(Sitio(Epitelio),TEXT("Célula L"),1,.034,AguaQ);
        if(U>=.27)Nombre(Sitio(Granulos),TEXT("Gránulos"),1,.062,OroQ);
        if(U>=.62)Nombre(Sitio(Capilar),TEXT("Capilar"),-1,-.044,RosaQ);
        // El origen del dibujo está en la cara basal de la célula L. Aparecen
        // marcas por debajo del epitelio, sin trasladar la vesícula completa.
        V mensaje=V::ZeroVector;
        for(int j=0;j<12;++j)
        {
            const double s=S(.36+.025*j,.79+.023*j,U);
            if(s<=.001)continue;
            const double x0=(j%3==0?-1.09:j%3==1?.68:1.29);
            const double q=.37*j;
            const V p(x0+(.55*FMath::Sin(q*2.4)+.11*j-.83)*s,.81+.15*FMath::Cos(q*1.6),-.38-s*(1.54+.53*FMath::Cos(q)));
            const double r=.127*S(.00,.13,s)*(.86+.17*FMath::Cos(q));
            E.Bola(p,V(r,r,r),0xFFD079,FRotator::ZeroRotator,9);
            if(j==0)mensaje=p;
        }
        if(U>=.51)Nombre(mensaje,TEXT("GLP-1 liberado"),-1,.060,OroQ);
    }
    void ReceptorNatural()const
    {
        const double membrana=N==10?Pulso(.1,.72,U):0.;
        const double proteina=N==11?S(.6,.94,U):0.;
        for(int k=BordeIzq;k<=BicapaPosterior;++k)
            Pieza(k,PoseQ(),.81+.14*membrana,17.-34.*S(.31,.61,U),.42*membrana,8.);
        const double paso=N==10?-14.+55.*S(.53,1.,U):32.-69.*S(.36,.87,U);
        Pieza(R6,PoseQ(),1.,paso,.34,14.5);
        Pieza(Hormona,PoseQ(),1.+.18*(N==11?Pulso(.06,.6,U):0.));
        Pieza(ProteinaG,PoseQ(),.68+.40*proteina,-25.-34.*proteina,.27*proteina,21.);
        if(N==10&&U<.74)
        {
            Nombre(Sitio(BordeIzq),TEXT("Membrana"),-1,.033,CieloQ);
            if(U>=.24)Nombre(Sitio(BordeIzq,1),TEXT("Cara interna"),-1,-.043,CieloQ);
        }
        if(N!=10||U>=.41)Nombre(Sitio(R6,1),TEXT("Receptor GLP-1"),1,-.025,AguaQ);
        if(N==11||U<.24||U>=.74)Nombre(Sitio(Hormona),TEXT("GLP-1"),-1,.063,OroQ);
        if(N==11&&U>=.84)Nombre(Sitio(ProteinaG),TEXT("Proteína G"),1,-.036,LilaQ);
    }
    // El encéfalo se conserva como modelo del atlas. Estos trazos comparan
    // clases de señales fuera de su superficie y no localizan vías concretas.
    V Senal(int k,double s)const
    {
        const double signo=k==0?1.:-1.;
        return V(-18.45+8.55*s,-.84+1.36*s,signo*(5.47-3.82*s+.39*FMath::Sin(6.28*s)));
    }
    void Integracion()const
    {
        Pieza(Encefalo);
        for(int k=0;k<2;++k)
        {
            const uint32 c=k==0?AguaQ:OroQ;
            const double a=FMath::Fmod(.39*T+.37*k,1.);
            for(int j=0;j<19;++j)
            {
                const double s=j/18.;
                const double radio=.081+.109*Pulso(a-.23,a+.23,s);
                E.Bola(Senal(k,s),V(radio,radio,radio),c,FRotator::ZeroRotator,8);
            }
            if(k==0)
            {
                TArray<V> linea;
                for(int i=0;i<=24;++i)linea.Add(Senal(k,i/24.));
                E.Tubo(linea,.037,0x4A9089,6);
            }
            Nombre(Senal(k,.68),k==0?TEXT("Señales nerviosas"):TEXT("Hormonas"),-1,k==0?.06:-.06,c);
        }
        Nombre(Sitio(Encefalo,1),TEXT("Cerebro"),1,.026,RosaQ);
    }
    void Comparacion()const
    {
        // Una vez juntos se usa la misma inclinación y el mismo aumento en
        // las dos estructuras. El movimiento pertenece a la presentación.
        const double entrar=N==13?S(.71,1.,U):1.;
        const double giro=N==13?0.:11.*FMath::Sin(2.*UE_DOUBLE_PI*U)*S(0.,.13,U)*(1.-S(.84,1.,U));
        const PoseQ der(51.5*entrar,giro),izq(-235.+183.5*entrar,giro);
        for(int k:{BordeIzq,BordeDer,BicapaPosterior})Pieza(k,der,.77);
        Pieza(R7,der,1.,4.+32.*S(.11,.66,U),N==13?.24:0.,13.);
        Pieza(Farmaco,der,1.06);
        Pieza(Fragmento,der,1.06);
        if(entrar>.0)
        {
            for(int k:{BordeIzq,BordeDer,BicapaPosterior})Pieza(k,izq,.77);
            Pieza(R6,izq);Pieza(Hormona,izq,1.04);
        }
        Nombre(Sitio(Farmaco,0,der),TEXT("Semaglutida"),1,.052,LilaQ);
        if(N==13&&U<.82)Nombre(Sitio(R7,0,der),TEXT("Receptor GLP-1"),-1,-.046,AguaQ);
        if(entrar>=.978)
        {
            Nombre(Sitio(Hormona,0,izq),TEXT("GLP-1"),-1,.052,OroQ);
            Nombre(Sitio(R6,1,izq),TEXT("Receptor · 6X18"),-1,-.069,AguaQ);
            Nombre(Sitio(R7,0,der),TEXT("Receptor · 7KI0"),1,-.069,AguaQ);
        }
    }
};
}
void Construir(FAstraDibujo& e,int n,double u,double t,FVector& centro,double& alto,double& giro,double& eleva)
{
    using namespace DetalleQ;
    if(n<9||n>14)return;
    u=FMath::Clamp(u,0.,1.);
    CamaraQ(n,u,centro,alto,giro,eleva);
    static const DatosQ datos;
    const double cm=n==9?1.e-4:n==12?1.:1.e-8;
    const int32 anterior=e.Capa;
    e.Capa=0;
    FAstraPiel& m=e.Piel[0];
    const int32 v0=m.V.Num(),r0=e.Rotulos.Num();
    if(datos.Valido)
    {
        const PlanoQ plano{e,datos,n,u,t,alto};
        if(n==9)plano.Tejido();
        else if(n==10||n==11)plano.ReceptorNatural();
        else if(n==12)plano.Integracion();
        else plano.Comparacion();
    }
    else e.Rotulo(centro,TEXT("Datos 3D ausentes o dañados"),-1,0.,0xF4A385);
    if(cm!=1.)
    {
        for(int32 j=v0;j<m.V.Num();++j)m.V[j]*=cm;
        for(int32 j=r0;j<e.Rotulos.Num();++j)
        {
            e.Rotulos[j].Ancla*=cm;
            e.Rotulos[j].Altura*=cm;
        }
        centro*=cm;alto*=cm;
    }
    e.Capa=anterior;
}
}
