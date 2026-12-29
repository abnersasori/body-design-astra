#include "AstraBarreraEntrada.h"
#include "AstraDibujo.h"
#include "AstraContenidoO2.h"

namespace AstraBarreraEntrada {
namespace Septo {
using V=FVector;
using E=FAstraDibujo;
using D=FAstraLibroFocal::FDestino;
using M=FAstraPiel;
using C=FColor;
constexpr double Pi=3.14159265358979323846;
constexpr uint32 Agua=0x82D6EC,Gas=0x6BFAF5,Coral=0xFF978A,Oro=0xFBC782,Marfil=0xFFE2BB;
static double S(double x){return FMath::Sin(x);}
static double K(double x){return FMath::Cos(x);}
static double Cuad(double x){return x*x;}
static double Sat(double x){return FMath::Clamp(x,0.,1.);}
static double Suave(double a,double b,double x){const double u=Sat((x-a)/(b-a));return u*u*(3.-2.*u);}
static double G(double x){return FMath::Exp(-x*x);}
template<class T>static T Mezcla(T a,T b,double u){return a+(b-a)*u;}
static C Tinte(uint32 rgb,double valor=1.){
    const auto c=AstraColor(rgb)*float(valor);
    const auto t=c.ToFColor(false);
    return C(t.R,t.G,t.B,255);
}
static C Veta(uint32 a,uint32 b,double t,double luz){
    const float w=float(Sat(t));
    const auto c=(AstraColor(a)*(1.f-w)+AstraColor(b)*w)*float(luz);
    const auto r=c.ToFColor(false);
    return C(r.R,r.G,r.B,255);
}
static C Luz(C c,double l){
    auto canal=[l](uint8 q){return uint8(FMath::Clamp(q*l+.5,0.,255.));};
    return C(canal(c.R),canal(c.G),canal(c.B),c.A);
}
static V Unidad(V n){return n.SizeSquared()<1.e-20?V(0.,1.,0.):n/FMath::Sqrt(n.SizeSquared());}
static void Fundir(M& m,int i,double retiro){
    const V normal=V(0.,m.N[i].Y<0.?-1.:1.,0.);
    m.N[i]=Unidad(Mezcla(m.N[i],normal,retiro));
    m.C[i]=Luz(m.C[i],Cuad(1.-retiro));
    m.C[i].B+=uint8(2.*retiro);
}
// La semilla depende de la trayectoria y del intervalo. Rebobinar reproduce la
// misma posición, también si se saltan cuadros o se busca en la narración.
static double Azar(int i){
    uint32 a=uint32(i)*747796405u+2891336453u;
    a=((a>>((a>>28)+4))^a)*277803737u;
    return double((a>>22)^a)*(1./4294967296.);
}
static double Ruido(int i,double t){
    const int j=FMath::FloorToInt(t);
    const uint32 k=uint32(i)*100003u+uint32(j);
    return 2.*Mezcla(Azar(int(k)),Azar(int(k+1)),Suave(0.,1.,t-j))-1.;
}

// Los bordes que deben encontrarse usan la misma parametrización. Las normales
// del relieve proceden de las derivadas de la superficie ya desplazada.
template<class Punto>
static int Parche(M& m,int nx,int ny,bool invertir,Punto punto){
    const int base=m.V.Num(),ancho=nx+1;
    for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i)punto(i,double(j)/ny);
    for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
        const int h=base+j*ancho+i;
        const V u=m.V[i==nx?h:h+1]-m.V[i==0?h:h-1];
        const V v=m.V[j==ny?h:h+ancho]-m.V[j==0?h:h-ancho];
        m.N[h]=Unidad(invertir?v^u:u^v);
        if(i==nx||j==ny)continue;
        if(invertir){
            m.Cara(h,h+ancho+1,h+1);m.Cara(h,h+ancho,h+ancho+1);
        }else{
            m.Cara(h,h+1,h+ancho+1);m.Cara(h,h+ancho+1,h+ancho);
        }
    }
    return base;
}

