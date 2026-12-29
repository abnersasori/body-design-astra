#include "AstraFactorXa.h"
#include <cmath>

// Esqueleto y átomos de un complejo estático. Las posiciones en 2P16 se
// conservan bajo una rotación y una traslación comunes. Ninguna pieza se
// anima como si la estructura fuera una trayectoria del acoplamiento.
namespace AstraFactorXa {
namespace SitioActivo {
using V=FVector;
constexpr double UnaAng=1.e-8;
constexpr double PiXa=3.14159265358979323846;
constexpr uint32 Dorado=0xFFD478, Hielo=0x83D9D1, Ind=0xBCADF5;
constexpr uint32 Oxigeno=0xFF5945, Nitrogeno=0x6698FF, Luz=0xE0F7DE;
constexpr uint8 Mate=223;

struct FGiroXa {int32 X,Y,Z;int16 Ux,Uy,Uz,Vx,Vy,Vz;uint8 Clase,Fondo,Mascara,Inicio;};
struct FPosXa {int32 X,Y,Z;};
struct FAtomXa {int32 X,Y,Z;uint8 Clase,Origen,Clave;};
struct FLinkXa {uint8 I,J,Doble,Aromatico;int16 A,B,C;};
struct FPuntoXa {int16 X,Y,Z,Nx,Ny,Nz;uint8 R,G,B;};
#include "AstraFactorXaDatos.inl"

inline double Lim(double a,double inf=0.,double sup=1.){return a<inf?inf:a>sup?sup:a;}
inline double Suave(double a,double b,double v){const double t=Lim((v-a)/(b-a));return t*t*(3.-2.*t);}
inline int32 EtapaSegura(int32 k){return k<=0?0:k>=2?2:1;}
inline V U(const V& q){const double d=q.SizeSquared();return d>1.e-36?q*(1./std::sqrt(d)):V(0.,0.,1.);}
inline V Pos(const FPosXa& p){return V(p.X,p.Y,p.Z)*1.e-5;}
inline V P(int32 n){const auto& a=Atomos[n];return V(a.X,a.Y,a.Z)*1.e-5;}
inline uint8 Byte(double x){return uint8(Lim(x+.5,0.,255.));}
inline FColor Pintar(uint8 r,uint8 g,uint8 b){
    static const struct FLutXa{
        uint8 Canal[256];
        FLutXa(){for(int32 i=0;i<256;++i){
            const double q=i/255.;
            Canal[i]=Byte(255.*(q<=.04045?q/12.92:std::pow((q+.055)/1.055,2.4)));
        }}
    } tabla;
    return FColor(tabla.Canal[r],tabla.Canal[g],tabla.Canal[b],Mate);
}
inline FColor Base(uint32 hex){return Pintar(uint8(hex>>16),uint8((hex>>8)&255u),uint8(hex&255u));}
inline FColor Tono(FColor a,double k){return FColor(Byte(a.R*k),Byte(a.G*k),Byte(a.B*k),a.A);}
inline FColor Tinte(FColor a,FColor b,double k){
    return FColor(Byte(a.R+(double(b.R)-a.R)*k),Byte(a.G+(double(b.G)-a.G)*k),Byte(a.B+(double(b.B)-a.B)*k),a.A);
}
struct FArosXa{
    double S[29][29]{},C[29][29]{};
    FArosXa(){for(int32 k=3;k<=28;++k)for(int32 j=0;j<=k;++j){
        S[k][j]=std::sin(j*2.*PiXa/k);C[k][j]=std::cos(j*2.*PiXa/k);
    }}
};
static const FArosXa& Aros(){static const FArosXa t;return t;}

struct FLienzoXa {
    FAstraDibujo& E;
    FAstraPiel& G;
    int32 K;
    double T,H,Enfasis;
    FLienzoXa(FAstraDibujo& e,int32 k,double t,double h,double a)
        :E(e),G(e.Piel[0]),K(k),T(t),H(h),Enfasis(a){}
    inline void Vert(V p,V n,FColor c){G.Vertice(p*UnaAng,n,c);}
    void Nota(V p,const TCHAR* nombre,int32 lado,double altura,uint32 color){
        E.Rotulo(p*UnaAng,nombre,lado,altura,color);
    }
    void Unir(int32 a,int32 b,int32 n){
        for(int32 j=0;j<n;++j){
            const int32 d=j+1==n?0:j+1;
            G.Cara(a+j,a+d,b+j);G.Cara(b+j,a+d,b+d);
        }
    }
    void Esfera(V centro,double radio,FColor color,int32 n){
        const auto& r=Aros();
        const int32 m=n/2;
        const int32 polo=G.V.Num();
        Vert(centro+V(0.,0.,radio),V(0.,0.,1.),color);
        for(int32 j=1;j<m;++j){
            const int32 p=G.V.Num();
            for(int32 i=0;i<n;++i){
                const V normal(r.S[n][j]*r.C[n][i],r.S[n][j]*r.S[n][i],r.C[n][j]);
                Vert(centro+normal*radio,normal,color);
            }
            if(j>1)Unir(p,p-n,n);
            else for(int32 i=0;i<n;++i)G.Cara(polo,p+i,p+(i+1==n?0:i+1));
        }
        const int32 ultimo=G.V.Num();
        Vert(centro-V(0.,0.,radio),V(0.,0.,-1.),color);
        for(int32 i=0;i<n;++i)G.Cara(ultimo-n+i,ultimo,ultimo-n+(i+1==n?0:i+1));
    }
    void Barra(V p,V q,double radio,FColor a,FColor b,int32 n){
        const V eje=U(q-p);
        const V x=U(eje^(std::abs(eje.Z)>.87?V(1.,0.,0.):V(0.,0.,1.)));
        const V y=eje^x;
        const auto& r=Aros();
        const int32 ini=G.V.Num();
        for(int32 j=0;j<4;++j){
            const double k=j==0?0.:j==1?.455:j==2?.545:1.;
            const V c=p+(q-p)*k;
            for(int32 i=0;i<n;++i){
                const V normal=x*r.C[n][i]+y*r.S[n][i];
                Vert(c+normal*radio,normal,j<2?a:b);
            }
            if(j)Unir(ini+(j-1)*n,ini+j*n,n);
        }
    }
};

static void Cadenas(FLienzoXa& m){
    const double apertura=Suave(17.6,32.,m.H);
    if(apertura<.02)return;
    constexpr int32 N=8;
    const auto& r=Aros();
    const FColor tonos[]={Base(0x488E8B),Base(0x78C6B7),Base(0x50ABA2),
                          Base(0x6B73AC),Base(0xB4B3E6),Base(0x979ADB)};
    int32 anterior=-1;
    for(const auto& n:Guias){
        if(n.Inicio)anterior=-1;
        if(n.Mascara<=20){anterior=-1;continue;}
        const V pos=V(n.X,n.Y,n.Z)*.001;
        const V x=V(n.Ux,n.Uy,n.Uz)*.0001;
        const V y=V(n.Vx,n.Vy,n.Vz)*.0001;
        const V nx=x*(1./x.SizeSquared()),ny=y*(1./y.SizeSquared());
        const double grosor=apertura*(.035+.965*double(n.Mascara)/255.);
        const FColor col=Tono(tonos[n.Clase],(.44+.003*n.Fondo)*(.68+.32*apertura));
        const int32 inicio=m.G.V.Num();
        for(int32 j=0;j<N;++j){
            const double c=r.C[N][j],s=r.S[N][j];
            m.Vert(pos+(x*c+y*s)*grosor,U(nx*c+ny*s),col);
        }
        if(anterior>=0)m.Unir(anterior,inicio,N);
        anterior=inicio;
    }
}
static void Relieve(FLienzoXa& m){
    const int32 base=m.G.V.Num();
    const double grano=.58+.42*Suave(9.6,17.5,m.H);
    for(const auto& v:Corte){
        const V p=V(v.X,v.Y,v.Z)*.001;
        const V n=U(V(v.Nx,v.Ny,v.Nz));
        m.Vert(p,n,Tono(Pintar(v.R,v.G,v.B),grano));
    }
    constexpr int32 total=int32(sizeof(Malla)/sizeof(Malla[0]));
    for(int32 i=0;i<total;i+=3)m.G.Cara(base+Malla[i],base+Malla[i+1],base+Malla[i+2]);
}
static void Molecula(FLienzoXa& m){
    constexpr int32 n=int32(sizeof(Atomos)/sizeof(Atomos[0]));
    FColor colores[n];
    const double cerca=1.-Suave(9.6,17.5,m.H);
    const double grande=Suave(17.5,63.,m.H);
    const double pulso=.5+.5*std::cos(2.1*m.T);
    const double paso=(.65+.35*pulso)*m.Enfasis;
    const double nivel=cerca*paso;
    int32 k=0;
    for(const auto& a:Atomos){
        FColor col=a.Clase==1?Base(Nitrogeno):a.Clase==2?Base(Oxigeno):Base(a.Origen?0x74C2D4:0xF6AD42);
        if(!a.Origen&&a.Clase==0)col=Tinte(col,Base(Dorado),.31+paso*.18);
        if(a.Origen&&!a.Clave)col=Tono(col,.7+.26*cerca);
        if(a.Clave==0&&a.Clase!=0)col=Tono(col,1.-cerca*.43);
        if(a.Clave==1)col=Tinte(col,Base(0xFF8763),.45*nivel);
        if(a.Clave==2)col=Tinte(col,Base(0x70C9FF),.51*nivel);
        colores[k++]=col;
    }
    for(const auto& b:Enlaces){
        const V a=P(b.I),z=P(b.J);
        const double grosor=Atomos[b.I].Origen?.88:1.+.16*grande;
        if(b.Doble){
            const V d=V(b.A,b.B,b.C)*.0001;
            for(double r:{-1.,1.})m.Barra(a+d*r,z+d*r,.073*grosor,colores[b.I],colores[b.J],10);
        }else m.Barra(a,z,.121*grosor,colores[b.I],colores[b.J],12);
    }
    for(int32 i=0;i<n;++i){
        const auto& a=Atomos[i];
        const double radio=(a.Origen?.295:.334)+(a.Clave?.052:0.)+(!a.Origen?.047*grande:0.);
        m.Esfera(P(i),radio,colores[i],a.Clave?24:16);
    }
    if(cerca>.025){
        const V p=P(O3),q=P(N216);
        // Puntos de atención, nunca una unión covalente ni átomos de hidrógeno añadidos.
        for(int32 j=0;j<7;++j){
            const double u=.194+.102*j;
            const FColor color=Tono(Base(Luz),(.67+.30*nivel)*(.63+.37*cerca));
            m.Esfera(p+(q-p)*u,.068*cerca,color,10);
        }
    }
}
static void Anclas(FLienzoXa& m){
    if(m.K==0||m.H>46.){
        m.Nota(Pos(RefPDB[0]),TEXT("Dominio catalítico"),-1,2.19,Hielo);
        m.Nota(Pos(RefPDB[2]),TEXT("Cadena ligera · fragmento"),-1,-1.62,Ind);
        m.Nota(Pos(RefPDB[6]),TEXT("Sitio activo"),1,1.92,Hielo);
        m.Nota(P(24),TEXT("Apixabán · GG2"),1,-1.68,Dorado);
    }else if(m.K==1||m.H>13.7){
        m.Nota(P(1),TEXT("Metoxifenilo"),-1,2.03,Dorado);
        m.Nota(Pos(RefPDB[3]),TEXT("Bolsillo S1"),-1,-1.49,Hielo);
        m.Nota(Pos(RefPDB[5]),TEXT("Bolsillo S4"),1,2.17,Ind);
        m.Nota(P(25),TEXT("Lactama terminal"),1,-.47,Dorado);
        m.Nota(Pos(RefPDB[7]),TEXT("Triptófano 215"),1,-2.56,Ind);
    }else{
        m.Nota(P(O3),TEXT("O3 · apixabán"),-1,2.39,Oxigeno);
        m.Nota((P(O3)+P(N216))*.5,TEXT("Contacto · 0,29 nm"),-1,-.04,Luz);
        m.Nota(P(N216),TEXT("N · glicina 216"),1,-.91,Nitrogeno);
        m.Nota(P(37),TEXT("Carbonilo · Trp215"),1,-2.98,Hielo);
    }
}
} // namespace SitioActivo

FVector Centro(int32 Etapa){return SitioActivo::Pos(SitioActivo::Centros[SitioActivo::EtapaSegura(Etapa)])*SitioActivo::UnaAng;}
double Alto(int32 Etapa){return SitioActivo::Alturas[SitioActivo::EtapaSegura(Etapa)]*SitioActivo::UnaAng;}
double Giro(int32 Etapa){return SitioActivo::Horiz[SitioActivo::EtapaSegura(Etapa)];}
double Elevacion(int32 Etapa){return SitioActivo::Vertic[SitioActivo::EtapaSegura(Etapa)];}
void Construir(FAstraDibujo& E,double Segundos,int32 Etapa,double Realce,double CampoMicras){
    using namespace SitioActivo;
    const int32 k=EtapaSegura(Etapa);
    const double t=std::isfinite(Segundos)?Lim(Segundos,0.,1.e9):0.;
    const double a=std::isfinite(Realce)?Lim(Realce):1.;
    const double h=std::isfinite(CampoMicras)&&CampoMicras>0.?Lim(CampoMicras*1.e4,1.,250.):Alturas[k];
    FLienzoXa m(E,k,t,h,a);
    constexpr int32 reserva=37000;
    m.G.V.Reserve(m.G.V.Num()+reserva);m.G.N.Reserve(m.G.N.Num()+reserva);
    m.G.C.Reserve(m.G.C.Num()+reserva);m.G.I.Reserve(m.G.I.Num()+reserva*6);
    Cadenas(m);Relieve(m);Molecula(m);Anclas(m);
}
} // namespace AstraFactorXa
