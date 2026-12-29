#include "AstraOxigenoPaso.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"

namespace AstraHistologiaO2 {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;
static void Tejer(E& e,V a,V b,double r,double giro,double fase){
    V eje=(b-a).GetSafeNormal(),u=(eje^V(0.,1.,.0)).GetSafeNormal(),v=eje^u;
    for(int j=0;j<3;j++){
        TArray<V> paso;
        for(int k=0;k<83;++k){
            double f=k/82.,q=Tau*(j/3.+3.56*f+giro);
            V p=FMath::Lerp(a,b,f)+(C(q)*u+S(q)*v)*r;
            paso.Add(p);
            if(k%5==0&&fase>f)e.Bola(p+u*.041,V(r*.91),j==0?0xDD8353:0xF1C68D,FRotator::ZeroRotator,7);
        }
        e.Tubo(paso,r*.83,j==0?0xDCA461:j==1?0xC37D5D:0xAD6767,7);
    }
}
void Colageno(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;const double t=v.T,f=v.Ajuste>=.0?v.Ajuste:v.U;
    const bool callo=o==166||o==167;
    if(o==164||o==165){
        for(int h=-4;h<=3;h++){
            const double s=.81*h;
            Tejer(e,V(-10.,-1.43,s-2.7),V(10.,-1.67,s-.75),.188,.12*h,.0);
        }
        if(o==164){
            for(int j=0;j<7;++j){
                const double x=(j-3)*2.46;
                e.Bola(V(x,.0,2.34+.42*C(j*2.)),V(1.41,1.36,2.24),Color(0x814D64,0xCC8C7A,Variar(j)),FRotator(18.*C(j),3.,.0),16);
                e.Bola(V(x,1.064,2.51+.51*C(j*2.)),V(.83,.44,1.32),0x68365C,FRotator(16.*C(j),.0,.0),15);
                for(int k=0;k<5;++k){
                    double fase=Fr(k*.34+t*.25);
                    e.Bola(V(x+.62*C(k),.98+.35*S(j),1.06-2.56*fase),V(.179,.168,.292),0xEBC981);
                }
            }
            for(int j=0;j<int(88.*AnimarEntre(.12,.77,f));j++){
                double x=(18.*Variar(j*.615)-9.),z=-4.8+2.47*Variar(j*.322);
                e.Caja(V(x,-.13+.2*S(j*7.88),z),V(.28,.16,.068),0xE5CEAB);
            }
            v.Marcar(d,TEXT("Osteoblasto"),V(-5.,1.,3.03),Lila);
            v.Marcar(d,TEXT("Matriz"),V(-1.,.01,-1.12),Ambar);
            v.Marcar(d,TEXT("Cristales"),V(2.83,.01,-3.66),Celeste);
            v.Localizar(a,d,V::ZeroVector,23.,13.48,-78.+6.*S(.29*t),8.);
            v.Dibujo(a,d,TEXT("Formación de matriz ósea"),TEXT("HUESO    /    CÉLULAS"),1.063);
        }else{
            Tejer(e,V(-8.22,.71,.83),V(8.17,.62,1.06),.64,.081*t,f);
            v.Marcar(d,TEXT("Triple hélice"),V(.0,1.17,1.91),Ambar);
            v.Localizar(a,d,V(.0,.0,1.04),19.8,11.2,-84.,8.);
            v.Dibujo(a,d,TEXT("Tres cadenas de colágeno"),TEXT("MATRIZ   /   ESQUEMA"),1.12);
        }
        v.Fuente=TEXT("Recreación   ·   Escalas y velocidad ilustrativas");return;
    }
    auto cilindro=[](double u,double x,double h){
        double ang=Tau*(u*.778+.366);
        double r=4.31+.14*C(x*.64)+.12*C(ang*8.+x*.413)+h;
        return V(x,C(ang)*r,S(ang)*r);
    };
    double restauro=callo?AnimarEntre(.16,.84,f):0.;
    for(int lado:{-1,1}){
        auto px=[&](double u,double j,double h){
            double irregular=.416*S(13.44*u)+.312*S(29.*u)+.18*C(u*43.);
            double x=callo?lado*Mezcla(1.1,10.,j)+(1.-j)*irregular:lado*10.*j;
            return cilindro(u,x,h);
        };
        for(int k=0;k<2;k++){
            Parche(e,70,31,[&](double u,double q){return px(u,q,-k*1.39);},
               [&](double u,double q){return Color(0xB08468,0xFCE2B5,.59+.15*C(76.*u-q)+.13*S(17.*q));},bool(k==(lado>0)));
        }
        for(int k:{0,1}){
            Parche(e,38,10,[&](double x,double j){return px(k,x,-j*1.38);},
                [](double x,double j){return Color(0xF1D49E,0x936352,j+.125*C(x*31.));},bool(k==(lado>0)));
        }
        if(callo){
            Parche(e,54,6,[&](double u,double j){return px(u,.0,-1.39*j);},
                [](double x,double j){return Color(0xF1D49E,0x936352,j+.125*C(x*31.));},lado<0);
        }
    }
    if(callo){
        for(int j=0;j<16;j++){
            const double a0=j*.39;
            const double z=3.96*C(a0);
            V r0(-3.,3.*S(a0),z),r1(3.,3.*S(a0),z);
            if(restauro>.001)Curva(e,r0,r0+V(2.36,.83,z*.26),r1+V(-1.76,.44,z*.21),r1,.61*restauro,0xF2D49F);
            V p(0.,.63,z*.77);
            Curva(e,V(-4.,.0,.0),V(-3.,1.,z),p+V(-1.34,.13,.0),p,.043+.04*restauro,0xCC4940);
        }
        v.Marcar(d,TEXT("Cortical"),cilindro(.45,-6.,.0),Ambar);
        v.Marcar(d,restauro>.7?TEXT("Puente mineral"):TEXT("Separación"),V(.0,.5,4.12),Menta);
        v.Registro(o==167?TEXT("Qué se sigue en la radiografía"):TEXT("Formación de tejido nuevo"),TEXT("Continuidad"),TEXT("de la cortical"),
            TEXT("Un puente de tejido mineralizado puede unir los fragmentos. Para evaluar el riego se necesitaría otra medición."));
        v.TieneRegla=true;v.ValorRegla=f;
    }else{
        Curva(e,V(-7.6,.64,5.61),V(-4.28,1.3,4.6),V(-2.24,1.54,1.1),V(1.7,.47,-.16),.276,0xCB4939);
        for(int i=0;i<15;++i){
            double u=Fr(t*.214+i/15.);
            V q=Bezier(V(-7.6,.64,5.61),V(-4.28,1.3,4.6),V(-2.24,1.54,1.1),V(1.7,.47,-.16),u);
            e.Bola(q,V(.293),0xE57156,FRotator::ZeroRotator,8);
        }
        v.Marcar(d,TEXT("Entrada oblicua"),V(-4.4,1.3,4.11),Coral);
        v.Marcar(d,TEXT("Cavidad medular"),V(5.,.0,.0),Ambar);
    }
    v.Localizar(a,d,V::ZeroVector,23.5,14.6,-81.+8.*S(.22*t),8.4);
    v.Fuente=TEXT("Sección esquemática   ·   Sin radiografía de paciente");
    v.Dibujo(a,d,callo?TEXT("Reparación de la diáfisis"):TEXT("Conducto nutricio"),TEXT("FÉMUR   /   CORTE"),1.06);
}
}