// El eje x sigue el flujo. +Y es el lado retirado para el corte. +Z es
// el alvéolo ventilado. La luz es oval y se ensancha junto a las bifurcaciones.
constexpr int Centro=186,Nx=2*Centro;
static double X(int i){
    const double u=i-Centro,d=FMath::Max(0.,FMath::Abs(u)-144.);
    return .14*u+(u<0.?-1.:1.)*.0152*d*d;
}
static V Eje(double x){
    return V(x,.28*S(.262*x)+.16*S(.551*x),.285*S(.317*x)+.091*S(.838*x)+.012*x);
}
static double Borde(double x){return -.108-.025*S(.7*x)-.017*K(1.42*x);}
static V LuzCapilar(double x,double a){
    const double b=.33*G((x-8.4)/3.8)+.51*G((x+12.04)/3.9);
    const double micro=.038*S(1.23*x+3.7*a)+.027*K(2.81*x-5.1*a)+.012*K(6.4*x+13.3*a);
    const double rz=4.225+.085*K(.535*x)+.064*S(.72*x+1.2*a)+micro+b*.38;
    const double ry=4.005+.118*K(.389*x)+.117*S(.561*x+2.55*a)+micro+b;
    return Eje(x)+V(0.,-ry*S(a),rz*K(a));
}
// Dos zonas de espesor desigual. Arriba las basales están adosadas y los
// núcleos quedan fuera del área fina. Abajo hay intersticio de sostén.
struct Corte {
    V p[5]; // luz, cara externa del endotelio, base epitelial, epitelio, líquido
    double nucleo,estroma;
    Corte(double x,int lado){
        const double signo=double(lado);
        p[0]=LuzCapilar(x,lado==1?Borde(x):Pi-Borde(x));
        nucleo=lado==1?G((x-13.5)/3.15)+.84*G((x+17.7)/3.73):G((x+5.25)/3.87)+.67*G((x-20.)/4.);
        estroma=lado==1?.67*G((x+11.2)/3.05)+.35*G((x-8.31)/2.72):1.14+.32*K(x*.51)+.98*G((x-4.6)/4.57);
        const double endo=.164+.022*S(2.75*x)+.015*K(.93*x)+.014*S(7.1*x)+.09*estroma+(lado<0?1.38*nucleo:0.);
        const double basal=.091+.012*K(3.3*x-.3)+.009*S(1.87*x)+estroma;
        const double epi=.158+.021*K(x*1.31)+.013*S(x*4.8)+.01*K(8.2*x)+(lado>0?1.61*nucleo:0.);
        const double liquido=.094+.012*K(x*2.8)+.014*S(x*1.09);
        p[1]=p[0]+V(0.,.022+.012*K(x*4.13),signo*endo);
        p[2]=p[1]+V(0.,.014*S(2.21*x),signo*basal);
        p[3]=p[2]+V(0.,.007-.021*S(1.59*x),signo*epi);
        p[4]=p[3]+V(0.,-.011,signo*liquido);
    }
    V Entre(int capa,double u)const{
        V q=Mezcla(p[capa],p[capa+1],u);
        q.Y+=S(Pi*u)*(.009+.009*K(4.23*q.X+capa)+.015*FMath::Abs(p[capa].Z-p[capa+1].Z));
        return q;
    }
};

// El capilar se comunica con dos ramas que se alejan por el plano del
// tabique. Cada abertura y su rama comparten exactamente el mismo contorno.
struct Boca {int i,r;double curva;};
constexpr Boca Ramas[]={{Centro-86,22,-1.},{Centro+60,23,1.}};
static double Abertura(int i){
    for(const auto& b:Ramas){
        const double u=double(i-b.i)/b.r;
        if(FMath::Abs(u)<1.)return .789*FMath::Sqrt(1.-u*u)*(.99+.049*S(4.1*u+b.curva));
    }
    return 0.;
}
static double Encuentro(double x){return Pi*.5+.075*S(x*.53)+.041*K(.84*x);}
static V BocaEn(int i,int lado){return LuzCapilar(X(i),Encuentro(X(i))-lado*Abertura(i));}
static void Capilar(M& m){
    for(int lado:{1,-1}){
        Parche(m,Nx,26,lado<0,[&](int i,double w){
            const double x=X(i),b=Borde(x);
            const double a=Mezcla(lado>0?b:Pi-b,Encuentro(x)-lado*Abertura(i),w);
            V p=LuzCapilar(x,a);
            const double fisura=G((x+6.1+.64*S(2.05*a)+.21*S(7.21*a))/.106)+G((x-13.4+.52*S(3.2*a))/.105);
            const double ondula=K(.64*x+2.21*S(a*4.8+x*.39))+.68*S(1.7*x-5.1*a)+.42*S(4.3*x+11.9*a);
            const double nuc=G((x-1.43)/3.8)*G((a-2.2)/.38);
            p.Y+=.53*nuc*4.*w*(1.-w);
            const double luz=(.32+.68*Cuad(1.-w))*(1.-.24*fisura-.52*nuc);
            m.Vertice(p,V::ZeroVector,Veta(0x783043,0xE18C76,.34+.123*ondula+.29*Cuad(K(a)),luz));
        });
    }
    for(const auto& b:Ramas){
        const V centro=Eje(X(b.i));
        Parche(m,b.r*4,35,false,[&](int i,double w){
            const int lado=i<=2*b.r?1:-1;
            const int ix=b.i-b.r+(lado>0?i:4*b.r-i);
            const V p=BocaEn(ix,lado);
            const double u=Suave(0.,.31,w);
            const double c=1.-.075*S(w*Pi)+.022*S(w*10.+(p.X-centro.X)*1.1);
            const V d=(p-centro);
            // La rama gira fuera del eje óptico. Al fondo se ve otra cara
            // de endotelio en vez del vacío detrás del extremo de la malla.
            const double giro=.5*Pi*Suave(.53,1.,w);
            const double avance=7.7*w*w+7.8*Suave(.58,1.,w);
            V q=centro+V(d.X*c*K(giro)+b.curva*avance,-4.3-13.2*w+b.curva*d.X*c*S(giro),.53*S(5.1*w)+c*d.Z);
            q.Y=Mezcla(p.Y,q.Y,u);
            q.X=Mezcla(p.X,q.X,u);q.Z=Mezcla(p.Z,q.Z,u);
            const double luz=(.35+.048*K(2.65*d.Z-d.X+w*4.19))*(1.-.74*Suave(.03,.75,w));
            m.Vertice(q,V::ZeroVector,Veta(0x783043,0xB86554,.51+.25*S(d.X*1.29+d.Z*.62+w*3.),luz));
        });
    }
}

