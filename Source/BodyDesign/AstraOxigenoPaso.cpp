#include "AstraOxigenoPaso.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"

namespace AstraHistologiaO2 {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;

// Corte longitudinal que conserva los dos márgenes de la pared, la luz,
// el tejido adyacente y la trayectoria de los elementos que transportan O2.
void Perfusion(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;
    const bool comp=o==63;
    const bool malla=o==69;
    const bool luz=o==173;
    const bool estrecho=o==68||o==69||o==171||o==104;
    const bool intercambio=o==66||o==170||o==175;
    double f=v.Ajuste>=.0?v.Ajuste:v.U;
    const double lat=comp&&v.Ajuste>=0.?v.Ajuste:Fr(v.T*.317);
    const double aplastar=comp?(AnimarEntre(.19,.35,lat)*(1.-AnimarEntre(.5,.65,lat))):0.;
    double grado=estrecho?(malla?.86-.73*AnimarEntre(.125,.68,f):.34+.59*AnimarEntre(.17,.78,f)):.0;
    double ex=o==66?(v.Ajuste>=.0?.20+.78*f:.7):.45;
    auto local=[&](double x){return 1.-grado*FMath::Exp(-FMath::Square(x*.337));};
    auto radio=[&](double x){return (1.-.43*aplastar)*(2.4+.08*C(.65*x-3.42*v.T))*local(x);};
    auto centro=[&](double x){return V(x,.26*S(.34*x),.31*C(x*.35)+(intercambio||luz?2.35:.0));};
    auto corte=[&](double x,double q,double dr){
        double ang=Tau*(.374+.747*q);
        const double r=radio(x)+dr;
        return centro(x)+V(0.,r*C(ang),r*S(ang));
    };
    auto capa=[&](double u,double w){return corte(22.*(u-.5),w,0.);};
    Parche(e,80,40,capa,[&](double u,double w){
        double x=22.*(u-.5);
        return Color(Color(0x792638,0xE78265,.47+.15*C(11.*w-95.*u)+.19*S(19.*u+2.*w)),
                     0xE6AD60,(1.-local(x))*1.28);
    },true);
    for(int k:{0,1}){
        for(int j=0;j<3;++j){
            TArray<V> margen;
            for(int i=0;i<=60;i++){
                const double x=22.*(i/60.-.5);
                V p=corte(x,k,.13+.21*j+(j?2.1*(1.-local(x)):0.));
                margen.Add(p);
            }
            e.Tubo(margen,j==2?.162:.123,j==0?0xE59376:j==1?0xB85649:0x9F423C,12);
        }
        for(int i=0;i<15;i++){
            double x=(i-7)*1.46;
            auto p=corte(x,k,-.06);
            auto rot=FRotator(FMath::RadiansToDegrees(FMath::Atan2((corte(x+.12,k,.0)-p).Z,.13)),0.,0.);
            e.Bola(p,V(.63,.20,.107),0xB87173,rot,10);
        }
    }
    // El grado de estrechamiento modula el paso por el tejido.
    // No se infiere la velocidad real de sangre a partir de la forma del atlas.
    double t=v.T;
    if(comp)t=.223*v.T+.061*S(Tau*lat);
    else if(estrecho)t=.040*v.T+.112*v.Local*(1.-.53*grado);
    else t=.094*v.T;
    const int n=intercambio?10:28;
    for(int j=0;j<n;j++){
        double w=Fr(t+j/double(n)),x=21.*(w-.5);
        double h=radio(x),sg=(j%3-1.);
        V p=centro(x)+V(.0,.54*h*S(18.2*j),sg*.48*h);
        e.Hematie(p,FMath::Min(h*.56,intercambio?1.07:.596),
            intercambio?.986-ex*AnimarEntre(.12,.91,w):.975,
            FRotator(9.+20.*C(j+w*Tau),27.*S(7.*w+j),13.+11.*S(x+j)));
    }
    if(malla){
        const double alto=AnimarEntre(.0,.34,f);
        for(int j=0;j<9;j++)for(int sentido:{-1,1}){
            TArray<V> zig;
            for(int i=0;i<=38;i++){
                double x=i/38.,angulo=Fr((j+.37)/9.+sentido*(x*.73+.019*C(x*42.)));
                if(angulo<.151||angulo>.849){
                    if(zig.Num()>1)e.Tubo(zig,.037,0xCED5DA,7);
                    zig.Reset();continue;
                }
                double s=8.6*(x-.5);
                zig.Add(corte(s,(angulo-.151)/.698,-.13-(1.-alto)*.39*radio(s)));
            }
            if(zig.Num()>1)e.Tubo(zig,.037,0xCDD7CF,7);
        }
        v.Marcar(d,TEXT("Malla de soporte"),corte(.0,.84,-.16),Celeste);
    }else if(estrecho){
        v.Marcar(d,TEXT("Luz estrecha"),centro(.0),Ambar);
    }
    if(intercambio||comp||luz){
        for(int i=0;i<(comp?2:1);i++){
            const double signo=i?1.:-1.;
            const double z=comp?signo*(4.63-1.19*aplastar):-3.34;
            for(int j=0;j<7;j++){
                const double ang=Tau*(j/16.+.17);
                double y=.61+1.46*S(ang),zz=z+1.42*C(ang);
                TArray<V> banda;
                for(int k=0;k<=55;++k){
                    double x=21.8*(k/55.-.5);
                    banda.Add(V(x,y+.13*C(.39*x),zz+.15*S(.62*x)));
                }
                e.Tubo(banda,.313,j%2?0xAC5547:0xA2484A,8);
            }
            for(int k=-14;k<=14;k++){
                double x=.74*k+.09*S(v.T*4.+k);
                TArray<V> linea;
                for(int j=0;j<7;j++){
                    double ang=Tau*(j/16.+.17);
                    linea.Add(V(x,.922+1.46*S(ang)+.13*C(.39*x),z+1.46*C(ang)+.15*S(.62*x)));
                }
                e.Tubo(linea,.053,0xD38D65,5);
            }
        }
        v.Marcar(d,comp?TEXT("Miocardio"):TEXT("Fibra muscular"),V(-5.66,2.15,comp?4.36:-3.41),Coral);
        if(intercambio){
            for(int k=0;k<int(44.*ex);++k){
                double x=-8.+.41*k;double s=Fr(.278*v.T+.655*k);
                V q=centro(x)+V(.31*S(k+6.*s),1.35+.15*C(13.*s),-.14-4.79*s+.18*S(k+8.*s));
                Gas(e,q,.104,true,v.T+k);
            }
            v.Marcar(d,TEXT("O₂ liberado"),V(-2.5,1.27,-.76),Celeste);
            v.Marcar(d,TEXT("Retorno"),centro(8.),Lila);
        }
        if(luz){
            V A1(-6.,2.,6.04),A2(5.,2.,6.04);
            for(int j=0;j<2;j++)e.Caja(j?A2:A1,V(1.05,.93,.45),0x8AA3B4);
            for(int j=0;j<9;j++){
                TArray<V> paso;
                for(int k=0;k<16;k++){
                    double q=k/15.;
                    V p=FMath::Lerp(A1,A2,q);
                    p.Y+=.3+.38*S(23.*j+12.*k);
                    p.X+=.5*C(17.*k+11.*j);
                    p.Z-=(4.+.76*j)*S(UE_DOUBLE_PI*q)+.35*S(3.*k+j);
                    paso.Add(p);
                }
                e.Tubo(paso,.017,0xE7A679,5);
                e.Bola(paso[int(15.99*Fr(v.T*.82+j*.23))],V(.082),0xF4E6A1);
            }
            v.Marcar(d,TEXT("Fuente"),A1,Ambar);v.Marcar(d,TEXT("Detector"),A2,Celeste);
        }
    }
    if(!luz)v.Marcar(d,estrecho?TEXT("Entrada de sangre"):TEXT("Eritrocitos"),centro(-7.),Coral);
    v.Localizar(a,d,V::ZeroVector,23.,comp||luz?14.6:12.9,-83.+5.7*S(.23*v.T),luz?2.:12.);
    v.Fuente=TEXT("Corte recreado   ·   Tamaños y velocidad ilustrativos");
    v.Dibujo(a,d,comp?TEXT("Compresión de los vasos"):malla?TEXT("Apertura de la arteria"):estrecho?TEXT("Obstrucción al flujo"):luz?TEXT("Luz cercana al infrarrojo"):TEXT("De la sangre a la fibra"),
        estrecho?TEXT("ARTERIA    /    CORTE"):luz?TEXT("ÓPTICA    /    ESQUEMA"):TEXT("MICROCIRCULACIÓN"),1.14);
    if(comp){
        v.TieneRegla=true;v.ValorRegla=lat;
        v.Registro(TEXT("Fase ilustrada"),aplastar>.38?TEXT("Sístole"):TEXT("Diástole"),TEXT("ventrículo izquierdo"),TEXT("Cuando se relaja el miocardio disminuye la presión sobre los pequeños vasos de la pared."));
    }
    if(estrecho){
        v.ValorRegla=f;v.TieneRegla=true;
        v.Registro(malla?TEXT("Soporte mecánico"):TEXT("Luz en el punto estrecho"),Num(100.*(1.-grado))+TEXT(" %"),TEXT("del diámetro ilustrado"),
            malla?TEXT("Se ensancha la luz. El efecto sobre las plaquetas corresponde a una intervención farmacológica distinta."):
            TEXT("Arriba se sigue el trayecto de la sangre a través de una estrechez. La escala de diámetro corresponde al dibujo."));
    }
    if(o==66){
        v.TieneRegla=true;v.ValorRegla=v.Ajuste>=0.?v.Ajuste:.50/.78;
        v.Registro(TEXT("Extracción fraccional de O₂"),Num(ex*100.,1)+TEXT(" %"),TEXT("del aporte"),
            TEXT("Entran 20 mL/dL y vuelven ")+Num(20.*(1.-ex),1)+TEXT(" mL/dL. Se extraen ")+Num(20.*ex,1)+TEXT(" de los 20 mL por decilitro."));
    }
}
}

