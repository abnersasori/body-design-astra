#include "AstraHemostasia.h"
#include "AstraCoronariaFocal.h"
#include <cmath>

// Las coordenadas de trabajo son micrómetros respecto del labio proximal.
// Sólo el transformador de salida las proyecta en el marco del atlas, en cm.
namespace AstraHemostasia {
namespace Micro {
using V=FVector;
constexpr double PiH=3.14159265358979323846, Tau=2.*PiH, Escala=.0001;
constexpr double Lz=3095.669490557327, Hombro=.15*Lz;
constexpr double Hueco=.09082, X0=2.41, X1=X0+Hueco, XMitad=(X0+X1)*.5;
constexpr double Xcontacto=X0+.0205,RadioA=1.47,RadioB=1.48;
const V EjeX(1.,0.,0.),EjeY(0.,1.,0.),EjeZ(0.,0.,1.);
const V Ojo(.552354826757,.706981938510,.441679390485);
const V BaseA(X0-RadioA,.50,-2.45),BaseB(X1+RadioB,.50,-2.45);
const V Medio(XMitad,.50,-2.45),SitioA(Xcontacto,.50,-2.45);
constexpr uint32 Ligando=0xF7C16B,Vinculo=0x64DBC4,ViaADP=0x69DBF9,ViaTX=0xFF8753;
constexpr uint32 Lila=0xCDA5F1,Marfil=0xFFDFB8,Claro=0xF7E9CF,Rojo=0xF38A71;
constexpr uint8 MatVaso=231,MatCelula=221,MatSolido=223;
inline double Men(double a,double b){return a<b?a:b;}
inline double May(double a,double b){return a>b?a:b;}
inline double Fijar(double t,double a=0.,double b=1.){return Men(b,May(a,t));}
inline double Frac(double x){return x-std::floor(x);}
inline double Suave(double a,double b,double x){const double s=Fijar((x-a)/(b-a));return s*s*(3.-2.*s);}
inline double Cuad(double x){return x*x;}
inline V Uni(const V& p){return p*(1./std::sqrt(May(1.e-55,p.SizeSquared())));}
inline double Dot(const V& p,const V& q){return V::DotProduct(p,q);}
inline V Mezcla(const V& p,const V& q,double s){return p*(1.-s)+q*s;}
inline double Rnd(uint32 i){
    i^=i>>16;i*=0x7feb352du;i^=i>>15;i*=0x846ca68bu;i^=i>>16;
    return double(i&0xffffu)/65535.;
}
inline V Camino(const V& a,const V& b,const V& c,const V& d,double t){
    const double u=1.-t;return a*(u*u*u)+b*(3.*u*u*t)+c*(3.*u*t*t)+d*(t*t*t);
}
inline V Foco(int32 k){
    if(k<=3)return V(0.,0.,0.);
    if(k==4)return V(1.54,.50,-2.45);
    return k==5?Medio:SitioA;
}
inline double Campo(int32 k){return k<=3?55.:k==4?7.8:k==5?.060:.0056;}
inline uint8 Byte(double x){return uint8(Fijar(x+.5,0.,255.));}
// Los canales se convierten de sRGB a lineal como en AstraCoronariaFocal.
inline FColor Pigmento(uint32 hex,uint8 cl=MatSolido){
    static const struct FTabla {
        uint8 v[256];
        FTabla(){for(int32 j=0;j<256;++j){
            const double q=j/255.;
            v[j]=Byte(255.*(q<=.04045?q/12.92:std::pow((q+.055)/1.055,2.4)));
        }}
    } t;
    return FColor(t.v[(hex>>16)&255],t.v[(hex>>8)&255],t.v[hex&255],cl);
}
inline FColor Tono(const FColor& c,double f){
    return FColor(Byte(c.R*f),Byte(c.G*f),Byte(c.B*f),c.A);
}
inline FColor Mezclar(const FColor& a,const FColor& b,double t){
    const double u=1.-t;
    return FColor(Byte(a.R*u+b.R*t),Byte(a.G*u+b.G*t),Byte(a.B*u+b.B*t),a.A);
}
struct FBase {
    V C,N,Arriba;
    explicit FBase(int32 k):C(AstraCoronariaFocal::AnclaMicro(k?1.:0.)),
        N(AstraCoronariaFocal::NormalMicro(k?1.:0.)),Arriba(Uni(N^Ojo)){}
    V Vector(const V& p)const{return N*p.X+Ojo*p.Y+Arriba*p.Z;}
    V Global(const V& p)const{return C+Vector(p)*Escala;}
};
struct FAngular {
    double S[65][65]{},C[65][65]{};
    FAngular(){for(int32 n=3;n<=64;++n)for(int32 j=0;j<=n;++j){
        S[n][j]=std::sin(j*Tau/n);C[n][j]=std::cos(j*Tau/n);
    }}
};
inline const FAngular& Aros(){static const FAngular f;return f;}
struct FVert {V P,N; FColor C;};
struct FAnillo {V P;double R;FColor C;};
struct FLienzo {
    FAstraDibujo& E;
    FAstraPiel& G;
    FBase B;
    int32 K;
    double T,Bloq,H;
    int32 Tema=-1;
    double Frase=-1.;
    FLienzo(FAstraDibujo& e,int32 k,double t,double u,double h):
        E(e),G(e.Piel[0]),B(k),K(k),T(t),Bloq(k==2?u:0.),H(h){}
    void Vert(const V& p,const V& n,const FColor& c){
        G.Vertice(B.Global(p),B.Vector(n),c);
    }
    void Rot(const V& p,const TCHAR* nombre,int32 lado,double altura,uint32 color){
        E.Rotulo(B.Global(p),nombre,lado,altura,color);
    }
    void Marca(const V& p,const TCHAR* nombre,int32 lado,uint32 color){
        Rot(p,nombre,lado,0.,color);
    }
    void Banda(int32 m,int32 n,int32 pasos){
        for(int32 j=0;j<pasos;++j){
            const int32 d=(j+1==pasos?0:j+1);
            G.Cara(m+j,m+d,n+j);G.Cara(n+j,m+d,n+d);
        }
    }
    template<class FN>void Ovoide(int32 lat,int32 lon,FN emitir){
        const auto& a=Aros();
        const int32 polo=G.V.Num();
        for(int32 i=0;i<=lat;++i){
            const double r=i==0||i==lat?0.:a.S[lat*2][i],z=a.C[lat*2][i];
            const int32 inicio=G.V.Num();
            for(int32 j=0;j<((i==0||i==lat)?1:lon);++j){
                const V d(r*a.C[lon][j],r*a.S[lon][j],z);
                const FVert v=emitir(d,a.C[lon][j],a.S[lon][j],r);
                Vert(v.P,v.N,v.C);
            }
            if(i==0)continue;
            if(i==1||i==lat){
                for(int32 j=0;j<lon;++j){
                    const int32 s=(j+1)%lon;
                    if(i==1)G.Cara(polo,inicio+j,inicio+s);
                    else G.Cara(inicio-lon+j,inicio,inicio-lon+s);
                }
            }else{
                Banda(inicio,inicio-lon,lon);
            }
        }
    }
    void Bola(const V& centro,double r,FColor c,int32 lon=8){
        if(r<1.e-10)return;
        Ovoide(lon/2,lon,[&](const V& d,double,double,double)->FVert{return {centro+d*r,d,c};});
    }
    void Elipse(const V& centro,const V& a,const V& b,const V& c,FColor color,int32 lon){
        const V ia=a*(1./a.SizeSquared()),ib=b*(1./b.SizeSquared()),ic=c*(1./c.SizeSquared());
        Ovoide(lon/2,lon,[&](const V& d,double,double,double)->FVert{
            return {centro+a*d.X+b*d.Y+c*d.Z,Uni(ia*d.X+ib*d.Y+ic*d.Z),color};
        });
    }
    template<class FN>void Fibra(int32 n,int32 lados,FN muestra,bool tapas=true){
        if(n<2)return;
        const auto& a=Aros();
        FAnillo actual=muestra(0),previo=actual,otro=actual;
        V u(0.,0.,0.),tAnterior(0.,0.,1.);
        for(int32 i=0;i<n;++i){
            otro=i+1<n?muestra(i+1):actual;
            const V t=Uni(otro.P-previo.P);
            if(i==0)u=t^(std::abs(t.Z)<.88?EjeZ:EjeX);
            else{
                // Transporte por la rotación mínima entre tangentes. Evita
                // retorcer dos anillos consecutivos en una vuelta de cadena.
                const V eje=tAnterior^t;
                const double c=1.+Dot(tAnterior,t);
                if(c>1.e-8)u+=(eje^u)+(eje^(eje^u))*(1./c);
                u-=t*Dot(u,t);
                if(u.SizeSquared()<1.e-16)u=t^(std::abs(t.Z)<.88?EjeZ:EjeX);
            }
            tAnterior=t;
            u=Uni(u);
            const V v=t^u;
            double radio=actual.R;
            if(i>0&&i+1<n){
                const V ant=actual.P-previo.P,sig=otro.P-actual.P;
                const double curv=Fijar(.5-.5*Dot(Uni(ant),Uni(sig)));
                if(curv>.0001)radio=Men(radio,.29*std::sqrt(Men(ant.SizeSquared(),sig.SizeSquared())/curv));
            }
            const int32 m=G.V.Num();
            for(int32 j=0;j<lados;++j){
                const V q=u*a.C[lados][j]+v*a.S[lados][j];
                Vert(actual.P+q*radio,q,actual.C);
            }
            if(i>0)Banda(m-lados,m,lados);
            previo=actual;actual=otro;
        }
        if(tapas){
            // Los extremos se cierran sobre el anillo ya emitido.
            const int32 fin=G.V.Num()-lados,base=fin-(n-1)*lados;
            const FAnillo a0=muestra(0),a1=muestra(n-1);
            Vert(a0.P,Uni(a0.P-muestra(1).P),a0.C);
            Vert(a1.P,Uni(a1.P-muestra(n-2).P),a1.C);
            const int32 l=G.V.Num()-2;
            for(int32 j=0;j<lados;++j){
                int32 s=(j+1)%lados;
                G.Cara(base+s,base+j,l);G.Cara(fin+j,fin+s,l+1);
            }
        }
    }
    void Segmento(const V& a,const V& b,double r,FColor c,int32 lados=6){
        if((b-a).SizeSquared()<1.e-23||r<=0.)return;
        Fibra(2,lados,[&](int32 j)->FAnillo{return {j?b:a,r,c};});
    }
    void Curva(const V& a,const V& b,const V& c,const V& d,double ra,double rb,
               FColor tinte,int32 pasos=9,int32 lados=6,double fr=1.){
        if(fr<.003)return;
        Fibra(pasos,lados,[&](int32 j)->FAnillo{
            const double s=fr*j/(pasos-1);
            return {Camino(a,b,c,d,s),(1.-s)*ra+s*rb,Tono(tinte,.85+.15*s)};
        });
    }
    // Superficie abierta con normales centradas sobre la malla desplazada.
    template<class FN>void Parche(int32 na,int32 nb,FN punto,bool invertir=false){
        const int32 base=G.V.Num(),paso=nb+1;
        for(int32 i=0;i<=na;++i)for(int32 j=0;j<=nb;++j){
            const FVert p=punto(double(i)/na,double(j)/nb);
            Vert(p.P,p.N,p.C);
        }
        for(int32 i=0;i<=na;++i)for(int32 j=0;j<=nb;++j){
            const int32 v=base+i*paso+j;
            const V d1=G.V[v+(i<na?paso:0)]-G.V[v-(i>0?paso:0)];
            const V d2=G.V[v+(j<nb?1:0)]-G.V[v-(j>0?1:0)];
            G.N[v]=Uni(invertir?(d2^d1):(d1^d2));
            if(i==na||j==nb)continue;
            if(!invertir){G.Cara(v,v+paso,v+1);G.Cara(v+1,v+paso,v+paso+1);}
            else {G.Cara(v,v+1,v+paso);G.Cara(v+1,v+paso+1,v+paso);}
        }
    }
};

// Coordenadas de la coronaria original, resueltas sobre la tangente del hombro.
// d crece en dirección distal. l es la profundidad desde la superficie rota.
struct FPared {
    bool Rota;
    double Co,Si;
    explicit FPared(bool abierta):Rota(abierta){
        const double k=abierta?6.*900.*.15*Cuad(1.-.15*.15)/Lz:0.;
        Co=1./std::sqrt(1.+k*k);Si=k*Co;
    }
    static double Abomba(double z){const double a=May(0.,1.-Cuad(z/Lz));return 900.*a*a*a;}
    static double Cap(double d){return 48.+4.*std::sin((Hombro-d)*.014);}
    static double Retiro(double d){
        const double ond=1.-.095*std::sin(d*.138)-.036*std::cos(d*.222);
        return Suave(0.,42.,d)*(1.-Suave(71.,176.,d))*ond*(Cap(d)+74.);
    }
    V Punto(double d,double l,double y)const{
        const double rot=Rota?Retiro(d):0.;
        const double q=Rota?Abomba(Hombro-d):0.;
        const double curv=std::sqrt(May(0.,1.-Cuad(y/1025.)));
        const double dx=1025.*(1.-curv)+(q-rot)*curv*curv-l-(Rota?Abomba(Hombro):0.);
        return V(Co*dx-Si*d,y,-Si*dx-Co*d);
    }
    static double Frente(double d,double l){
        return .73-.132*l-.012*d+.21*std::sin(.316*d+.053*l)+.12*std::sin(.924*d-.69*l)+.048*std::sin(1.24*d+.92*l);
    }
    V Corte(double d,double l,double realce=0.)const{return Punto(d,l,Frente(d,l)+realce);}
    V Normal(double d)const{
        const V t=Punto(d+.011,0.,0.)-Punto(d-.011,0.,0.);
        return Uni(t^EjeY);
    }
    V Libre(double d,double h,double y)const{return Punto(d,0.,y)+Normal(d)*h;}
};

static void Fondo(FLienzo& m){
    // Campo posterior sin referencia anatómica. Las células se dibujan delante.
    const double a=May(m.Tema==73?145.:55.,m.H*1.75);
    m.Parche(20,18,[&](double t,double s)->FVert{
        const double x=(2.*t-1.)*a,z=(2.*s-1.)*a;
        const double br=.38+.57*std::exp(-4.5*(Cuad(t-.55)+Cuad(s-.51)))+.068*std::sin(23.*s+19.*t);
        return {V(x,-65.-.15*a,z),EjeY,Tono(Pigmento(0x55242A,MatSolido),br)};
    },true);
}
static void Pared(FLienzo& m,const FPared& p){
    const bool detalle=m.K>=4&&m.H<16.;
    const double h=May(m.H,detalle?10.:55.);
    const double alto=detalle?12.:h*.84+8.,largo=detalle?22.:h*1.21+10.;
    const double distal=p.Rota?(detalle?13.:h*.82+37.):alto;
    const int32 filas=detalle?58:104,columnas=detalle?25:39;
    const auto ds=[&](double t){
        const double u=2.*t-1.;
        return u*(.26+.74*std::abs(u))*(u<0.?alto:distal);
    };
    const FColor fondo=Pigmento(p.Rota?0xA75C4B:0xA74B44,233);
    const FColor colageno=Pigmento(p.Rota?0xCE8862:0xB75B4B,233);
    const FColor lipido=Pigmento(0xC18A4A,233);
    const FColor par=Pigmento(0xC06856,MatVaso);
    m.Parche(filas,columnas,[&](double a,double b)->FVert{
        const double d=ds(a),l=largo*b*(.10+.90*b);
        const double v=.52+.22*std::sin(l*3.1+.3*std::sin(.9*d))+.20*std::cos(.21*d+1.17*l);
        FColor c=Mezclar(fondo,colageno,v);
        if(p.Rota)c=Mezclar(c,lipido,Suave(FPared::Cap(d)-2.,FPared::Cap(d)+3.,l+FPared::Retiro(d)));
        return {p.Corte(d,l),EjeY,Tono(c,.76+.16*v+.068*std::sin(l*.7-d*.31))};
    });
    m.Parche(filas,detalle?15:21,[&](double a,double b)->FVert{
        const double d=ds(a),y=FPared::Frente(d,0.)-May(16.,h*.58)*(1.-b);
        const double ext=p.Rota?Suave(-.5,1.5,d)*(1.-Suave(116.,172.,d)):0.;
        const FColor c=Mezclar(par,colageno,ext);
        const double relieve=.048*std::sin(.75*d+.61*y)+.025*std::cos(1.9*d-.35*y);
        return {p.Punto(d,relieve*(1.-b),y),EjeX,Tono(c,.51+.49*b)};
    });
    // Ondulación de la matriz vista en el corte. La trama acaba en el borde de rotura.
    const int32 haces=detalle?31:39;
    for(int32 k=0;k<haces;++k){
        const double r=Rnd(717u+uint32(11*k)),f=Rnd(uint32(k)*31u+33u);
        const double ll=.88+(detalle?.42:1.35)*k+.53*f;
        const double tramo=detalle?13.+6.5*r:25.+35.*f;
        const double inicio=-Men(alto,detalle?11.5-3.6*r:44.+9.*r-6.2*std::cos(1.37*k));
        const double fin=Men(inicio+tramo,p.Rota?14.+5.*f:alto);
        const double ra=detalle?.047+.059*r:.088+.23*r;
        const FColor c=Pigmento(k%5==0?0xDC996B:k%3?0xC98064:0x985344,MatVaso);
        const int32 puntos=detalle?33:21;
        m.Fibra(puntos,5,[&](int32 j)->FAnillo{
            const double s=double(j)/(puntos-1.);
            const double d=inicio+(fin-inicio)*s;
            const double l=May(.37,ll+.39*std::sin(.73*d+f*5.)+.19*std::sin(1.7*d+r*5.)+
                (f-.46)*(detalle?1.41:5.4)*std::sin(d*.164+r*4.1));
            const double relieve=.021+.051*std::sin(d*.91+k);
            return {p.Corte(d,l,relieve-ra*.42),ra*(.085+.915*std::sin(PiH*s)),Tono(c,.82+.25*r)};
        });
    }
    // Secciones y hebras oblicuas en la matriz, con variación de calibre.
    for(int32 j=0;j<(detalle?17:28);++j){
        const double f=Rnd(141u+17u*uint32(j)),v=Rnd(316u+5u*uint32(j));
        const double dd=detalle?-5.+f*9.:(p.Rota?-15.+27.*f:-9.+41.*f);
        const double l0=1.42+v*(detalle?5.:33.);
        const double len=detalle?5.:13.;
        const FColor tono=Pigmento(j%3?0xB8775C:0xDA9C76,233);
        m.Fibra(12,5,[&](int32 i)->FAnillo{
            const double t=i/11.,d=dd+(t-.32)*len*(1.16+f*.61);
            const double l=l0+t*len+.37*std::sin(d*.418+j*.54);
            const double radio=(detalle?.074:.16)*(.10+.94*std::sin(t*PiH));
            return {p.Corte(d,l,.016+.047*std::cos(d*.63+v*1.14)),radio,tono};
        });
    }
    // Elementos fusiformes y núcleos de la pared de soporte.
    for(int32 j=0;j<(detalle?3:14);++j){
        const double d=(p.Rota?1.:-.62)*(4.2-35.*Rnd(219u+uint32(j)));
        const double l=2.1+j*3.35;
        const V centro=p.Corte(d,l,.12);
        const V z=Uni(p.Corte(d-1.,l)-p.Corte(d+1.,l));
        const V u=Uni(EjeY^z),v=Uni(z^u);
        m.Elipse(centro,u*.63,v*.26,z*4.1,Pigmento(0xC8816B,MatVaso),12);
        m.Elipse(centro+v*.20,u*.33,v*.18,z*1.7,Pigmento(0x723945),12);
    }
    // Lámina endotelial y uniones. La discontinuidad comienza en el hombro.
    const double ultimo=p.Rota?0.:alto;
    const int32 capas=detalle?15:30;
    m.Fibra(capas,8,[&](int32 i)->FAnillo{
        const double d=-alto+(ultimo+alto)*i/(capas-1.);
        return {p.Corte(d,.53,.035),.17+.035*std::sin(1.3*d),Pigmento(0xF4B58B,MatVaso)};
    });
    for(int32 b=0;b<3;++b)for(int32 j=-2;j<=(p.Rota?0:2);++j){
        const double a=13.4*j,borde=Men(a,ultimo),inicio=May(a-13.4,-alto);
        if(borde-inicio<2.)continue;
        const double d=.5*(borde+inicio),y=.03-3.91*b;
        const V c=p.Punto(d,.22,y);
        const V x=p.Normal(d),z=x^EjeY;
        m.Elipse(c,x*.51,EjeY*1.97,z*((borde-inicio)*.493),Pigmento(0xCD745C,MatVaso),16);
        m.Elipse(c+x*.30+EjeY*.10,x*.53,EjeY*1.23,z*2.77,Pigmento(0x9F5252,MatVaso),16);
    }
    if(!p.Rota)return;
    // Haces de colágeno expuestos, aproximadamente tangentes al borde desnudado.
    for(int32 k=0;k<(detalle?19:24);++k){
        const double r=Rnd(181u+23u*uint32(k)),a=.12+2.1*r;
        const double y=1.18-k*.28+.24*r;
        const double b=detalle?9.:12.5+4.*Rnd(71u+uint32(k));
        const FColor c=Pigmento(k%4==0?0xDB9261:k%3?0xF1B178:0xFFCB94);
        m.Fibra(21,5,[&](int32 j)->FAnillo{
            const double f=j/20.,d=a+(b-a)*f;
            const double h0=.09+.09*std::sin(d*1.45+2.*k)+(.12+.22*r)*std::sin(PiH*f);
            return {p.Libre(d,h0,y+.18*std::sin(1.97*d+k)),(.044+.044*r)*(1.+.18*std::sin(1.8*d)),Tono(c,.67+.32*r)};
        });
    }
    // Fibrillas libres sobre el borde de corte sin ocupar el espacio del puente.
    for(int32 k=0;k<8;++k){
        const double d=3.5+k*.71;
        const V a=p.Libre(d,.22,.54+.26*std::sin(k*.9)),b=a+V(.11,.14,-.34);
        const V c=b+V(.48,.11,-.74),q=c+V(.1*std::sin(m.T*1.63+k),.13,-.32);
        m.Curva(a,b,c,q,.078,.035,Pigmento(0xF6BE8A),9,5);
    }
}

static void Hematie(FLienzo& m,const V& p,double ang,double inclinacion,double r,FColor col,int32 nivel){
    // Perfil bicóncavo de Evans y Fung parametrizado como en Dao y cols.
    const V a(std::cos(ang),0.,std::sin(ang));
    const V eje(-std::sin(ang)*std::sin(inclinacion),std::cos(inclinacion),std::cos(ang)*std::sin(inclinacion));
    const V b=eje^a;
    const int32 lon=nivel==4?56:nivel==3?20:nivel==2?15:nivel==1?10:7;
    const int32 lat=nivel==4?28:nivel==3?12:nivel==2?8:nivel==1?6:4;
    if(nivel==4){
        // En proyección, el borde anterior oculta el centro bicóncavo.
        // Abrir la vista sobre el mismo perfil permite comparar espesores
        // cuando el hematíe observado se pone de lado.
        const double mostrar=Suave(4.96,5.49,m.Frase)*(1.-Suave(6.35,6.79,m.Frase));
        if(mostrar>.004){
            const double angulo=.5*PiH*mostrar;
            auto seccion=[&](double s,double q){
                const double u=(s-.5)*(PiH-.0002);
                const double x=std::sin(u),y=std::cos(u)*std::cos(q),ss=x*x+y*y;
                const double z=.5*std::cos(u)*std::sin(q)*(.207161+ss*(2.002558-1.122762*ss));
                return p+(a*x+b*y+eje*z)*r;
            };
            m.Parche(56,36,[&](double s,double u)->FVert{
                const double q=angulo+(Tau-2.*angulo)*u;
                return {seccion(s,q),b,Tono(col,.98-.37*mostrar)};
            },true);
            m.Parche(56,8,[&](double s,double u)->FVert{
                const double borde=Cuad(2.*u-1.);
                const FColor cara=Mezclar(col,Pigmento(0xFF977A,MatCelula),mostrar*(.63+.37*borde));
                return {Mezcla(seccion(s,-angulo),seccion(s,angulo),u),b,cara};
            },true);
            if(m.Frase>=5.13&&m.Frase<6.)m.Marca(seccion(.76,angulo),TEXT("Borde"),-1,Marfil);
            return;
        }
    }
    m.Ovoide(lat,lon,[&](const V& d,double ca,double sa,double s)->FVert{
        const double ss=s*s,f=.207161+ss*(2.002558-1.122762*ss);
        const double deriv=-s*f+2.*s*d.Z*d.Z*(2.002558-2.245524*ss);
        const V radial=a*ca+b*sa;
        const V q=radial*(r*s)+eje*(.5*r*d.Z*f);
        const V normal=Uni(eje*d.Z-radial*(.5*deriv));
        return {p+q,normal,Tono(col,(.68+.36*ss)*(.97+.03*d.Y))};
    });
}
static double Avance(double t){
    return t-.58*.8/Tau*std::sin((t-.335)*Tau/.8);
}
// En la clase se sigue siempre la misma célula de la hilera anterior.
// Las anclas y la cámara usan el mismo desplazamiento que el flujo.
static V CentroRojo(double t,double xbase,double ybase,double z,double f,double b){
    return V(xbase+.90*std::sin(f*Tau+t*.83)+.25*std::cos(z*.19+b),
             ybase+2.0*std::sin(.51*t+Tau*b),z);
}
static V RojoGuia(double t){
    constexpr uint32 id=11117u+37u*2u;
    const double paso=14.3+2.1*Rnd(53u),v=8.1+8.8*16.47/45.;
    const double z=paso*(Rnd(45u)+2.)-Avance(t)*v+2.3*(Rnd(id)-.5);
    return CentroRojo(t,16.47,2.6,z,Rnd(id),Rnd(id+1u));
}
static V DiscoGuia(double t){
    return V(3.8+.52*std::cos(t*.77+2732.),3.8,18.3-Avance(t)*6.2+6.*Rnd(2732u));
}
static void Sangre(FLienzo& m){
    const double t=m.T,h=May(55.,m.H);
    const bool lejano=h>90.;
    const int32 mapas=h>135.?2:3;
    const double desplazamiento=Avance(t);
    const double ancho=h*1.02+12.,zlim=h*.67+10.;
    for(int32 j=0;j<mapas;++j){
        const double ybase=j==0?2.6:j==1?-11.5:-25.;
        for(int32 i=0;i<32;++i){
            const double xbase=16.47+11.43*i-(j==1?7.18:j==2?2.37:0.);
            if(xbase>ancho)break;
            const double hileras=14.3+2.1*Rnd(uint32(21*i+42*j+53))+(h>135.?4.7:0.);
            const double velocidad=8.1+8.8*Fijar(xbase/45.)+1.2*j;
            const double desfase=hileras*Rnd(uint32(45+11*i+33*j))-std::fmod(velocidad*desplazamiento,hileras*2048.);
            const int32 primero=int32(std::floor((-zlim-desfase)/hileras));
            const int32 ultimo=int32(std::ceil((zlim-desfase)/hileras));
            for(int32 k=primero;k<=ultimo;++k){
                const uint32 semilla=11117u+521u*uint32(i)+13579u*uint32(j)+37u*(uint32(k)&2047u);
                const double f=Rnd(semilla),b=Rnd(semilla+1u);
                const double z=desfase+k*hileras+2.3*(f-.5);
                if(std::abs(z)>zlim)continue;
                const V centro=CentroRojo(t,xbase,ybase,z,f,b);
                const double ang=Tau*f+.38*t+.12*std::sin(.62*t+b);
                const double inc=.24+1.23*b+.42*std::sin(t*1.07+f*17.);
                const double r=3.91*(.968+.064*Rnd(semilla+5u));
                const double vis=(j==0?1.:j==1?.41:.129)*(.86+.14*b);
                const FColor pigmento=Tono(Pigmento(f>.6?0xE44232:f>.25?0xCC3227:0xD43635,MatCelula),vis);
                const int32 nivel=lejano?(h<135.&&j==0?1:0):(h>58.?(j==0?2:j==1?1:0):(j==0?3:j==1?2:1));
                Hematie(m,centro,ang,inc,r,pigmento,m.Tema==73&&j==0&&i==0&&k==2?4:nivel);
            }
        }
    }
}


// En el receso se muestran pocos hematíes de contexto, con deriva lenta.
// No se infiere del dibujo la dirección real de una recirculación local.
static double BordeEnU(double d,double y){
    const double q=FPared::Abomba(Hombro-d),r=std::sqrt(May(0.,1.-Cuad(y/1025.)));
    return 1025.*(1.-r)+(q-FPared::Retiro(d))*r*r-FPared::Abomba(Hombro);
}
static bool CabeEnReceso(const FPared& p,const V& centro){
    // Intervalo que incluye radio, deriva y separación de la pared.
    const double d=-p.Si*centro.X-p.Co*centro.Z;
    const double u=p.Co*centro.X-p.Si*centro.Z;
    for(int32 j=-8;j<=8;++j){
        const double a=d+j*.85;
        if(u<BordeEnU(a,centro.Y)+8.6)return false;
    }
    return true;
}
static void Receso(FLienzo& m,const FPared& p){
    if(m.K==0||m.H<13.)return;
    const int32 ancho=m.H<70.?5:10,alto=m.H<70.?2:5;
    for(int32 i=0;i<ancho;++i)for(int32 j=0;j<alto;++j){
        const uint32 key=641u+uint32(i*3+j*41);
        const double f=Rnd(key),v=Rnd(key+17u);
        const V c(-5.72-11.6*i+1.31*(f-.5),-12.8-14.5*v,-19.7-j*12.51+(f-.5)*2.55+(i%2?3.18:-1.83));
        if(!CabeEnReceso(p,c))continue;
        const double a=.53*m.T+v*Tau;
        const V q=c+V(.73*std::sin(a),.35*std::cos(a+.3),.89*std::cos(a));
        const int32 nivel=m.H>110.?0:m.H>69.?1:2;
        Hematie(m,q,.32*std::sin(a)+3.12*f,.64+.75*v+.24*std::cos(a),3.82+.15*f,
                Tono(Pigmento(0xCC352D,MatCelula),.15+.25*(1.-v)),nivel);
    }
}

// Corte longitudinal de un brazo de la primera plaqueta. La abertura
// sigue la tangente de su curva. Los haces interiores son esquemáticos.
static void Filopodio(FLienzo& m,const V& a,const V& b,const V& c,const V& d,double ancho,FColor base){
    const double f=m.Frase;
    const double abrir=Suave(3.91,4.38,f)*(1.-Suave(5.88,6.34,f));
    const auto eje=[&](double s){return Camino(a,b,c,d,s);};
    const auto local=[&](double s,double x,double y){
        const V t=Uni(eje(s+.001)-eje(s-.001)),l=Uni(EjeY^t),n=t^l;
        return eje(s)+(l*x+n*y)*(ancho*(1.-.57*s));
    };
    if(abrir<.001){
        m.Curva(a,b,c,d,ancho,ancho*.43,base,20,16);
    }else{
        const auto piel=[&](double s,double u,double r){
            const double arco=PiH-1.45*abrir*Suave(.08,.21,s)*(1.-Suave(.86,.99,s));
            const double q=-.5*PiH+(2.*u-1.)*arco;
            return local(s,r*std::cos(q),r*std::sin(q));
        };
        for(int32 cara=0;cara<2;++cara){
            m.Parche(38,18,[&](double s,double u)->FVert{
                return {piel(s,u,cara?.85:1.),EjeY,cara?Pigmento(0x964C43):base};
            },cara==0);
            m.Parche(38,2,[&](double s,double u)->FVert{
                return {piel(s,cara,.85+.15*u),EjeY,Pigmento(Marfil)};
            },cara!=0);
        }
        const double crecer=Suave(4.17,5.81,f);
        for(int32 j=-1;j<=1;++j){
            const double longitud=.45+(.45-.038*std::abs(j))*crecer;
            const FColor color=Pigmento(j?0x85CADF:0xFFE1A1);
            auto hebra=[&](double s){return local(s,.39*j+.044*std::sin(84.*s+j),.23+.06*std::cos(84.*s+j));};
            m.Fibra(42,7,[&](int32 i)->FAnillo{
                const double s=.12+(longitud-.12)*i/41.;
                return {hebra(s),.014*(1.-.47*s),Tono(color,.91+.09*std::cos(84.*s+j))};
            });
            m.Bola(hebra(longitud),.014,color,8);
            if(!j&&abrir>.18)m.Marca(hebra(longitud*.91),TEXT("Filamentos de actina"),1,Ligando);
        }
    }
    m.Bola(d,ancho*.49,Tono(base,1.04),12);
    if(f>=1.98&&f<6.24)m.Marca(local(.68,-1.,0.),TEXT("Filopodio"),-1,Marfil);
}

// Una plaqueta en reposo es discoide. Al activarse se redondea y emite
// prolongaciones. No hay núcleo. La trama granular es relieve de ilustración.
static void Plaqueta(FLienzo& m,const V& p,double escala,double act,uint32 id,int32 par=0){
    const bool cerca=m.H<11.;
    const bool lejana=m.H>90.;
    const int32 lat=cerca&&par?32:cerca?17:lejana?5:par?13:8;
    const int32 lon=cerca&&par?64:cerca?35:lejana?8:par?24:14;
    const double f=Rnd(id+45u),fase=Tau*f;
    const double inclinacion=par?0.:(.18+.61*std::sin(fase+.34*m.T))*(1.-.70*act);
    const double co=std::cos(inclinacion),si=std::sin(inclinacion);
    const V a(co,si,0.),b(-si,co,0.),c(0.,0.,1.);
    const double ra=(par==1?RadioA:par==2?RadioB:1.40+.11*f)*escala;
    const double rb=(.53+.39*act)*escala,rc=(1.50-.28*act)*escala;
    auto radio=[&](const V& d){return a*(d.X*ra)+b*(d.Y*rb)+c*(d.Z*rc);};
    const bool contexto=!par&&(m.Tema==75||m.Tema==83||m.Tema==77);
    const FColor base=Tono(Pigmento(par==1?0xEFBF94:par==2?0xE7A689:f>.58?0xDCAC93:0xD69B7E,MatCelula),contexto?.39:1.);
    auto relevo=[&](const V& d){
        // La zona ecuatorial del contacto tiene curvatura elíptica conocida.
        // Las crestas y depresiones se extinguen antes de llegar a esa zona.
        const double k=par?1.-Suave(.77,.953,std::abs(d.X)):1.;
        const double v=std::sin(7.4*d.X+3.9*d.Y+fase)*std::cos(5.2*d.Z+1.9*d.X-fase);
        const double u=std::cos(11.4*d.Z+3.7*d.X)*std::sin(7.6*d.Y+7.1*d.X+fase);
        const double granulo=std::sin(23.4*d.Z+12.*d.X+d.Y)*std::cos(16.7*d.X-9.*d.Y);
        const double anillo=Suave(.54,.93,d.Y)*Cuad(Suave(.32,.97,granulo));
        const double plegado=.036*act*std::sin(5.7*d.Y+fase)*std::sin(5.13*d.Z);
        return 1.+k*((.012+.064*act)*(v+.51*u)+plegado-.031*act*anillo);
    };
    m.Ovoide(lat,lon,[&](const V& d,double,double,double)->FVert{
        const double r=relevo(d);
        V nd=d;
        if(cerca){
            constexpr double eta=.015;
            const V g((relevo(d+EjeX*eta)-r)/eta,(relevo(d+EjeY*eta)-r)/eta,(relevo(d+EjeZ*eta)-r)/eta);
            nd=d*(r+Dot(d,g))-g;
        }
        const V n=a*(nd.X/ra)+b*(nd.Y/rb)+c*(nd.Z/rc);
        const double gr=std::sin(17.*d.Y+7.*d.X)*std::cos(18.5*d.Z+11.6*d.X);
        FColor color=Tono(base,.83+.12*act+.91*(r-1.)+.054*gr);
        if(m.Tema==83&&par==1){
            const double fuente=Suave(2.19,2.93,m.Frase)*(1.-Suave(5.39,6.25,m.Frase));
            const double foco=std::exp(-8.*(radio(d)-V(.18,.82,.57)).SizeSquared());
            color=Mezclar(color,Pigmento(ViaTX,MatCelula),.88*fuente*foco*(1.-m.Bloq));
        }
        if(par&&act>.8){
            const double zona=Suave(.89,.99,par==1?d.X:-d.X);
            color=Mezclar(color,Pigmento(0xF9D382,MatCelula),.73*zona);
        }
        return {p+radio(d)*r,Uni(n),color};
    });
    if(act<.025)return;
    const int32 brazos=lejana?4:(par?12:8);
    for(int32 j=0;j<brazos;++j){
        const uint32 k=id*71u+uint32(j)*13u;
        const double u=Rnd(k+1u),v=Rnd(k+3u);
        const double ang=Tau*(j+.32*u)/brazos+fase;
        const V dir=Uni(V(std::cos(ang),.76*v-.23,std::sin(ang)));
        if((par==1&&dir.X>.41)||(par==2&&dir.X<-.42))continue;
        if(par==1&&dir.X<-.20&&dir.Z>-.24)continue;
        const V radial=radio(dir);
        const V z=Uni(radial),g=Uni(z^EjeY);
        const double largo=(.53+1.37*u)*escala*act;
        const V inicio=p+radial*.76;
        const V fin=p+radial*(.91+.07*act)+z*largo+g*(largo*(.31-.38*v))+
            b*(.14*largo*std::sin(1.38*m.T+ang));
        const V q1=Mezcla(inicio,fin,.31)+g*(.21*largo);
        const V q2=Mezcla(inicio,fin,.69)+g*(largo*.19)+b*(largo*(.3-u*.6));
        const double ancho=(.105+.039*v)*escala*May(.25,act);
        if(m.Tema==77&&par==1&&j==2&&m.Frase<6.48){
            Filopodio(m,inicio,q1,q2,fin,ancho,base);
            continue;
        }
        m.Curva(inicio,q1,q2,fin,ancho,ancho*.43,base,cerca?12:lejana?4:6,cerca?8:5);
        if(cerca&&par)m.Bola(fin,ancho*.49,Tono(base,1.04),8);
    }
    if(cerca&&par){
        // El halo de algunos poros pertenece a la misma membrana que los brazos.
        for(uint32 j=0;j<12u;++j){
            const double u=Rnd(7u*j+id),v=Rnd(11u*j+id);
            const V d=Uni(V((u-.5)*1.65,.82,(v-.5)*2.1));
            const V q=radio(d),n=Uni(a*(d.X/ra)+b*(d.Y/rb)+c*(d.Z/rc));
            const V x=Uni(EjeZ^n),y=Uni(n^x);
            const double t=.021+.023*v;
            const V ancla=p+q*relevo(d);
            m.Elipse(ancla-n*.004,x*t,y*(t*1.25),n*(.29*t),Pigmento(0xB8705C),8);
        }
    }
}
static void EnPaso(FLienzo& m){
    // El trazador libre sólo reaparece fuera de campo.
    const double zlim=May(38.,.65*m.H);
    for(int32 i=0;i<2;++i){
        const double a=18.3+3.6*i;
        const double fase=std::fmod(Avance(m.T)*(6.2+i*2.82),a*1024.);
        const int32 base=int32(std::floor((-zlim+fase)/a));
        for(int32 k=base;k<base+int32(2.*zlim/a)+3;++k){
            const uint32 id=2731u+uint32(i)*251u+(uint32(k)&1023u);
            const double z=k*a-fase+6.*Rnd(id);
            if(std::abs(z)>zlim)continue;
            double x=3.8+4.7*i+.52*std::cos(m.T*.77+id);
            if(m.K>0)x+=5.1*(1.-Suave(9.,21.,std::abs(z+3.)))*(1.-.63*i);
            const double y=i==0?3.8:-3.53;
            Plaqueta(m,V(x,y,z),.96+.09*Rnd(id+4u),0.,id);
        }
    }
}
static V Llegada(const V& objetivo,double tiempo,double t,double lateral,double frente){
    // Distancia, velocidad y aceleración tienden a cero al anclarse.
    const double r=May(0.,tiempo-t),avance=9.05*r*r*r/(.41+r*r);
    const double u=1.-std::exp(-avance*.43);
    return objetivo+V(lateral*u,frente*u,avance);
}
static V PrimeraEnClase(double t){
    // Antes de la captura se distingue una separación entre GPIbα
    // y la pared. El punto final sigue siendo exactamente BaseA.
    return Llegada(BaseA,2.4,t,1.28,.37)+EjeX*(.55*(1.-Suave(2.12,2.39,t)));
}
static V Lazo(int32 k,double t,const FPared& p,const V& plaqueta,double seg){
    V a,b,c,d;
    if(k==0){
        a=p.Libre(3.82,.25,.71);d=plaqueta-V(RadioA-.04,0.,0.);
        b=a+V(.63,.24,-.69);
        c=d+V(-.41,.09,-.43+.10*std::sin(2.3*seg));
    }else{
        const double dd=2.+k*1.55;
        a=p.Libre(dd,.14,.61);d=p.Libre(dd+1.49,.51,.75);
        b=a+V(.62,.04,-.94);c=d+V(.33,.36,-.65+.12*std::sin(1.73*seg+k));
    }
    return Camino(a,b,c,d,t);
}
static void Adhesion(FLienzo& m,const FPared& p,const V& primera,double activacion){
    const bool cerca=m.H<11.;
    const bool seguir=m.Tema==74;
    const bool detalle=m.Tema>=0;
    const double f=m.Frase;
    const FColor mult=Pigmento(Vinculo);
    for(int32 k=0;k<(cerca?3:6);++k){
        const double vinculo=k==0?(seguir?Suave(5.54,6.23,f):Suave(.02,.53,activacion)):1.;
        const V objetivo=Mezcla(BaseA+V(-.78,.25,-1.32),detalle?primera+V(-.145,.064,0.):primera,vinculo);
        const int32 n=cerca?24:12;
        m.Fibra(n,6,[&](int32 j)->FAnillo{
            const double s=double(j)/(n-1.);
            return {Lazo(k,s,p,objetivo,m.T),cerca?.030:.052,Tono(mult,.76+.16*std::sin(31.*s))};
        });
        const int32 cuenta=cerca?10:6;
        for(int32 j=0;j<cuenta;++j){
            const V q=Lazo(k,(j+.50)/cuenta,p,objetivo,m.T);
            m.Bola(q,cerca?.054:.084,Tono(mult,.92+.13*std::sin(j*.62)),cerca?9:6);
        }
        if(!k&&((seguir&&f>=1.21)||(m.Tema==77&&f>=.68&&f<2.12))){
            m.Marca(Lazo(0,.45+.33*Suave(5.25,5.87,f),p,objetivo,m.T),TEXT("von Willebrand · vWF"),-1,Vinculo);
        }
    }
    if(detalle){
        // Símbolos en la membrana, sin atribuirles una estructura atómica.
        // Captura, fijación al colágeno y cambio de forma se leen por separado.
        const V q=primera-V(RadioA+.105,-.064,0.);
        const V pie=q+V(.24,.03,0.);
        const FColor color=Pigmento(0x77CCF6);
        m.Curva(pie,pie+V(-.08,.05,-.031),q+V(.076,.022,.035),q,.039,.028,color,10,9);
        m.Elipse(q,EjeX*.059,EjeY*.052,EjeZ*.092,color,14);
        if(seguir&&f>=3.90&&f<7.58)m.Marca(q,f<4.95?TEXT("Receptor"):TEXT("GPIbα"),1,ViaADP);
        const double fijar=seguir?Suave(6.94,7.57,f):1.;
        if(fijar>.004){
            const V base=primera+V(-1.26,.107,.43);
            const V sitio=Mezcla(base,p.Libre(2.08,.19,.59),fijar);
            const FColor tono=Pigmento(0xCE9DE8);
            m.Segmento(base,sitio,.032,tono,8);
            m.Elipse(sitio,EjeX*.057,EjeY*.068,EjeZ*.102,tono,12);
            if(seguir&&f>=7.55&&f<9.53)m.Marca(sitio,TEXT("GPVI"),1,Lila);
        }
    }
    if(activacion>.56){
        const V q=primera-V(RadioA-.04,0.,0.);
        if(!detalle)m.Bola(q,.097,Pigmento(0x4594A1),10);
        const V arr=primera+V(-.79,-.07,-.52),fin=p.Libre(3.65,.23,-.09);
        m.Curva(arr,arr+V(-.51,.12,-.51),fin+V(.43,.01,-.18),fin,.119,.052,Pigmento(0xEDAF83),10,7);
    }
}
static void PulsoLocal(FLienzo& m,const V& a,const V& b,const V& c,const V& d,double fuerza,uint32 color,double semilla){
    if(fuerza<=.002)return;
    const bool guiado=m.Tema==75||m.Tema==83;
    const double t=guiado?m.Frase*1.76:m.T;
    const double inicio=color==ViaADP?2.32:4.04;
    const double frente=m.Tema==75?Suave(inicio,inicio+.84,m.Frase):1.;
    for(int32 k=0;k<7;++k){
        const double u=Frac(.32*t+k/7.+semilla);
        const double entrada=Suave(0.,.14,u)*(1.-Suave(.82,1.,u));
        const double avance=guiado?1.-Suave(frente,frente+.055,u):1.;
        const double numero=guiado&&color==ViaTX?Suave(k*.099,k*.099+.18,fuerza):1.;
        const double r=(.263+.067*std::sin(7.1*u))*entrada*std::sqrt(fuerza)*(guiado?.48*avance*numero:1.);
        if(r<.009)continue;
        const V q=Camino(a,b,c,d,u);
        m.Bola(q,r,Tono(Pigmento(color),.62+.45*fuerza),guiado?14:8);
    }
}
static void Mensajeros(FLienzo& m,const V& segunda){
    // Los puntos representan actividad local. La cantidad y el trayecto
    // de cada color son ilustrativos, sin una escala de concentración.
    const bool farmaco=m.Tema==83;
    const double f=m.Frase;
    const V adp=BaseA+V(-.52,.83,-.52),tx=BaseA+V(.18,.82,.57);
    const V a=adp+V(.35,1.16,-2.41),b=segunda+V(-.44,1.45,-2.54),c=segunda+V(-.41,.67,-.65);
    const V d=tx+V(.16,1.04,2.22),e=segunda+V(-.34,1.57,2.39),g=segunda+V(-.54,.68,.46);
    if(!farmaco&&f>=1.95&&f<3.67){
        const double salir=Suave(1.95,2.32,f)*(1.-Suave(3.22,3.67,f));
        m.Bola(adp,.165*salir,Pigmento(0x397EB1),18);
        for(int32 j=0;j<5;++j){
            const double ang=Tau*j/5.;
            m.Bola(adp+V(.084*std::cos(ang),.137,.084*std::sin(ang))*salir,.043*salir,Pigmento(ViaADP),10);
        }
        if(salir>.08)m.Marca(adp,TEXT("Gránulo · ADP"),-1,ViaADP);
    }
    PulsoLocal(m,adp,a,b,c,farmaco?1.:Suave(2.28,2.63,f),ViaADP,.48);
    PulsoLocal(m,tx,d,e,g,(farmaco?1.:Suave(4.,4.36,f))*(1.-m.Bloq),ViaTX,.07);
    if((farmaco&&(f<2.78||(f>=4.84&&f<8.03)||f>=9.91))||(!farmaco&&f>=2.84&&f<5.82))
        m.Marca(Camino(adp,a,b,c,.56),TEXT("ADP"),1,ViaADP);
    if((farmaco&&(f<2.78||(f>=3.87&&f<8.03)||f>=9.91))||(!farmaco&&f>=4.42&&f<5.82))
        m.Marca(Camino(tx,d,e,g,.43),TEXT("TXA2"),1,ViaTX);
    if(farmaco&&f>=2.55&&f<5.26){
        m.Marca(tx,TEXT("Vía de COX-1"),-1,ViaTX);
    }
}
static V Nodo(int32 i,int32 j){
    // La malla envuelve la cara anterior del agregado. Los puntos compartidos
    // son bifurcaciones reales de la geometría.
    const uint32 h=192u+uint32(71*i+j);
    const double x=-15.6+i*3.03+1.42*(Rnd(h)-.5);
    const double borde=-7.5+8.4*Suave(-13.,1.9,x)-1.65*Suave(5.,9.,x);
    const double fondo=-9.65-1.09*std::sin(x*.29+.87);
    const double z=borde+(fondo-borde)*(j/4.)+.85*(Rnd(h+33u)-.5);
    const double y=1.22+1.31*Rnd(h+19u)+.32*std::sin(j*.72+i*.19);
    return V(x,y,z);
}
// Los símbolos del corte se apoyan en el mismo tramo de la red que
// se completa después. No son una segunda estructura experimental.
static void DeFibrinogenoAFibrina(FLienzo& m){
    const double f=m.Frase;
    if(f<1.81||f>=6.23)return;
    const V a=Nodo(3,3),b=Nodo(4,3);
    const uint32 semilla=12553u+17u*3u+31u*3u;
    const double r=Rnd(semilla);
    const V arco(.15-.39*r,.23+.11*std::sin(semilla*.3),.27*(r-.48));
    const auto punto=[&](double u){return Camino(a,Mezcla(a,b,.36)+arco,Mezcla(a,b,.73)+arco*.47,b,u);};
    const double corte=Suave(4.04,4.76,f),juntar=Suave(4.93,5.65,f);
    const double escala=Suave(2.84,3.27,f)*(1.-Suave(5.78,6.22,f));
    const V sitio=punto(.5);
    if(f<3.12){
        const double formar=Suave(2.54,3.03,f);
        const V precursor=sitio+V(-.92,.15,.85);
        m.Bola(precursor,.165*Suave(1.81,2.04,f),Mezclar(Pigmento(0x829DBD),Pigmento(Lila),formar),16);
        if(f>=2.&&f<2.92)m.Marca(precursor,TEXT("Protrombina"),-1,ViaADP);
    }
    if(escala<.004)return;
    const FColor tinte=Mezclar(Pigmento(Ligando),Pigmento(0xF6E8BD),corte);
    for(int32 j=-1;j<=1;++j){
        const double mitad=.5+j/3.,ancho=.126+.04*juntar;
        const V q=punto(mitad)+V(0.,0.,j*.29*(1.-juntar));
        const V u=punto(mitad-ancho)+V(0.,0.,j*.29*(1.-juntar)),v=q*2.-u;
        m.Segmento(u,v,.044*escala,tinte,10);
        m.Bola(u,.088*escala,tinte,14);m.Bola(v,.088*escala,tinte,14);
        m.Bola(q,.078*escala,tinte,14);
        for(int32 s:{-1,1}){
            const V parte=q+V(s*(.048+.37*corte),.051+.19*corte,-.058-.47*corte);
            m.Bola(parte,.041*escala*(1.-juntar),Pigmento(0xED9261),10);
            if(!j&&s==1&&f>4.14&&f<5.)m.Marca(parte,TEXT("Fragmentos"),1,ViaTX);
        }
    }
    if(f>=3.&&f<4.37)m.Marca(punto(.62),TEXT("Fibrinógeno"),1,Ligando);
    if(f>=4.76&&f<6.22)m.Marca(punto(.33),TEXT("Unidades de fibrina"),-1,Claro);
}
static void Fibrina(FLienzo& m){
    const FColor fibra=Pigmento(0xF6E8BD);
    const bool guia=m.Tema==76;
    const double momento=m.Frase;
    for(int32 i=0;i<=8;++i)for(int32 j=0;j<=4;++j){
        const V a=Nodo(i,j);
        const uint32 seed=12553u+uint32(17*i+31*j);
        for(int32 eje=0;eje<3;++eje){
            if((i==8&&eje!=1)||(j==4&&eje!=0)||(eje==2&&Rnd(seed)<.43))continue;
            const V b=Nodo(i+(eje!=1),j+(eje!=0));
            const double f=Rnd(seed+uint32(6*eje)),t=.12+.29*i+.165*j+.34*f;
            const double s=Suave(t,t+.76+.93*f,m.T);
            if(s<.006)continue;
            const V arco(.15-.39*f,.23+.11*std::sin(seed*.3),.27*(f-.48));
            const double grosor=guia?.52+.48*Suave(5.86,6.89,momento):1.;
            const double w=Men((.046+.032*f)*grosor,.31*(b-a).Size()*s);
            m.Curva(a,Mezcla(a,b,.36)+arco,Mezcla(a,b,.73)+arco*.47,b,w,w*.79,Tono(fibra,.72+.35*f),7,5,s);
            if(s>.96&&eje==0){
                const double unir=guia?Suave(7.02,7.67,momento):0.;
                m.Bola(b,w*(1.11+.48*unir),Mezclar(fibra,Pigmento(0xE7A461),unir),guia?10:6);
            }
        }
    }
    // Símbolos de actividad en la base. No son moléculas a escala.
    for(int32 k=0;k<8;++k){
        const V a(-10.2+.89*k,2.17,-7.6+.96*std::sin(k*1.3));
        V b=a+V(.65,.21,-.16)*std::sin(1.14*m.T+k);
        if(guia&&k==5){
            const V sitio=Mezcla(Nodo(3,3),Nodo(4,3),.5)+V(0.,.22,.22);
            const V precursor=Mezcla(Nodo(3,3),Nodo(4,3),.5)+V(-.92,.15,.85);
            b=Mezcla(b,precursor,Suave(2.65,3.04,momento)*(1.-Suave(4.86,5.59,momento)));
            b=Mezcla(b,sitio,Suave(3.11,3.79,momento)*(1.-Suave(4.86,5.59,momento)));
            if((momento>=.9&&momento<4.73)||(momento>=7.91&&momento<9.28))m.Marca(b,TEXT("Trombina"),-1,Lila);
        }
        m.Bola(b,.156+.028*std::sin(2.13*m.T+k),Pigmento(0xB68BEC),guia?16:8);
    }
    if(guia)DeFibrinogenoAFibrina(m);
}
static void Agregado(FLienzo& m,const FPared& p){
    const bool cerca=m.K>=4;
    const double t1=m.K==1?m.T:7.,t2=m.K==2?m.T:7.;
    const V a=m.Tema==74?PrimeraEnClase(t1):Llegada(BaseA,2.4,t1,1.28,.37);
    const V b=Llegada(BaseB,2.25,t2,.91,2.14);
    const double actA=m.Tema==74?Suave(8.84,9.89,m.Frase):Suave(1.98,2.85,t1),actB=Suave(1.83,2.78,t2);
    const bool primerPlano=m.H<.42&&cerca;
    if(!primerPlano){
        Plaqueta(m,a,1.,actA,201u,1);
        Adhesion(m,p,a,actA);
        if(m.K>=2)Plaqueta(m,b,1.,actB,254u,2);
    }
    if(cerca&&m.H<4.3)return;
    // Otras adhesiones, fuera del par escogido, en torno al labio de la grieta.
    constexpr double posiciones[6]={4.22,5.95,7.44,8.83,10.27,11.56};
    for(int32 k=0;k<6;++k){
        if(cerca&&k>1)break;
        const V q=p.Libre(posiciones[k],1.59,.23+.41*std::sin(k*1.7));
        Plaqueta(m,q,.94,.88,300u+k);
        if(m.K>=2&&!cerca){
            const V s=p.Libre(posiciones[k]+.55,2.12,-2.12+.26*std::cos(k*1.4));
            Plaqueta(m,s,.99,1.,320u+k);
        }
    }
    if(m.K<2)return;
    constexpr double externos[][3]={{2.13,-.94,-.25},{5.22,-.67,-.04},{6.92,.03,-2.44},
        {1.39,-.77,-4.94},{4.39,-.60,-5.22},{6.99,.06,-5.58},{-.95,-.38,-7.13},
        {1.91,-.15,-7.92},{5.22,-.18,-7.98},{-4.03,-.24,-8.36},{-7.12,-.13,-8.78}};
    for(int32 i=0;i<11;++i){
        if(cerca&&(i>4||i==2))continue;
        const V q(externos[i][0],externos[i][1],externos[i][2]);
        const double extra=(m.K==2&&i==1)?.20*Suave(1.2,3.7,m.T)*(1.-m.Bloq):0.;
        Plaqueta(m,q,.96+.03*std::sin(i*2.),i==1&&m.K==2?.73+extra:.89,613u+uint32(i));
    }
    if(cerca)return;
    // Una banda representa muchos receptores. La ampliación 5 recupera la
    // escala del ligando y la 6 separa sus dos contactos observados.
    const double unido=Suave(2.12,2.83,t2);
    if(unido>.01&&m.Tema<0){
        m.Elipse(Medio,EjeX*.093,EjeY*.25,EjeZ*(.42*unido),Pigmento(Ligando),12);
    }
    if(m.Tema==75||m.Tema==83){
        if(m.H>=2.9)Mensajeros(m,b);
    }else if(m.K==2){
        const double fuerza=Suave(.12,1.28,m.T);
        PulsoLocal(m,V(1.21,1.29,-1.66),V(1.33,2.84,5.47),V(6.48,3.89,6.62),V(5.47,.09,.78),fuerza*(1.-m.Bloq),ViaTX,.07);
        PulsoLocal(m,V(.41,1.17,-3.4),V(-2.78,3.99,-7.4),V(-2.1,3.41,-12.),V(1.86,.77,-8.03),fuerza,ViaADP,.48);
    }
    if(m.K==3)Fibrina(m);
}

// Estructuras medidas. Las trazas de C alfa se mantienen separadas en los huecos.
// La pareja de cabezas y su disposición respecto de las membranas son esquemas.
struct FHPos{double X,Y,Z;};
struct FHAtomo{FHPos P;int32 Tipo,Grupo;};
#include "AstraHemostasiaDatos.inl"

static V Receptor(const FHPos& f,bool derecha=false){
    return derecha?V(X1-.0205-f.X*.001,.50-f.Y*.001,-2.45+f.Z*.001):
        SitioA+V(f.X,f.Y,f.Z)*.001;
}
static V Puente(const FHPos& f){return Medio+V(f.X,f.Y,f.Z)*.001;}
static V Atomo(int32 i){return Receptor(Sitio[i].P);}
template<int32 N>static void Traza(FLienzo& m,const FHPos (&q)[N],int32 uso,uint32 pigmento,
                                     double radio,int32 caras,bool ventana=false){
    const FColor c=Pigmento(pigmento);
    int32 primero=0;
    // La ventana de detalle retira sólo el contexto que tapa la interfaz.
    // Los átomos del contacto se dibujan completos en Coordinar().
    for(int32 j=0;j<=N;++j){
        const bool omitir=j==N||(ventana&&(Cuad(q[j].X)+Cuad(q[j].Z)>31.||(q[j].Y>.24&&Cuad(q[j].X)+Cuad(q[j].Z)<4.9)));
        if(!omitir)continue;
        if(j-primero>1){
            const int32 n=j-primero;
            auto punto=[&](int32 i){
                const auto& v=q[primero+i];
                return uso==2?Puente(v):Receptor(v,uso==1);
            };
            // El contexto que rodea los átomos se suaviza sin unir regiones
            // ausentes. La vista completa usa las posiciones C alfa originales.
            const int32 pasos=ventana?2*n:n;
            auto eje=[&](int32 i){
                if(!ventana)return punto(i);
                if(i==0)return punto(0);
                if(i==pasos-1)return punto(n-1);
                const int32 t=(i-1)/2;
                return Mezcla(punto(t),punto(t+1),i%2?.25:.75);
            };
            m.Fibra(pasos,caras,[&](int32 k)->FAnillo{
                const V v=eje(k);
                const V a=k?eje(k-1):v*2.-eje(k+1);
                const V b=k+1<pasos?eje(k+1):v*2.-a;
                const double largo=Men((v-a).Size(),(b-v).Size());
                const double curva=Fijar(.5-.5*Dot(Uni(v-a),Uni(b-v)));
                const double r=Men(radio,largo*(.53-.45*curva));
                double s=.88+.086*std::cos(.28*(k+primero))+.065*std::sin(.71*k);
                if(m.Tema==78&&!ventana){
                    const double f=m.Frase;
                    const bool gamma=pigmento==0xF7D57A||pigmento==0xFFD78A;
                    const double distinguir=Suave(2.95,3.28,f)*(1.-Suave(4.04,4.51,f));
                    s*=1.+(gamma?.44:-.62)*distinguir;
                    if(uso==2&&f>=2.&&f<=3.){
                        const double avance=Suave(2.,2.96,f);
                        s*=.74+.86*std::exp(-Cuad((std::abs(v.X-XMitad)/.022-avance)/.17));
                    }
                }
                return {v,r,Tono(c,s)};
            });
        }
        primero=j+1;
    }
}
static void Integrina(FLienzo& m,bool derecha){
    const int32 k=derecha?1:0;
    const double d=derecha?-1.:1.;
    const double x=derecha?X1:X0;
    Traza(m,AIIb,k,0x61CBB8,.000241,5);
    Traza(m,B3a,k,0x6393D5,.000226,5);
    Traza(m,B3b,k,0x6393D5,.000226,5);
    Traza(m,GammaC,k,0xFFD78A,.000218,5);
    m.Bola(Receptor(Sitio[IonMg].P,derecha),.000234,Pigmento(0xB0E988),8);
    // Prolongaciones esquemáticas hacia la membrana. El cristal sólo
    // contiene la cabeza. Las piernas de la integrina no son parte de 2VDO.
    for(int32 j=0;j<2;++j){
        const auto& extremo=j?B3b[382]:AIIb[451];
        const V a=Receptor(extremo,derecha);
        const double signo=j?1.:-1.;
        const V b=a+V(-.0049*d,.0007*d*signo,.0020*signo);
        const V e=V(x-.0011*d,.50+.00142*signo*d,-2.45+.00189*signo);
        const V c=e+V(.0049*d,.0001*d,.00126*signo);
        const FColor base=Pigmento(j?0x527DA9:0x509684);
        m.Curva(a,b,c,e,.00094,.00048,base,18,8);
        for(int32 i=0;i<4;++i){
            const double f=.19+.19*i;
            const V pos=Camino(a,b,c,e,f);
            const V r=Uni(Camino(a,b,c,e,f-.01)-Camino(a,b,c,e,f+.01));
            const V s=Uni(EjeZ^r),v=r^s;
            m.Elipse(pos,r*(j?.00121:.00162),s*.0011,v*.00103,Tono(base,.88+.07*i),10);
        }
    }
}
static void Enlace(FLienzo& m){
    Integrina(m,false);Integrina(m,true);
    Traza(m,FibA,2,0xDC864D,.000212,5);
    Traza(m,FibD,2,0xDC864D,.000212,5);
    Traza(m,FibB,2,0xF5B967,.000215,5);
    Traza(m,FibE,2,0xF5B967,.000215,5);
    Traza(m,FibC,2,0xF7D57A,.000221,5);
    Traza(m,FibF,2,0xF7D57A,.000221,5);
    // Guías gráficas discontinuas en los intervalos no resueltos. Ninguna
    // posición de residuo se genera para rellenar estos dos espacios.
    for(int32 k=0;k<2;++k){
        const V a=Puente(k?FibF[381]:FibC[380]);
        const V b=Receptor(GammaC[0],k!=0);
        for(int32 i=0;i<3;++i){
            const double u=.14+.26*i;
            const bool resaltar=m.Tema==78&&m.Frase>=11.91&&m.Frase<13.2;
            m.Segmento(Mezcla(a,b,u),Mezcla(a,b,u+.101),.000087,Pigmento(resaltar?Claro:0xB6B5A6),6);
        }
    }
}
static V BordeMembrana(int32 lado,double y,double z,double exceso=0.){
    const double t=1.-std::sqrt(May(0.,1.-Cuad(y/.92)-Cuad(z/1.22)));
    return V(lado==0?X0-RadioA*t-exceso:X1+RadioB*t+exceso,.50+y,-2.45+z);
}
// Escala intermedia. La flexión de la integrina se ilustra sólo en
// estas siluetas, sin mover vértices de la cabeza experimental de 2VDO.
static void ReceptoresDeClase(FLienzo& m){
    const bool activar=m.Tema==75;
    const double f=m.Frase;
    if(m.H>.9&&(!activar||f>=9.9)){
        // En escala celular la franja dorada indica el conjunto.
        const double ver=Suave(.9,2.6,m.H);
        if(ver>.01)m.Elipse(Medio,EjeX*(.072*ver),EjeY*(.204*ver),EjeZ*(.32*ver),Pigmento(Ligando),16);
    }
    for(int32 j=-2;j<=2;++j){
        const double z=j*.050;
        const double cambio=activar?Suave(6.17+.07*std::abs(j),7.03+.12*std::abs(j),f):1.;
        const double puente=activar?Suave(8.19+.38*std::abs(j),8.93+.42*std::abs(j),f):1.;
        V cabezas[2];
        for(int32 lado=0;lado<2;++lado){
            const double signo=lado?-1.:1.;
            const V pie=BordeMembrana(lado,.006,z);
            const V recto=pie+V(signo*.021,0.,0.);
            const V cabeza=Mezcla(pie+V(signo*.0075,0.,-.012),recto,cambio);
            cabezas[lado]=cabeza;
            const V codo=pie+V(signo*(.015-.004*cambio),0.,-.003);
            for(int32 k=0;k<2;++k){
                const V sep=EjeZ*(k?.0021:-.0021);
                const FColor color=Pigmento(k?0x659FD6:Vinculo);
                m.Curva(pie+sep,codo+sep,codo+sep,cabeza+sep,.0015,.00186,color,10,8);
                m.Elipse(cabeza+sep,EjeX*.004,EjeY*.0031,EjeZ*.0025,color,10);
            }
            if(!j&&!lado&&activar&&f>=6.15&&f<8.66)m.Marca(cabeza,
                f>=6.96?TEXT("Integrina αIIbβ3"):TEXT("Receptor"),-1,Vinculo);
        }
        if(puente>.005){
            const V a=cabezas[0],b=cabezas[1],centro=Mezcla(a,b,.5)+EjeZ*((1.-puente)*.021);
            const V ini=centro+(a-b)*.425,fin=centro+(b-a)*.425;
            const FColor ligando=Pigmento(Ligando);
            m.Segmento(ini,fin,.0016*puente,ligando,8);
            m.Bola(ini,.0037*puente,ligando,10);m.Bola(fin,.0037*puente,ligando,10);
            m.Bola(centro,.0029*puente,ligando,10);
            if(!j&&activar&&f>=8.41&&f<10.62)m.Marca(centro,TEXT("Fibrinógeno"),1,Ligando);
        }
    }
}
static void EnsambleCelular(FLienzo& m){
    // Delimitación visual de varias parejas dentro de la región de contacto.
    // Se conservan los 90,82 nm entre las dos superficies en el eje.
    for(int32 j=-2;j<=2;++j){
        const double dz=j*.050;
        const V a=BordeMembrana(0,.006,dz),b=BordeMembrana(1,.006,dz);
        const V ia=Mezcla(a,b,.24),ib=Mezcla(a,b,.76);
        m.Segmento(a,ia,.009,Pigmento(Vinculo),6);
        m.Segmento(b,ib,.009,Pigmento(Vinculo),6);
        m.Segmento(ia,ib,.007,Pigmento(Ligando),6);
        m.Bola(ia,.012,Pigmento(0xEFD584),8);
        m.Bola(ib,.012,Pigmento(0xEFD584),8);
    }
}
static void Membrana(FLienzo& m,int32 lado){
    const double zlim=May(.060,.88*m.H);
    const double yf=.012+May(0.,m.H-.060)*.15;
    const double s=lado==0?-1.:1.;
    const FColor interior=Pigmento(lado==0?0x9F5648:0xA75D45);
    const FColor cara=Pigmento(lado==0?0xD58E69:0xCE7857,MatCelula);
    m.Parche(34,9,[&](double a,double b)->FVert{
        const double z=(a*2.-1.)*zlim,u=.0041+1.45*m.H*b;
        const double moteado=.85+.11*std::sin(318.*z+32.*b)*std::sin(138.*z-14.*b);
        return {BordeMembrana(lado,yf,z,u),EjeY,Tono(interior,moteado)};
    },lado==0);
    m.Parche(34,16,[&](double a,double b)->FVert{
        const double z=(a*2.-1.)*zlim,y=yf-(1.-b)*May(.085,.50*m.H);
        return {BordeMembrana(lado,y,z),EjeX,Tono(cara,.59+.41*b)};
    },lado==0);
    m.Parche(40,6,[&](double a,double b)->FVert{
        const double z=(a*2.-1.)*zlim;
        const double banda=.65+.35*Cuad(2.*b-1.);
        return {BordeMembrana(lado,yf,z,.00412*b),EjeY,Tono(cara,banda)};
    },lado==0);
    if(m.H>.132)return;
    // Sección esquemática de la bicapa, de unos cuatro nanómetros.
    const int32 n=int32(Men(69.,zlim/.00105));
    for(int32 i=-n;i<=n;++i){
        const double dz=.00105*i+.000087*std::sin(3.7*i+1.65*lado);
        for(int32 hoja=0;hoja<2;++hoja){
            const double d=hoja?.00377:.00035;
            const V p=BordeMembrana(lado,yf+.00013+.000081*std::cos(3.1*i+hoja),dz,d+.000091*std::sin(i*.79+lado));
            const FColor color=Pigmento(hoja?0xE89769:0xFBB38A,MatCelula);
            m.Bola(p,.000414,color,6);
            const V fin=p+EjeX*(s*(hoja?-.0016:.0016))+EjeZ*(.00017*std::sin(i*.87));
            m.Segmento(p,fin,.000155,Tono(color,.67),5);
        }
    }
}
static void Rayas(FLienzo& m,int32 i,int32 j,double pulso,uint32 color){
    const V a=Atomo(i),b=Atomo(j);
    const FColor c=Tono(Pigmento(color),.86+.34*pulso);
    for(int32 k=0;k<4;++k){
        const double v=.186+.161*k;
        m.Segmento(Mezcla(a,b,v),Mezcla(a,b,v+.096),.000018,c,7);
    }
}
static FColor ColorAtomo(const FHAtomo& a){
    if(a.Tipo==4)return Pigmento(0xA5D3E9);
    if(a.Tipo==3)return Pigmento(0xA4ED85);
    if(a.Tipo==2)return Pigmento(0xE95B4A);
    if(a.Tipo==1)return Pigmento(0x657FE8);
    return Pigmento(a.Grupo==2?0xF5BF63:a.Grupo==0?0x67D5BB:0x7BA4C6);
}
static void Coordinar(FLienzo& m){
    // Todas las coordenadas permanecen inmóviles. Los pulsos sólo indican
    // dónde mirar. Las rayas representan contactos, nunca enlaces covalentes.
    const double alternar=.5+.5*std::sin(m.T*1.47);
    const double ciclo=m.Tema==79&&m.Frase<11.85?1.-Suave(7.91,8.38,m.Frase):alternar;
    for(const auto& p:Uniones){
        const V a=Atomo(p[0]),b=Atomo(p[1]),centro=(a+b)*.5;
        m.Segmento(a,centro,.000029,ColorAtomo(Sitio[p[0]]),8);
        m.Segmento(centro,b,.000029,ColorAtomo(Sitio[p[1]]),8);
    }
    Rayas(m,Lys406,Asp224,ciclo,0xF8DD86);
    Rayas(m,Asp410,IonMg,1.-ciclo,0xAEED9E);
    for(int32 n:{Ser121,Ser123,Glu220,Agua1,Agua2})Rayas(m,n,IonMg,.17,0x91B6BD);
    int32 k=0;
    for(const auto& atom:Sitio){
        const bool a=(k==Asp224||k==Lys406),b=(k==Asp410||k==IonMg);
        const double brillo=a?(1.+.30*ciclo):b?(1.+.30*(1.-ciclo)):1.;
        const double r=atom.Tipo==3?.000075:atom.Tipo==4?.000049:atom.Tipo==0?.000065:.000057;
        m.Bola(Receptor(atom.P),r,Tono(ColorAtomo(atom),brillo),12);
        ++k;
    }
}
static void Detalle(FLienzo& m){
    Traza(m,AIIb,0,0x36786D,.000092,7,true);
    Traza(m,B3a,0,0x42658B,.000092,7,true);
    Traza(m,B3b,0,0x42658B,.000092,7,true);
    Coordinar(m);
}

static int32 EtapaDe(int32 tema){
    return tema>=73&&tema<=79?tema-73:tema==83?2:-1;
}

// Los movimientos se definen con el número de frase del libro y su
// fracción, nunca con el tiempo transcurrido desde el último fotograma.
// Una búsqueda hacia atrás recupera la misma cámara y el mismo proceso.
struct FEncuadre {
    V C;
    double H,G=0.,A=0.;
    void Ir(double f,double desde,double hasta,const V& destino,double alto,double giro=0.,double elev=0.){
        if(f<=desde)return;
        if(f>=hasta){C=destino;H=alto;G=giro;A=elev;return;}
        const double s=Suave(desde,hasta,f);
        const double h=H*std::pow(alto/H,s);
        // Un punto que ya se ve en la toma amplia sigue en cuadro
        // durante el descenso de micrómetros a nanómetros.
        const double u=std::abs(alto-H)<1.e-10?s:(h-H)/(alto-H);
        C=Mezcla(C,destino,u);H=h;
        G+=s*(giro-G);A+=s*(elev-A);
    }
};
struct FClave {double F,T;};
template<int32 N>static double InstanteDe(double f,const FClave (&reloj)[N]){
    if(f<=reloj[0].F)return reloj[0].T;
    for(int32 i=1;i<N;++i)if(f<reloj[i].F){
        const FClave& a=reloj[i-1];
        const FClave& b=reloj[i];
        const double u=(f-a.F)/(b.F-a.F);
        return a.T+(b.T-a.T)*u;
    }
    return reloj[N-1].T;
}
static FEncuadre Recorrido(int32 tema,double f,double segundos,double& t,double& cox){
    const V pareja(2.05,.78,-2.39),zona(-1.75,1.,-4.43);
    const V contacto=Mezcla(Atomo(Lys406),Atomo(Asp224),.5);
    const V metal=Mezcla(Atomo(Asp410),Atomo(IonMg),.5);
    FEncuadre p{V(0.,0.,0.),55.};
    t=7.;cox=0.;
    switch(tema){
    case 73:{
        constexpr FClave reloj[]={{0.,0.},{3.93,2.05},{5.79,3.69},{6.94,3.98},{8.93,4.68},{11.,5.83}};
        t=InstanteDe(f,reloj);
        p={V(3.8,.4,0.),77.};
        p.Ir(f,.02,.91,V(3.8,.4,0.),55.);
        p.Ir(f,3.76,4.87,RojoGuia(t),14.2);
        p.Ir(f,4.97,5.72,RojoGuia(t),11.9,16.,3.);
        p.Ir(f,5.73,6.64,RojoGuia(t),11.9,9.,3.);
        p.Ir(f,6.68,7.53,DiscoGuia(t)+V(-1.1,-.8,0.),10.8);
        p.Ir(f,8.21,9.28,V(-1.7,.9,-7.44),13.4);
        p.Ir(f,9.96,10.98,V(-.38,.9,-1.94),16.8);
        break;}
    case 74:{
        constexpr FClave reloj[]={{0.,.16},{2.81,1.08},{3.94,1.92},{5.19,2.13},{6.32,2.36},{6.86,2.48},{8.84,3.21},{10.99,7.}};
        t=InstanteDe(f,reloj);
        const V plaqueta=PrimeraEnClase(t);
        p={V(-.38,.9,-1.94),16.8};
        p.Ir(f,.04,.86,V(-1.84,.65,-1.98),10.7);
        p.Ir(f,1.23,2.12,V(-2.48,.76,-3.16),6.92,2.);
        p.Ir(f,2.94,3.89,V(-.56,.65,-2.30),6.38);
        p.Ir(f,4.,4.89,plaqueta+V(-1.45,.1,-.81),4.27);
        p.Ir(f,5.33,6.37,V(-.71,.62,-2.50),2.66,-3.);
        p.Ir(f,7.15,7.95,V(-.64,.63,-2.17),1.96,2.);
        p.Ir(f,8.69,9.61,V(.21,.62,-2.34),6.71);
        p.Ir(f,10.16,10.98,V(.58,.78,-2.28),8.55);
        break;}
    case 75:{
        constexpr FClave reloj[]={{0.,1.47},{1.22,1.63},{3.35,1.68},{4.75,1.81},{5.5,2.18},{5.94,2.86},{8.94,4.24},{12.,7.}};
        t=InstanteDe(f,reloj);
        p={V(.58,.78,-2.28),8.55};
        p.Ir(f,0.,.69,V(2.11,1.19,-.92),8.64);
        p.Ir(f,1.61,2.39,V(.78,1.26,-2.95),4.8);
        p.Ir(f,2.61,3.49,V(2.13,1.48,-2.75),6.95);
        p.Ir(f,3.77,4.48,V(2.11,1.39,-1.65),7.83);
        p.Ir(f,4.87,5.57,V(2.18,1.45,-2.17),8.52);
        p.Ir(f,5.66,6.62,Medio,.315);
        p.Ir(f,6.97,7.69,Medio,.173);
        p.Ir(f,8.67,9.51,Medio,.31);
        p.Ir(f,10.38,11.54,pareja,7.98);
        break;}
    case 76:{
        constexpr FClave reloj[]={{0.,0.},{4.73,.12},{5.05,1.21},{5.83,2.38},{6.94,4.33},{7.63,5.29},{11.,7.}};
        t=InstanteDe(f,reloj);
        const V sitio=Mezcla(Nodo(3,3),Nodo(4,3),.5);
        p={pareja,7.98};
        p.Ir(f,.07,.87,zona,15.8);
        p.Ir(f,.98,1.78,V(-6.25,2.18,-7.25),7.5);
        p.Ir(f,2.69,3.49,sitio,3.55);
        p.Ir(f,5.41,6.19,V(-5.77,2.2,-6.8),8.2);
        p.Ir(f,6.25,6.94,V(-2.1,1.75,-4.98),15.84);
        p.Ir(f,7.04,7.71,Nodo(4,2),7.56,-2.);
        p.Ir(f,7.89,8.56,V(-4.29,1.99,-6.02),11.25);
        p.Ir(f,8.99,9.81,zona,17.52);
        break;}
    case 77:
        t=7.+.23*f;
        p={zona,17.52};
        p.Ir(f,.01,.88,V(1.37,.67,-2.62),7.6);
        p.Ir(f,1.02,1.71,V(-.39,.67,-2.78),5.7);
        p.Ir(f,1.97,2.97,V(.88,.61,-.66),3.41,-2.);
        p.Ir(f,3.51,4.46,V(.88,.61,-.59),1.98);
        p.Ir(f,5.72,6.69,pareja,7.18);
        p.Ir(f,7.04,7.98,Medio,1.56);
        p.Ir(f,8.17,9.18,Medio,.319);
        p.Ir(f,9.47,10.59,Medio,.086);
        break;
    case 78:{
        const V izq=SitioA-V(.0038,0.,0.);
        const V tramo=Mezcla(Puente(FibC[380]),Receptor(GammaC[0]),.5);
        p={Medio,.086};
        p.Ir(f,.91,1.61,Medio,.071);
        p.Ir(f,1.93,2.42,Medio,.046);
        p.Ir(f,2.87,3.56,Medio,.051,2.);
        p.Ir(f,3.94,4.76,Medio,.085);
        p.Ir(f,5.36,6.69,Medio-V(.010,0.,0.),.036,-5.,3.);
        p.Ir(f,6.81,8.63,Puente(FibB[245]),.0158,5.,-2.);
        p.Ir(f,8.97,9.64,Medio,.049);
        p.Ir(f,9.88,10.59,izq,.0168);
        p.Ir(f,10.97,11.61,Medio,.069);
        p.Ir(f,11.83,12.62,tramo,.0152);
        p.Ir(f,13.09,13.98,SitioA,.0104);
        break;}
    case 79:
        t=segundos;
        p={SitioA,.0104};
        p.Ir(f,.01,.88,SitioA,.00515);
        p.Ir(f,2.87,3.61,contacto,.00254);
        p.Ir(f,4.09,4.89,contacto,.00157);
        p.Ir(f,5.88,6.63,contacto,.00124,1.);
        p.Ir(f,7.47,8.22,SitioA,.00448);
        p.Ir(f,8.39,9.17,metal,.00172);
        p.Ir(f,9.23,9.87,metal,.00131,-2.);
        p.Ir(f,10.11,10.93,SitioA,.00463);
        p.Ir(f,11.18,11.83,SitioA,.00592,3.);
        p.Ir(f,11.97,12.61,SitioA,.00407);
        break;
    case 83:
        // El par y sus puentes ya se han formado. El control conserva
        // el extremo ilustrativo de la clase y sólo atenúa la vía TXA2.
        t=7.+.29*f;cox=.78*Suave(4.82,5.92,f);
        p={pareja,9.84};
        p.Ir(f,.21,1.03,V(2.25,1.31,-2.44),7.98);
        p.Ir(f,2.52,3.42,V(1.14,1.22,-1.95),4.55);
        p.Ir(f,4.18,4.98,V(2.25,1.31,-2.44),7.98);
        p.Ir(f,7.91,8.73,Medio,.39);
        p.Ir(f,8.89,9.71,pareja,8.16);
        break;
    default:break;
    }
    return p;
}

static void RotulosDeClase(FLienzo& m,const FPared& p){
    const double f=m.Frase;
    switch(m.Tema){
    case 73:
        if(f<4.03){
            m.Marca(p.Corte(-6.8,.28),TEXT("Endotelio continuo"),-1,Marfil);
            m.Marca(p.Corte(7.3,6.82),TEXT("Pared arterial"),-1,Claro);
            m.Marca(V(18.,2.,4.),TEXT("Sangre"),1,Rojo);
        }
        if(f>=3.94&&f<7.05)m.Marca(RojoGuia(m.T),f<5.?TEXT("Glóbulo rojo"):f<6.?TEXT("Corte · centro fino"):TEXT("Diámetro ≈ 8 µm"),1,Rojo);
        if(f>=7.05&&f<9.08)m.Marca(DiscoGuia(m.T),TEXT("Plaqueta · 3 µm"),1,Marfil);
        if(f>=7.62)m.Marca(p.Corte(f<9.?7.2:6.9,.24),TEXT("Endotelio"),1,Marfil);
        if(f>=9.)m.Marca(p.Corte(6.05,3.65),TEXT("Colágeno cubierto"),-1,Claro);
        break;
    case 74:
        if(f<1.77)m.Marca(p.Corte(-.18,.29),TEXT("Borde del endotelio"),-1,Marfil);
        if(f<3.87||f>=7.08)m.Marca(p.Libre(f<3.87?4.39:2.3,.21,.84),TEXT("Colágeno expuesto"),-1,Claro);
        if(f>=3.83&&f<4.58)m.Marca(PrimeraEnClase(m.T),TEXT("Plaqueta en tránsito"),1,Marfil);
        if(f>=9.12)m.Marca(BaseA+V(.19,.87,.03),f<10.?TEXT("Plaqueta activada"):TEXT("Plaqueta adherida"),1,Marfil);
        break;
    case 75:
        if(f<2.16||f>=11.22)m.Marca(BaseA+V(-.22,.78,.35),TEXT("Plaqueta adherida"),-1,Marfil);
        if((f>=.32&&f<1.91)||(f>=4.81&&f<5.82)||f>=11.22)
            m.Marca(Llegada(BaseB,2.25,m.T,.91,2.14),TEXT("Segunda plaqueta"),1,Marfil);
        if(f>=5.77&&f<6.47)m.Marca(BordeMembrana(0,.006,.05),TEXT("Membrana"),-1,Marfil);
        if(f>=9.2&&f<10.6)m.Marca(BordeMembrana(0,.006,.05),TEXT("Membrana"),-1,Marfil);
        if(f>=10.6)m.Marca(Medio,TEXT("Puentes de fibrinógeno"),1,Ligando);
        break;
    case 76:
        if(f<.94||f>=9.41)m.Marca(Medio,TEXT("Puentes plaquetarios"),1,Ligando);
        if(f>=6.12)m.Marca(Nodo(f<6.53?3:5,2),TEXT("Red de fibrina"),1,Claro);
        if(f>=7.03&&f<8.1)m.Marca(Nodo(4,2),TEXT("Enlaces por XIIIa"),-1,Ligando);
        if(f>=9.33)m.Marca(BaseA-V(RadioA-.04,0.,0.),TEXT("Adhesión"),-1,Vinculo);
        break;
    case 77:
        if(f<2.15)m.Marca(BaseA+V(-.29,.81,.46),TEXT("Plaqueta adherida"),1,Marfil);
        if(f>=2.16&&f<3.9)m.Marca(BaseA+V(.23,.58,.99),TEXT("Membrana"),1,Marfil);
        if(f>=6.21&&f<7.48)m.Marca(BaseB+V(-.74,.74,.28),TEXT("Segunda plaqueta"),1,Marfil);
        if(f>=6.57)m.Marca(Medio,f>=10.?TEXT("Fibrinógeno · 45 nm"):TEXT("Zona de unión"),-1,Ligando);
        if(f>=7.87&&f<10.12)m.Marca(BordeMembrana(1,.006,.024),TEXT("Membrana"),1,Marfil);
        break;
    case 78:
        if(f<1.01||(f>=4.57&&f<5.28)){
            m.Marca(BordeMembrana(0,.011,.009),TEXT("Primera plaqueta"),-1,Marfil);
            m.Marca(BordeMembrana(1,.011,-.009),TEXT("Segunda plaqueta"),1,Marfil);
        }
        if((f>=.94&&f<2.04)||(f>=4.13&&f<5.21)||(f>=11.5&&f<12.05)){
            m.Marca(Receptor(B3b[245]),TEXT("Integrina αIIbβ3"),-1,Vinculo);
            m.Marca(Receptor(AIIb[223],true),TEXT("Integrina · copia"),1,Vinculo);
        }
        if(f>=2.&&f<3.04){
            m.Marca(Puente(FibC[12]),TEXT("Fibrinógeno"),-1,Ligando);
        }
        if(f>=3.02&&f<4.18){
            m.Marca(Puente(FibC[223]),TEXT("Cadena γ · izquierda"),-1,Ligando);
            m.Marca(Puente(FibF[245]),TEXT("Cadena γ · derecha"),1,Ligando);
        }
        if(f>=5.19&&f<10.13){
            m.Marca(Puente(FibB[245]),TEXT("Fibrinógeno · 3GHG"),-1,Ligando);
            if(f<6.09)m.Marca(Receptor(B3b[245],true),TEXT("Cabeza · 2VDO"),1,Vinculo);
        }
        if(f>=10.05&&f<11.54){
            m.Marca(Receptor(B3b[286]),TEXT("Cabeza · 2VDO"),-1,Vinculo);
            m.Marca(Receptor(GammaC[2]),TEXT("Fragmento γ"),1,Ligando);
        }
        if(f>=11.95&&f<13.23){
            m.Marca(Mezcla(Puente(FibC[380]),Receptor(GammaC[0]),.45),TEXT("Tramo no resuelto"),1,Claro);
        }
        if(f>=12.88)m.Marca(SitioA,TEXT("Contacto izquierdo"),-1,Vinculo);
        break;
    case 79:
        if(f<8.36||f>=10.76){
            m.Marca(Atomo(Lys406),f>=5.86&&f<7.76?TEXT("N · Lys406"):TEXT("Lys406 · cadena γ"),1,Ligando);
            if(f<3.||f>=3.9)m.Marca(Atomo(Asp224),f>=5.86&&f<7.76?TEXT("O · Asp224"):TEXT("Asp224 · αIIb"),-1,Vinculo);
        }
        if(f<3.12||f>=8.03){
            m.Marca(Atomo(IonMg),TEXT("Magnesio · Mg²⁺"),-1,0xA4ED85);
            if(f<3.||f>=8.94)m.Marca(Atomo(Asp410),f>=8.94&&f<10.5?TEXT("O · Asp410"):TEXT("Asp410 · cadena γ"),1,Ligando);
        }
        break;
    case 83:
        if(f<.91||f>=9.56)m.Marca(BaseA+V(-.31,.83,.08),TEXT("Plaqueta activada"),-1,Marfil);
        if(f<2.69||f>=7.79)m.Marca(Medio,TEXT("Puentes formados"),-1,Ligando);
        if(f>=8.15&&f<9.32)m.Marca(BordeMembrana(1,.006,.05),TEXT("Segunda plaqueta"),1,Marfil);
        break;
    default:break;
    }
}

static void Rotulos(FLienzo& m,const FPared& p){
    if(m.H<Campo(m.K)*.90||m.H>Campo(m.K)*1.31)return;
    switch(m.K){
    case 0:
        m.Rot(p.Corte(-6.8,.28),TEXT("Endotelio continuo"),-1,2.35,Marfil);
        m.Rot(p.Corte(7.3,6.82),TEXT("Matriz cubierta"),-1,-1.76,Claro);
        m.Rot(V(19.,2.,9.),TEXT("Corriente de eritrocitos"),1,2.14,Rojo);
        m.Rot(V(5.,2.,-8.),TEXT("Plaquetas libres"),1,-1.72,Marfil);
        break;
    case 1:{
        const V a=Llegada(BaseA,2.4,m.T,1.28,.37);
        const double s=Suave(.02,.53,Suave(1.98,2.85,m.T));
        const V objetivo=Mezcla(BaseA+V(-.78,.25,-1.32),a,s);
        m.Rot(p.Corte(-6.8,.28),TEXT("Borde del endotelio"),-1,2.44,Marfil);
        m.Rot(p.Libre(7.72,.33,1.03),TEXT("Colágeno expuesto"),-1,-1.87,Claro);
        m.Rot(Lazo(0,.54,p,objetivo,m.T),TEXT("Factor von Willebrand"),-1,-.12,Vinculo);
        m.Rot(a-V(RadioA-.04,0.,0.),m.T<2.4?TEXT("Plaqueta en tránsito"):TEXT("GPIb · adhesión"),1,2.21,Marfil);
        m.Rot(V(17.,.1,-9.),TEXT("Flujo distal"),1,-1.98,Rojo);
        break;}
    case 2:{
        const V b=Llegada(BaseB,2.25,m.T,.91,2.14);
        m.Rot(BaseA+V(-.24,.95,.59),TEXT("Plaqueta activada"),-1,1.56,Marfil);
        m.Rot(V(-1.49,3.10,-8.57),TEXT("ADP · otra señal"),-1,-1.86,ViaADP);
        m.Rot(m.Bloq>.98?V(1.21,1.29,-1.66):V(4.18,2.81,4.40),TEXT("COX-1 y TXA2"),1,2.12,ViaTX);
        if(m.T>2.25)m.Rot(Medio,TEXT("Puentes de fibrinógeno"),1,-1.24,Ligando);
        else m.Rot(b,TEXT("Segunda plaqueta"),1,-1.24,Marfil);
        break;}
    case 3:
        m.Rot(p.Corte(-2.,.49),TEXT("Casquete roto"),-1,2.03,Marfil);
        m.Rot(V(-6.8,2.17,-7.64),TEXT("Trombina · actividad"),-1,-1.83,Lila);
        m.Rot(BaseB,TEXT("Agregado plaquetario"),1,1.89,Ligando);
        if(m.T>1.22)m.Rot(Nodo(m.T<2.82?1:5,2),TEXT("Red de fibrina"),1,-1.83,Claro);
        break;
    case 4:
        m.Rot(BaseA+V(-.43,.78,.59),TEXT("Plaqueta adherida"),-1,2.41,Marfil);
        m.Rot(BaseA-V(RadioA-.04,0.,0.),TEXT("vWF y GPIb"),-1,-.16,Vinculo);
        m.Rot(BaseA+V(-1.41,.23,-.98),TEXT("Filopodio"),-1,-2.36,Marfil);
        m.Rot(BaseB+V(.30,.85,.42),TEXT("Segunda plaqueta"),1,2.15,Marfil);
        m.Rot(Medio,TEXT("Zona de unión"),1,-1.44,Ligando);
        break;
    case 5:
        m.Rot(Receptor(AIIb[223]),TEXT("Integrina αIIbβ3"),-1,1.66,Vinculo);
        m.Rot(SitioA,TEXT("Contacto con la cadena γ"),-1,-1.57,Ligando);
        m.Rot(Puente(FibB[245]),TEXT("Fibrinógeno"),1,2.15,Ligando);
        m.Rot(Mezcla(Puente(FibF[381]),Receptor(GammaC[0],true),.5),TEXT("Tramo no resuelto"),1,-1.04,Claro);
        m.Rot(Receptor(B3b[382],true),TEXT("Cabeza de la integrina"),1,-2.74,ViaADP);
        break;
    case 6:
        m.Rot(Atomo(IonMg),TEXT("Mg · sitio MIDAS"),-1,2.33,Vinculo);
        m.Rot(Atomo(Ser121),TEXT("Ser121 · β3"),-1,.37,ViaADP);
        m.Rot(Atomo(Asp224),TEXT("Asp224 · αIIb"),-1,-2.13,Vinculo);
        m.Rot(Atomo(Asp410),TEXT("Asp410 · cadena γ"),1,1.82,Ligando);
        m.Rot(Atomo(Lys406),TEXT("Lys406 · cadena γ"),1,-1.76,Ligando);
        break;
    default:break;
    }
}
} // namespace Micro

FVector Centro(int32 Etapa){return Micro::FBase(Etapa).Global(Micro::Foco(Etapa));}
double Alto(int32 Etapa){return Micro::Campo(Etapa)*Micro::Escala;}
double Giro(int32 /*Etapa*/){return AstraCoronariaFocal::Giro(4);}
double Elevacion(int32 /*Etapa*/){return AstraCoronariaFocal::Elevacion(4);}

void Guiar(int32 Tema,double Frase,double Segundos,FVector& CentroAtlas,double& AltoCm,
           double& GiroGrados,double& ElevacionGrados,double& Instante,double& BloqueoCOX){
    using namespace Micro;
    const int32 k=EtapaDe(Tema);
    if(k<0||!std::isfinite(Frase)||Frase<0.)return;
    const double segundos=std::isfinite(Segundos)?Fijar(Segundos,0.,1.e9):0.;
    const auto p=Recorrido(Tema,Fijar(Frase,0.,14.),segundos,Instante,BloqueoCOX);
    CentroAtlas=FBase(k).Global(p.C);AltoCm=p.H*Escala;
    GiroGrados=Giro(k)+p.G;ElevacionGrados=Elevacion(k)+p.A;
}

void Construir(FAstraDibujo& E,double Segundos,int32 Etapa,double BloqueoCOX,double CampoMicras,
               int32 Tema,double Frase){
    using namespace Micro;
    const int32 k=Etapa<0?0:Etapa>6?6:Etapa;
    const double t=std::isfinite(Segundos)?Fijar(Segundos,0.,1.e9):0.;
    const double u=std::isfinite(BloqueoCOX)?Fijar(BloqueoCOX):0.;
    const bool clase=EtapaDe(Tema)==k&&std::isfinite(Frase)&&Frase>=0.;
    const double h=std::isfinite(CampoMicras)&&CampoMicras>0.?Fijar(CampoMicras,clase?.001:.003,285.):Campo(k);
    FLienzo m(E,k,t,u,h);
    if(clase){m.Tema=Tema;m.Frase=Fijar(Frase,0.,14.);}
    constexpr int32 reserva=61000;
    auto& g=m.G;
    g.V.Reserve(g.V.Num()+reserva);g.N.Reserve(g.N.Num()+reserva);
    g.C.Reserve(g.C.Num()+reserva);g.I.Reserve(g.I.Num()+reserva*5);
    const FPared pared(k!=0);
    if(clase){
        const bool par=Tema==75||Tema==83||k>=4;
        if(!par||h>=4.3||(Tema==77&&Frase<6.78)){Fondo(m);Pared(m,pared);}
        if(k==0||h>=11.){Receso(m,pared);Sangre(m);EnPaso(m);}
        if(k>=1&&(!par||h>=.42))Agregado(m,pared);
        if(par&&h<.42&&(k!=6||h>=.020)){Membrana(m,0);Membrana(m,1);}
        if(par||k==3){
            if(k==6)Detalle(m);
            else if(k==5||(k==4&&h<.215))Enlace(m);
            else if(Tema!=75||m.Frase>=5.94)ReceptoresDeClase(m);
        }
        RotulosDeClase(m,pared);
        return;
    }
    if(k<=3||h>=4.3){Fondo(m);Pared(m,pared);}
    if(k<=3||h>=15.){Receso(m,pared);Sangre(m);EnPaso(m);}
    if(k>=1&&(k<=3||h>=.42))Agregado(m,pared);
    if(k>=4&&h<.42&&h>=.020){Membrana(m,0);Membrana(m,1);}
    if(k>=4&&h>1.75&&h<16.)EnsambleCelular(m);
    if(k>=4&&h<=1.75){
        if(h>=.020)Enlace(m);
        else Detalle(m);
    }
    Rotulos(m,pared);
}
} // namespace AstraHemostasia