static void Estratos(M& m,const Corte* cortes,int lado){
    for(int c=0;c<4;++c){
        const int pasos=c==3?2:(c==1?10:7);
        Parche(m,Nx,pasos,lado>0,[&](int i,double u){
            const auto& pared=cortes[i];
            V p=pared.Entre(c,u);
            const double x=p.X;
            const double v=.116*S(2.58*x+3.11*u)+.087*K(1.43*x+4.02*p.Z)+.094*S(8.31*x+9.*u)+.071*K(14.*x-3.6*p.Z);
            const double borde=.72+.28*Suave(0.,.29,FMath::Min(u,1.-u));
            const double nucleo=pared.nucleo*G((u-.51)/.402);
            C color;
            if(c==3){
                color=Veta(0x71A8B9,0xCAF2EA,.16+.7*u+.22*v,.91+.066*v);
            }else if((lado>0&&c==2)||(lado<0&&c==0)){
                const double cromatina=Suave(.31,.44,nucleo+.113*v);
                p.Y+=nucleo*.16;
                color=Veta(c==2?0xF0AD88:0xCB716E,0x663758,cromatina,borde*(.99+.57*v));
            }else if(c==1){
                const double fibras=S(13.5*p.Z-1.43*x+1.86*S(x*.64+p.Z*.91));
                const double claro=Suave(.11,.57,pared.estroma);
                color=Veta(0xFCD498,0xB1645D,claro*(.63+.23*fibras+v),borde*(1.+.32*v));
            }else{
                color=Veta(c==0?0xAC4E57:0xC96862,c==0?0xE87F71:0xF6B898,.48+v+.18*u,borde);
            }
            m.Vertice(p,V::ZeroVector,color);
        });
    }
}

