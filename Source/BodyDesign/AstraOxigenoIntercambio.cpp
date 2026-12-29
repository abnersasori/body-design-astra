#include "AstraOxigenoPaso.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"

namespace AstraHistologiaO2 {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;
static void Mitocondria(E& e,V p,double escala,double t){
    const double s=escala;
    auto sup=[&](double u,double v){
        double a=Tau*(.335+.77*u),b=UE_DOUBLE_PI*(v-.5);
        return p+V(5.1*S(b),C(b)*(1.94*S(a)+.32*C(3.42*b)),C(b)*2.11*C(a)+.19*C(4.1*b))*s;
    };
    Parche(e,34,59,sup,[](double u,double v){return Color(0x793E34,0xEB9960,.43+.25*C(14.*u-43.*v)+.15*S(121.*v));},true);
    TArray<V> borde;
    for(int j:{0,1}){
        borde.Reset();
        for(int i=0;i<=72;i++)borde.Add(sup(j,i/72.));
        e.Tubo(borde,.123*s,0xECBE75,9);
    }
    for(int i=-6;i<=6;i++){
        const double x=.73*i,an=1.93*FMath::Sqrt(1.-x*x/(5.1*5.1));
        const double k=i%2?1.:-1.;
        Curva(e,p+s*V(x,-.35,an*k),p+s*V(x-.48,-.51,-1.49*an*k),p+s*V(x+.37,.87,-.59*an*k),p+s*V(x+.23,.88,an*k),.123*s,0xD46644,15,9);
    }
    for(int i=0;i<15;i++){
        double u=Fr(.31*t+i*.47);
        e.Bola(p+s*V((1.-u)*6.+.6,1.5*C(i*2.),.59*S(t*1.1+i)+.59*C(i)),V(.129*s),0xEEC46A,FRotator::ZeroRotator,8);
    }
}
void Esteroide(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;double t=v.T;
    const bool ovario=o>=157;
    double f=v.Ajuste>=.0?v.Ajuste:v.U;
    if(o==152||o==153||o==158){
        V centro(.0,.2,.0);
        e.Capa=1;e.Bola(centro,V(8.98,4.18,5.68),0x855953,FRotator(-8.,.0,.0),28);
        e.Capa=0;
        e.Bola(V(-5.1,-.75,1.02),V(2.63,2.08,2.53),0x784262,FRotator::ZeroRotator,20);
        for(int i=0;i<37;++i){
            const double z=Tau*i/37.;
            V q=V(6.5*C(z),-1.2+.63*S(4.*i),4.27*S(z));
            auto radio=.33+.56*Variar(i+3.);
            e.Bola(q,V(radio),Color(0xD58442,0xF8C36B,.52+.43*S(i)),FRotator::ZeroRotator,10);
        }
        for(int j=0;j<5;++j){
            TArray<V> red;
            for(int i=0;i<32;++i){
                double h=i/31.;
                red.Add(V(-6.3+5.31*h,-.35+.48*C(15.*h+j),-4.+.47*j+1.2*S(6.*h+.47*j)));
            }
            e.Tubo(red,.133,0x7D9E89,8);
        }
        V mito(1.45,.75,.0);
        Mitocondria(e,mito,.88,v.T);
        double k=AnimarEntre(.02,.68,f);
        for(int j=0;j<28;j++){
            double s=Fr(j*.317+t*.277);V q=V(1.62+3.98*S(j*23.),2.*C(j),5.17-4.13*s);
            Gas(e,q,.123,true,t+j);
        }
        v.Marcar(d,TEXT("Mitocondria"),mito+V(-2.,1.77,.443),Ambar);
        v.Marcar(d,TEXT("Lípidos"),V(4.34,-.41,3.31),Coral);
        v.Marcar(d,TEXT("Núcleo"),V(-4.62,1.17,.74),Lila);
        v.Localizar(a,d,mito*k,21.8-7.16*k,13.6-5.2*k,-76.-14.*k,7.);
        v.Dibujo(a,d,ovario?TEXT("Célula del cuerpo lúteo"):TEXT("Célula de Leydig"),TEXT("SÍNTESIS    /    ESTEROIDES"),1.16);
        v.Fuente=TEXT("Recreación   ·   Colesterol y O₂ representados por símbolos");
        return;
    }
    const bool dop=o==155||o==160;
    double grado=ovario?f:o==155?f:.0;
    v.TieneRegla=o==155||ovario;v.ValorRegla=grado;
    const double vuelta=ovario?.92*grado:.0;
    const double esp=ovario?1.12+.39*grado:1.15;
    const double flujoVenoso=ovario?1.-.95*grado:o==155?1.-1.85*AnimarEntre(.28,.81,grado):1.;
    auto vaso=[&](double s,int k){
        double a0=(k==0?.0:(k-1)*Tau/6.)+s*Tau*vuelta;
        const double r=k==0?(ovario?.81:.06):(ovario?.99:1.23+.24*C(11.*s+k));
        return V(-1.93+r*C(a0)+.22*S(s*12.),r*S(a0)+.24*C(s*7.),6.18-9.54*s);
    };
    const int max=ovario?4:7;
    for(int k=0;k<max;k++){
        const int i=k?1:0;
        auto rad=[&](double s){
            double medio=AnimarEntre(.1,.45,s)*(1.-AnimarEntre(.53,.89,s));
            return k==0?.463*(1.-.28*grado*medio):!ovario?.253+.27*grado:
                .31*(1.-.78*grado*medio+.34*AnimarEntre(.72,1.,s)*grado);
        };
        auto pos=[&](double x,double y){return vaso(y,k)+V(C(Tau*x),S(Tau*x),.0)*rad(y);};
        e.Capa=1;
        Parche(e,15,58,pos,[&](double x,double y){return i?0x526EAB:0xCA423B;},true);
        e.Capa=0;
        for(int j=0;j<(i?11:15);++j){
            const double recorrido=ovario?1.-.18*grado:1.;
            double r=v.Ajuste>=0.?v.Ajuste:v.U;
            double vel=i?flujoVenoso:recorrido;
            const double s=Fr((j+.43*k)/double(i?11:15)+(i?-1.:1.)*.32*(v.Ajuste>=0.?4.*r:v.Local)*vel);
            e.Hematie(vaso(s,k),rad(s)*.78,i?.34:.93,FRotator(.0,18.*j,81.));
        }
        if(o==151&&k>0){
            double s=Fr(t*.24+k*.48);
            V q=FMath::Lerp(vaso(s,k),vaso(s,0),.5+.46*C(t*2.45+6.*s));
            e.Bola(q,V(.076),0xFFD054);
        }
    }
    V organo=vaso(1.,0)+V(0.,.0,-1.49);
    e.Bola(organo,V(2.34,1.59,1.72)*esp,ovario?Color(0xC67575,0x953956,grado):0xC88571,FRotator(-11.,.0,4.),22);
    for(int j=0;j<12;j++){
        const double ang=Tau*j/12.;
        Curva(e,organo+V(0.,1.34,1.77),organo+V(1.31*C(ang),2.21,.18),organo+V(1.74*C(ang),2.04,1.21*S(ang)),organo+V(2.14*C(ang),.86,1.62*S(ang)),.038,0x9C473E,9,6);
    }
    if(dop){
        V trans(6.7,1.,4.23);e.Caja(trans,V(1.27,.95,.74),0x76899C);
        const V muestra=vaso(.56,1);
        for(int i=-4;i<=4;++i)e.Tubo({trans,muestra+V(.0,.19*i,.43*i)},.017,0x7CB4BA,5);
        v.Marcar(d,TEXT("Haz de ultrasonido"),trans,Celeste);
    }
    v.Marcar(d,ovario?TEXT("Vena del ovario"):TEXT("Plexo venoso"),vaso(.26,2),Lila);
    v.Marcar(d,TEXT("Arteria"),vaso(.65,0),Coral);
    v.Marcar(d,ovario?TEXT("Ovario"):TEXT("Testículo"),organo,Ambar);
    v.Localizar(a,d,V(dop?.24:-1.68,.0,-.58),19.6,15.08,-69.+14.*S(t*.18),9.7);
    v.Fuente=TEXT("Modelo regional   ·   Flujo y diámetro ilustrados");
    v.Dibujo(a,d,ovario?TEXT("Torsión de los vasos"):dop?TEXT("Evaluación del retorno"):TEXT("Intercambio de calor"),TEXT("GÓNADA    /    VASOS"),1.19);
    if(ovario)v.Registro(TEXT("Vía más vulnerable al inicio"),TEXT("Venosa"),TEXT("pared más distensible"),TEXT("La señal arterial puede persistir. Para valorar una torsión se integran los síntomas y el conjunto de la imagen."));
    else if(dop)v.Registro(TEXT("Sentido ilustrado en la vena"),flujoVenoso<-.05?TEXT("Retrógrado"):flujoVenoso>.05?TEXT("Hacia arriba"):TEXT("Muy lento"),TEXT("Doppler"),
       TEXT("La vena se dilata. Para interpretar el sentido, hay que ubicar la sonda y seguir el trayecto del vaso."));
}
}

