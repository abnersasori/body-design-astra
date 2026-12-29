#include "AstraOxigenoPaso.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"

namespace AstraHistologiaO2 {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;

static void Flexible(E& e,V p,double libertad,uint32 tono,double ampl=1.){
    // Una superficie cerrada con perfil bicóncavo. La forma dibujada exagera el
    // cambio de curvatura al pasar por la hendidura. No infiere elasticidad.
    auto pos=[&](double s,double t){
        double q=Tau*s,f=UE_DOUBLE_PI*t,r=S(f);
        const double altura=C(f)*(.283+.879*r*r-.251*r*r*r*r);
        const V punto(1.47*C(q)*r*(1.+1.02*libertad),1.15*altura,r*S(q)*1.47*(1.-.71*libertad));
        return p+ampl*V(punto.X,.63*punto.Y-.79*punto.Z,.79*punto.Y+.63*punto.Z);
    };
    Parche(e,28,16,pos,[&](double s,double t){return Color(0x692032,tono,.61+.24*S(UE_DOUBLE_PI*t)+.12*C(3.*s));},true);
}
void Pulpa(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;double f=v.Ajuste>=.0?v.Ajuste:v.U;
    const double t=v.T;
    if(o==118){
        for(int j=0;j<21;++j){
            double x=(j%7-3)*3.,z=(j/7-1)*3.23;
            V p(x+.33*S(3.21*j),-1.+.56*C(j*1.91),z+.279*C(2.61*j));
            if(j==10)continue;
            e.Hematie(p,1.21,.69,FRotator(.0,30.*C(5.*j),77.+15.*C(j+t*.9)));
        }
        V p(.0,2.33,.13);
        e.Hematie(p,1.57,.79,FRotator(.0,.0,86.));
        V punto=p+V(.77,.57,.59);
        e.Bola(punto,V(.231,.153,.217),0x70387B,FRotator::ZeroRotator,13);
        v.Marcar(d,TEXT("Resto nuclear"),punto,Lila);
        v.Marcar(d,TEXT("Glóbulo rojo"),p+V(-1.,.0,-.46),Coral);
        double k=AnimarEntre(.21,.78,f);
        v.Localizar(a,d,FMath::Lerp(V::ZeroVector,p,k),23.-14.*k,13.-7.*k,-87.+3.*C(v.T*.26),17.-16.*k);
        v.Fuente=TEXT("Frotis ilustrado    ·    Escala relativa");
        v.Dibujo(a,d,TEXT("Cuerpo de Howell-Jolly"),TEXT("BAZO    /    SANGRE"),1.19);
        return;
    }
    if(o==115){
        for(int k:{-1,1})for(int i=0;i<7;i++){
            double z=k*(1.03+.796*i);
            V base(.12*S(k+i),-.06,z);
            e.Bola(base,V(.75,3.17,.46),Color(0x89393D,0xE9907C,i/8.),FRotator(.0,.0,1.66*C(i)),15);
            e.Bola(base+V(.0,2.26,.0),V(.496,1.04,.25),0x6F395F,FRotator::ZeroRotator,10);
            for(int j=0;j<4;j++)e.Tubo({base+V(.69,1.6*j-2.42,-.33),base+V(.63,1.61*j-2.48,.39)},.027,0xE4A578,5);
        }
        double x=-7.8+15.6*AnimarEntre(.05,.76,f);
        Flexible(e,V(x,.0,.0),1.-AnimarEntre(.24,3.69,FMath::Abs(x)),0xE54033);
        for(int i=0;i<4;++i){
            double z=2.78*(i%2?1.:-1.)+.28*S(t+i);
            e.Hematie(V(-5.07+C(t*.44+i)*1.76,1.67*S(t*.36+i),z),1.12,.68,FRotator(47.*i+7.,11.*t,56.));
        }
        V fijo(-2.12-.47*(1.-AnimarEntre(.21,.51,f)),.33,-2.11);
        e.Bola(fijo,V(1.21,1.08,1.04),0x962A37,FRotator::ZeroRotator,22);
        for(int j=0;j<12;++j)e.Bola(fijo+V(.91*S(3.85*j),.83*C(4.51*j),.54*S(j)),V(.263),0x87303E);
        v.Marcar(d,TEXT("Hendidura"),V(.0,2.18,.39),Ambar);
        v.Marcar(d,TEXT("Menos flexible"),fijo,Coral);
        v.Marcar(d,TEXT("Sinusoide"),V(6.31,.02,-2.06),Celeste);
        v.Localizar(a,d,V(.0,.0,.0),21.-2.1*S(UE_DOUBLE_PI*f),13.3,-83.+9.*C(t*.211),14.);
        v.Fuente=TEXT("Pulpa roja    ·    Deformación ilustrativa");
        v.Dibujo(a,d,TEXT("La prueba de flexibilidad"),TEXT("BAZO    /    SINUSOIDE"),1.04);
        v.TieneRegla=true;v.ValorRegla=f;v.TipoPlano=TEXT("paso");
    }else{
        const double h=AnimarEntre(.12,.81,f);
        V cel(-3.,.0,.0),disco=FMath::Lerp(V(5.,.0,2.1),V(.27,.21,.0),h);
        auto punto=[&](double u,double z){
            double ang=Tau*u,beta=UE_DOUBLE_PI*z,r=1.+.038*S(ang*7.+beta*9.+t*.46)+.062*C(11.*beta-6.11*ang);
            return cel+V(5.66*r*S(beta)*C(ang),3.8*r*S(beta)*S(ang),4.84*r*C(beta));
        };
        Parche(e,63,34,punto,[](double u,double z){return Color(0x844964,0xCC7D79,.5+.27*S(33.*u+13.*z));},true);
        e.Bola(cel+V(-.66,2.42,.0),V(2.03,1.77,2.63),0x634075,FRotator(-16.,.0,.0),16);
        for(int i=0;i<43;i++){
            const double x=Tau*i/43.;
            V p=cel+V(3.9*C(x),2.68+.54*S(i*2.7),3.11*S(x));
            e.Bola(p,V(.332+.113*C(i),.24,.228),i%3?0xF6B363:0x996495);
        }
        for(int j:{-1,1}){
            const double s=FMath::Clamp(h*1.18,0.,1.);
            auto c=cel+V(3.4,1.92,2.61*j);
            auto fin=disco+V(1.32,1.05,j*(1.95-1.77*s));
            Curva(e,c,c+V(3.6,1.53,j*.53),FMath::Lerp(c,fin,.71)+V(.69,.0,j*2.43),FMath::Lerp(c,fin,s),.54,0xCF7A67,21,13);
        }
        Flexible(e,disco+V(.0,2.4,.0),.15,0xE34734,1.-.49*h);
        v.Marcar(d,TEXT("Macrófago"),cel+V(-1.,3.05,1.62),Lila);
        v.Marcar(d,TEXT("Eritrocito"),disco+V(.0,2.4,.0),Coral);
        v.Localizar(a,d,V(-1.1,.0,.0),20.,13.46,-76.-8.*S(t*.24),6.44);
        v.Fuente=TEXT("Recreación    ·    Tiempo acelerado");
        v.Dibujo(a,d,TEXT("Reciclaje del hemo"),TEXT("BAZO    /    MACRÓFAGO"),1.1);
    }
}
}