// Relieve de los tabiques al fondo. Las crestas siguen una red irregular
// compartida por el color y la altura. El primer plano conserva el calibre
// y el espesor del segmento que se acaba de seccionar.
static double Red(double x,double y){
    x=(x+.91*S(y*.31)+.53*K(.7*x+y*.46))/11.1;
    y=(y+1.33*K(x*3.3+y*.22)+.41*S(x*7.9))/9.4;
    const int j=FMath::FloorToInt(x),k=FMath::FloorToInt(y);
    double a=9.,b=9.;
    for(int v=k-1;v<=k+1;++v)for(int u=j-1;u<=j+1;++u){
        const int h=u*913+v*4337+282;
        const double d=Cuad(x-u-.12-.76*Azar(h))+Cuad(y-v-.12-.76*Azar(h+31));
        if(d<a){b=a;a=d;}else if(d<b)b=d;
    }
    return G(2.55*(FMath::Sqrt(b)-FMath::Sqrt(a)));
}
static void Alveolo(M& m,M& film,const Corte* cortes,int lado){
    const int filas=lado>0?75:42;
    const int humedas=lado>0?20:10;
    const int inicio=film.V.Num();
    Parche(m,Nx,filas,lado>0,[&](int i,double u){
        const auto& corte=cortes[i];
        V p=corte.p[3];
        const double d=8.7*u+19.1*u*u+51.*u*u*u;
        const double salida=Suave(.0,5.8,d),lejania=Suave(5.8,75.,d);
        const double x=p.X*(1.+1.34*lejania);
        const double y=p.Y-d;
        const double red=Red(x,y*lado);
        const double ondula=.42*K(.412*x+.232*y)+.37*S(.63*y-.317*x)+.19*S(1.17*x+.931*y);
        const double altura=(1.48*red-.84+ondula)*(1.+.33*lejania)+.0091*Cuad(FMath::Max(0.,d-11.));
        const double fino=.026*S(2.61*x-3.47*y)+.017*K(4.69*x+2.86*y)+.017*S(6.35*x-5.17*y);
        const double surco=G((x-6.3+.77*S(1.11*y)+.24*S(3.07*y))/.15)+G((x+18.-.76*S(.68*y))/.117);
        const double cresta=Mezcla(p.Z*lado,4.48+altura,salida);
        p=V(x,y,lado*(cresta+Suave(0.,.54,d)*(fino-.043*surco)));
        const double ret=1.-.45*Suave(0.,11.,d)-.32*Suave(9.,39.,d);
        const double sombra=ret*ret*(1.-.32*surco)*(.97+fino*2.6+.05*K(3.74*x+y*1.57));
        m.Vertice(p,V::ZeroVector,Veta(0x953E4C,0xF1AD92,.46+ondula*.34+.19*red-.43*lejania,sombra));
        if(u*filas<humedas+.5){
            const V q=p+(corte.p[4]-corte.p[3])*(1.-.155*Suave(0.,1.,d));
            film.Vertice(q,V::ZeroVector,Veta(0x8DB1B2,0xC2E4D5,.33+.42*red+.21*ondula,1.-.62*Suave(0.,5.,d)));
        }
    });
    // El agua usa la segunda sección translúcida existente en Astra. Las
    // normales se obtienen del mismo campo de relieve que la cara epitelial.
    const int b=m.V.Num()-(filas+1)*(Nx+1);
    // Atenuar los destellos aislados en los pliegues distantes. Se conserva
    // el detalle del plano focal y la silueta del tabique en toda la toma.
    for(int k=b;k<m.V.Num();++k){
        const V p=m.V[k];
        const double a=Suave(5.,21.,-p.Y);
        V n=V(.142*K(p.X*.3),.82,lado*(.69+.088*S(p.X*.61+p.Y*.42)));
        m.N[k]=Unidad(Mezcla(m.N[k],n,.898*a));
    }
    for(int j=0;j<=humedas;++j)for(int i=0;i<=Nx;++i){
        const int k=j*(Nx+1)+i,h=inicio+k;
        film.N[h]=m.N[b+k];
        if(i==Nx||j==humedas)continue;
        if(lado>0){
            film.Cara(h,h+Nx+2,h+1);film.Cara(h,h+Nx+1,h+Nx+2);
        }else{
            film.Cara(h,h+1,h+Nx+2);film.Cara(h,h+Nx+2,h+Nx+1);
        }
    }
}
// Fascículos de matriz, solo en el intersticio grueso. Cada uno entra y
// sale del plano de sección. Ninguno separa las basales de la zona delgada.
static void Intersticio(M& m){
    for(int h=0;h<35;++h){
        const double x0=-26.+48.*Azar(101+h),largo=3.8+8.9*Azar(703+h);
        const double nivel=.21+.56*Azar(16+h),fase=h*5.91,calibre=.023+.039*Azar(181+h);
        const C color=Tinte(h%4==0?0xA35248:h%4==1?0xF2B789:0xD28C70);
        Parche(m,46,6,false,[&](int i,double u){
            const double t=i/46.,x=x0+t*largo;
            const double a=nivel+.116*S(.92*x+fase)+.047*K(2.68*x+fase);
            V p=Corte(x,-1).Entre(1,a);
            p.Y+=.105*S(1.41*x+fase)-.081*K(2.*Pi*t)-.073;
            const double theta=2.*Pi*u;
            const double r=calibre*(.8+.16*K(fase+2.1*x));
            p+=V(0.,r*K(theta),r*.78*S(theta));
            m.Vertice(p,V::ZeroVector,color);
        });
    }
}
// La estructura es inmóvil. Compartir su teselado evita rehacer más de cien
// mil caras para cada posición de los trazadores o de los hematíes.
struct Tejido {
    M Piel[2];
    int finLuz=0;
    Tejido(){
        auto& m=Piel[0];
        m.V.Reserve(94000);m.N.Reserve(94000);m.C.Reserve(94000);m.I.Reserve(535000);
        Capilar(m);
        finLuz=m.V.Num();
        for(int lado:{1,-1}){
            TArray<Corte> cortes;cortes.Reserve(Nx+1);
            for(int i=0;i<=Nx;++i)cortes.Add(Corte(X(i),lado));
            Estratos(m,cortes.GetData(),lado);
            Alveolo(m,Piel[1],cortes.GetData(),lado);
        }
        Intersticio(m);
    }
    void Mostrar(E& e,double retirar,double central)const{
        for(int j=0;j<2;++j){
            const M& a=Piel[j];
            M& b=e.Piel[j];
            const int base=b.V.Num();
            b.V.Append(a.V);b.N.Append(a.N);b.C.Append(a.C);
            if(base==0)b.I.Append(a.I);
            else for(int i:a.I)b.I.Add(i+base);
            if(j==0){
                // Oclusión blanda sobre la pared posterior. Sigue al hematíe
                // y se disipa hacia la mitad del intervalo entre dos células.
                for(int i=base;i<base+finLuz;++i){
                    const V q=b.V[i];
                    const double x=q.X-central-.53;
                    const double k=FMath::FloorToInt(x/9.15+.5);
                    const double z=q.Z+.61;
                    const double d2=Cuad(x-9.15*k-.39*S(k*5.77))+z*z;
                    b.C[i]=Luz(b.C[i],.98-.59*FMath::Exp(-d2*.074));
                }
            }
            if(retirar>0.){
                for(int i=base;i<b.V.Num();++i){
                    Fundir(b,i,retirar);
                    b.V[i].Y-=2.4*retirar;
                }
            }
        }
    }
};

// Evans y Fung, perfil axial a 300 mOsm. La antigua primitiva usa 0,68 en
// lugar del factor 0,5 del semiespesor. Escalar el eje local y aplicar la
// inversa transpuesta a las normales conserva la misma malla que en 2DN1.
struct Celula {
    V p;
    FRotator rot;
    double radio,sat;
    V Dentro(double x,double y,double profundidad)const{
        const double u=x*x+y*y;
        const double z=.5*FMath::Sqrt(FMath::Max(0.,1.-u))*(.207+2.003*u-1.123*u*u);
        return p+rot.Quaternion().RotateVector(V(x,y,z*profundidad)*radio);
    }
    void Mostrar(E& e,double textura,double luz)const{
        M& m=e.Piel[0];
        const int desde=m.V.Num();
        e.Hematie(p,radio,sat,rot);
        const V eje=rot.Quaternion().RotateVector(V::UpVector);
        for(int i=desde;i<m.V.Num();++i){
            V& v=m.V[i];V& n=m.N[i];
            v+=eje*(V::DotProduct(eje,v-p)*(.5/.68-1.));
            n+=eje*(V::DotProduct(eje,n)*(.68/.5-1.));n.Normalize();
            const V q=v-p;
            const double r2=q.SizeSquared()/(radio*radio);
            // Curvatura suave en el sentido del flujo. Este cizallamiento
            // tiene determinante uno y se anula en el enlace con 2DN1.
            const double k=.016*textura;
            v.X+=k*(q.Y*q.Y+q.Z*q.Z);
            n-=V(0.,q.Y,q.Z)*(2.*k*n.X);
            n.Normalize();
            const double grano=.057*S(6.47*q.X+4.78*q.Z)+.051*K(9.14*q.Z+3.32*q.Y);
            const double tinte=.97-.38*G(r2/.19)-.19*Suave(.84,1.,r2)+.087*S(1.51*q.Z+.81*K(2.9*q.X))+grano;
            m.C[i]=Luz(m.C[i],luz*Mezcla(1.,tinte,textura));
            m.C[i].B+=uint8(6.*Sat((.98-sat)/.23)*textura);
        }
    }
};
static Celula Objetivo(double f){
    const double u=Sat((f-9.26)/1.90),x=-9.42*(1.-u-u*u+u*u*u);
    const double giro=Suave(9.38,10.43,f),fin=Suave(10.73,11.16,f);
    const double r=Suave(6.16,7.48,7.02);
    const FRotator rot(Mezcla(-12.+19.*giro,17.*(1.-r),fin),Mezcla(-27.+38.*giro,5.5,fin),Mezcla(43.+36.*giro,37.+44.*r,fin));
    return {Eje(x),rot,3.91,.75+.23*Suave(9.97,11.12,f)};
}
static void Vecinas(E& e,const Celula& central,double reloj,double retiro,double alto){
    for(int j=-4;j<=5;++j)if(j){
        const double x=central.p.X+j*9.15+.39*S(j*5.77);
        if(FMath::Abs(x-central.p.X)>1.84*alto+7.)continue;
        const double u=Suave(-10.,8.,x);
        Celula q={Eje(x),FRotator(11.*S(2.87*j),36.*K(1.72*j)+9.*S(.39*reloj+j),58.+19.*S(1.73*j+.51*reloj)),
                  3.73+.12*S(j*4.73),.75+.23*u};
        q.p.X+=(j>0?1.:-1.)*6.3*retiro;
        q.Mostrar(e,1.,(.62+.31*u)*(1.-.89*retiro));
    }
    // Un segmento más estrecho visto en profundidad. Las células se
    // pliegan hacia la rama, conservando volumen al cambiar la sección.
    for(const auto& b:Ramas){
        const double x=X(b.i);
        const double profundidad=8.6-.57*K(.55*reloj+x);
        const V centro=Eje(x)+V(0.,-profundidad-2.4*retiro,0.);
        auto& m=e.Piel[0];
        const int desde=m.V.Num();
        Celula cel={centro,FRotator(0.,0.,90.),3.72,b.curva<0.?.75:.96};
        cel.Mostrar(e,0.,b.curva<0.?.205:.28);
        constexpr double k=.655;
        for(int i=desde;i<m.V.Num();++i){
            V q=m.V[i]-centro,n=m.N[i];
            q=V(q.X*k,q.Y/(k*k),q.Z*k);
            n=V(n.X/k,n.Y*k*k,n.Z/k);
            // Las dos cizallas siguen la curvatura local incluso en el
            // extremo posterior del disco, donde más se aparta del eje.
            const double w=(profundidad-q.Y-4.3)/13.2;
            q.X+=7.7*b.curva*w*w;
            q.Z+=.53*S(5.1*w);
            n.Y+=(15.4*b.curva*w*n.X+2.703*K(5.1*w)*n.Z)/13.2;
            m.V[i]=centro+q;m.N[i]=Unidad(n);
            if(retiro>0.)Fundir(m,i,retiro);
        }
    }
}

// O₂ son pares de átomos a tamaño aumentado. Los puntos representan una
// muestra de trayectorias, nunca un recuento molecular ni una velocidad real.
static void Oxigeno(E& e,V centro,double r,double reloj,int id,uint32 color){
    if(r<.001)return;
    const double a=4.51*id+reloj*(1.84+.76*Azar(id))+.74*Ruido(id+76,reloj*2.84);
    const double b=.71*S(.96*reloj+id)+.47*Ruido(id+391,reloj*2.11);
    const V d=V(K(a)*K(b),S(b),S(a)*K(b))*(r*.801);
    e.Bola(centro+d,V(r),color,FRotator::ZeroRotator,10);
    e.Bola(centro-d,V(r),color,FRotator::ZeroRotator,10);
}
static V Agitacion(int k,double reloj){
    auto eje=[&](int i){
        return .29*Ruido(i,reloj*2.21)+.123*Ruido(i+143,reloj*5.66)+.056*Ruido(i+57,reloj*11.5);
    };
    return V(eje(k),eje(k+317),eje(k+929));
}
static V Cruce(double x,V destino,double u,double vuelo,V ruido){
    // Puente aleatorio condicionado a cruzar el corte. El marcador se
    // mantiene junto al plano de la sección en el breve cruce de las capas.
    const double plasma=Suave(.506,1.,u);
    const double peso=1.-Suave(.79,1.,u);
    const double aire=1.-Suave(.0,.46,u);
    x=Mezcla(x,destino.X,plasma)+ruido.X*peso;
    const Corte pared(x,1);
    // El camino rodea el borde más grueso de la célula antes de penetrar
    // en la membrana. La parte disuelta queda a la vista en el plasma.
    const double lado=S(Pi*Sat((u-.56)/.44));
    const double y=Mezcla(pared.p[2].Y+.036,destino.Y,plasma)+ruido.Y*(.077+2.3*aire+.86*plasma)*peso+
        lado*(1.87-.82*Suave(.72,1.74,destino.Y));
    double z;
    if(u<.4)z=pared.p[4].Z+vuelo*(1.-u/.4);
    else if(u<.565)z=Mezcla(pared.p[4].Z,pared.p[0].Z,(u-.4)/.165);
    else z=Mezcla(pared.p[0].Z,destino.Z,(u-.565)/.435);
    return V(x,y,z+ruido.Z*(.363+.69*aire+.51*plasma)*peso);
}
static V Difusion(E& e,const Celula& cel,double f,double reloj,double alto){
    const double presente=Suave(9.26,9.45,f)*(1.-Suave(10.95,11.11,f));
    const double radio=Mezcla(.069,.144,Suave(5.7,18.,alto));
    for(int i=0;i<42;++i){
        // Cinco trayectos hacia el plasma y dos de regreso por cohorte.
        // Esto ilustra el sentido neto bajo un gradiente de 100 frente a 40.
        const int k=i+57;
        const bool vuelve=i%7==2||i%7==5;
        const double t=reloj*(.237+.064*Azar(i/7+319))+Azar(i+138);
        const double ciclo=t-FMath::FloorToInt(t);
        const int episodio=FMath::FloorToInt(t);
        const double u=vuelve?1.-ciclo:ciclo;
        const bool central=i<14;
        const double x=(central?cel.p.X:0.)+(central?7.9:31.8)*(Azar(i*97+481+episodio*153)-.5);
        const bool toma=!vuelve&&central;
        const V meta=toma?cel.Dentro(.99*(Azar(i+episodio*41)-.5),-.48-.18*Azar(k+1),.78):
                       Eje(x)+V(.28,1.55+.19*Azar(k+122),.16+2.35*Azar(k+65));
        const V q=Cruce(x,meta,u,3.56+3.52*Azar(i+111),Agitacion(k,reloj));
        const double vida=Suave(0.,.113,u)*(1.-Suave(toma?.96:.86,1.,u));
        Oxigeno(e,q,radio*presente*vida*(.74+.17*Azar(i+81)),reloj,k,0x65DED9);
    }
    // Moléculas que no cruzan el límite durante la observación.
    for(int i=0;i<45;++i){
        const double x=(Azar(i+212)-.5)*39.;
        const V q=V(x,-3.78+5.5*Azar(i+423),6.24+10.51*Azar(i+849))+Agitacion(i+1603,reloj)*1.69;
        Oxigeno(e,q,radio*presente*(.53+.44*Azar(i+228)),reloj,i+147,0x64BDC0);
    }
    // Se sigue un único par durante toda la aproximación, hasta el interior
    // del hematíe. El enlace al hemo se enseña en la ampliación posterior.
    const double u=Sat((f-10.01)/.969);
    const V meta=cel.Dentro(.345,-.605,.73);
    const V foco=Cruce(cel.p.X+.26,meta,u,3.24,Agitacion(744,reloj)*.78);
    Oxigeno(e,foco,radio*1.23*presente*(1.-Suave(.97,1.,u)),reloj,744,Gas);
    return foco;
}

static D Viaje(D a,D b,double u){
    const double alto=a.Alto*FMath::Pow(b.Alto/a.Alto,u);
    const double v=FMath::Abs(b.Alto-a.Alto)<.001?u:(alto-a.Alto)/(b.Alto-a.Alto);
    return {Mezcla(a.Punto,b.Punto,v),alto,Mezcla(a.Giro,b.Giro,u),Mezcla(a.Elev,b.Elev,u)};
}
static D Camara(double f,const Celula& cel){
    // Primero el límite aire-tejido del volumen, luego la interfaz oblicua,
    // el cruce al ras de la pared y por último la célula completa.
    const D inicio={Corte(-5.3,1).p[4],28.,-90.,0.};
    const D general={V(-4.83,.07,2.07),15.78,-101.,13.2};
    const V punto=Corte(cel.p.X+.39,1).p[2];
    const D fino={punto+V(0.,-.04,-.32),5.42,-88.6,2.3};
    const D sangre={cel.p,9.1,-93.5,5.};
    if(f<9.74)return Viaje(inicio,general,Suave(9.26,9.74,f));
    if(f<10.54)return Viaje(general,fino,Suave(9.88,10.48,f));
    return Viaje(fino,sangre,Suave(10.56,11.16,f));
}
static void Anclas(E& e,const D& cam,const Celula& cel,double f,V foco){
    const double h=cam.Alto,x=cam.Punto.X;
    auto marcar=[&](V p,const TCHAR* texto,int lado,uint32 color){e.Rotulo(p,texto,lado,0.,color);};
    if(f<10.08){
        const double a=x-.228*h,b=x+.216*h;
        const double z=cam.Punto.Z+.26*h;
        marcar(V(a,.66,z),TEXT("Aire alveolar"),-1,Agua);
        marcar(V(b,.62,z),TEXT("PO₂ ≈ 100 mmHg"),1,Gas);
        marcar(Eje(a)+V(0.,1.53,.18),TEXT("Sangre entrante"),-1,Coral);
        marcar(Eje(b)+V(0.,1.43,-.36),TEXT("PO₂ ≈ 40 mmHg"),1,Coral);
    }else if(f<10.78){
        marcar(Corte(x-.266*h,1).p[4],TEXT("Surfactante"),-1,Agua);
        marcar(Corte(x+.20*h,1).Entre(2,.54),TEXT("Neumocito I"),1,Marfil);
        marcar(Corte(x-.185*h,1).Entre(1,.48),TEXT("Lámina basal"),-1,Oro);
        marcar(Corte(x+.265*h,1).Entre(0,.49),TEXT("Endotelio"),1,Coral);
        marcar(foco,TEXT("O₂ ampliado"),1,Gas);
    }else{
        if(f<10.965)marcar(foco,TEXT("O₂ ampliado"),1,Gas);
        if(f<11.02)marcar(Corte(x-.319*h,1).p[0]-V(0.,0.,.45),TEXT("Plasma"),-1,Marfil);
        marcar(cel.Dentro(-.47,-.28,1.),TEXT("Glóbulo rojo"),-1,Coral);
    }
}
} // namespace Septo

void Intercambio(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double f,double reloj){
    using namespace Septo;
    // Los marcadores están ampliados. Sólo ilustran la dirección neta de
    // cada gas y el movimiento térmico en ambos sentidos. Cada molécula de
    // CO₂ se representa en su forma disuelta, ya disponible para difundir.
    e.Capa=0;
    const double fase=Suave(8.95,10.67,f);
    const Celula cel=Objetivo(9.78+.61*fase);
    const double x=cel.p.X+.12;
    const double alto=Mezcla(15.7,11.86,Suave(9.,9.89,f));
    cam={V(x,.04,2.92),alto,-94.2,6.9};
    static const Tejido septo;
    septo.Mostrar(e,0.,cel.p.X);
    Vecinas(e,cel,reloj,0.,alto);
    cel.Mostrar(e,1.,.96);
    auto gas=[&](bool co2,V p,double r,int k){
        if(r<.002)return;
        if(!co2){Oxigeno(e,p,r,reloj,k,Gas);return;}
        const double a=reloj*(1.28+.44*Azar(k))+.71*Ruido(k,reloj*2.8)+k;
        const double b=.45*S(.8*reloj+.52*k);
        const V eje=V(K(a)*K(b),S(b),S(a)*K(b))*(r*1.47);
        e.Bola(p-eje,V(.88*r),Oro,FRotator::ZeroRotator,10);
        e.Bola(p,V(1.03*r),0x91522C,FRotator::ZeroRotator,10);
        e.Bola(p+eje,V(.88*r),Oro,FRotator::ZeroRotator,10);
    };
    // Se ven los dos gases en el mismo campo. Las direcciones estadísticas
    // están sesgadas en sentido contrario sin fijar un cociente fisiológico.
    for(int i=0;i<88;i++){
        const bool co2=(i%2)==0;
        const int k=i+2903;
        const double t=reloj*(.205+.111*Azar(k+1))+Azar(k+221);
        const int vuelta=FMath::FloorToInt(t);
        const double a=t-vuelta;
        const bool arriba=co2!=(i%8<2);
        const double u=arriba?1.-a:a;
        const double b=x+22.*(Azar(k*37+19*vuelta)-.5);
        const V meta=Eje(b)+V(0.,1.57+.18*Azar(k+7),.63+2.13*Azar(k+511));
        const V p=Cruce(b,meta,u,3.9+2.1*Azar(k+77),Agitacion(k,reloj));
        gas(co2,p,(co2?.105:.127)*Suave(0.,.16,a)*(1.-Suave(.81,1.,a)),k);
    }
    const double a=Suave(9.03,9.98,f),b=Suave(9.98,10.97,f);
    auto seguir=[&](bool co2,double c,int k){
        const double v=x+(co2?-2.28:2.08);
        const V d=Eje(v)+V(.06,1.72,1.74);
        const V p=Cruce(v,d,c,3.06,Agitacion(k,reloj)*.46);
        gas(co2,p,co2?.186:.219,k);return p;
    };
    const V sale=seguir(true,1.-a,477);
    const V entra=seguir(false,b,716);
    e.Rotulo(Corte(x-.31*alto,1).p[4]+V(0.,0.,2.53),TEXT("Aire alveolar"),-1,2.6,Agua);
    e.Rotulo(cel.Dentro(.33,-.34,.98),TEXT("Glóbulo rojo"),1,-2.8,Coral);
    e.Rotulo(sale,TEXT("CO₂ hacia el aire"),-1,-.3,Oro);
    e.Rotulo(entra,TEXT("O₂ hacia la sangre"),1,.58,Gas);
}

void Construir(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double f,double reloj){
    using namespace Septo;
    e.Capa=0;
    const Celula cel=Objetivo(f);
    cam=Camara(f,cel);
    if(f>=11.16){
        const double u=Suave(11.16,11.34,f);
        M& m=e.Piel[0];
        const int inicio=m.V.Num();
        if(AstraContenidoO2::Escena(e,cam,7.02+.46*u,reloj,.98)){
            // El citoplasma y el eritrocito central quedan intactos. Solo
            // aparecen progresivamente las células de fondo de la nueva vista.
            if(u<1.)for(int i=inicio;i<m.V.Num();++i)if(m.V[i].SizeSquared()>24.){
                Fundir(m,i,1.-u);
            }
            return;
        }
    }
    static const Tejido septo;
    const double retirar=Suave(10.965,11.16,f);
    septo.Mostrar(e,retirar,cel.p.X);
    Vecinas(e,cel,reloj,retirar,cam.Alto);
    cel.Mostrar(e,1.-retirar,.74+.26*Suave(9.95,11.16,f));
    const V foco=Difusion(e,cel,f,reloj,cam.Alto);
    Anclas(e,cam,cel,f,foco);
}
} // namespace AstraBarreraEntrada
