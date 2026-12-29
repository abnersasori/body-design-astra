#include "AstraOxigenoPaso.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"

namespace AstraHistologiaO2 {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;

static void Disco(E& e,V centro,V eje,double radio,double grueso,uint32 col){
    V u=eje.GetSafeNormal();
    e.Tubo({centro-u*grueso*.5,centro+u*grueso*.5},radio,col,15);
}

void Coroides(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;
    const double q=v.Ajuste>=.0?v.Ajuste:v.U;
    double luz=o==79?.0:AnimarEntre(.12,.62,q);
    auto curvar=[](V r){return r+V(.0,.0,.013*(r.X*r.X+r.Y*r.Y));};
    auto punto=[&](double u,double k){return curvar(V(19.*(u-.5),6.*(k-.5),-5.22));};
    Parche(e,58,21,punto,[](double u,double k){return Color(0x66202A,0xCB5A46,.5+.25*S(42.*u+k*23.));});
    for(int j=-1;j<=1;j++){
        TArray<V> vaso;
        for(int i=0;i<42;i++)vaso.Add(curvar(V(18.*(i/41.-.5),2.*j+.3*S(i*.3+j),-4.92)));
        e.Capa=1;e.Tubo(vaso,.64,0xA53A43,12);e.Capa=0;
        for(int i=0;i<14;i++){
            double t=Fr(i/14.+.085*v.T+.14*j);
            e.Hematie(curvar(V(18.*(t-.5),j*2.+.3*S(12.*t+j),-4.92)),.525,.97-.25*t,FRotator(18.,13.+68.*j,28.*S(v.T+i)));
        }
    }
    for(int j=0;j<=3;++j){
        const int n=j==3?19:15;
        for(int i=0;i<n;i++){
            const double x=(i-.5*(n-1))*(j==3?.94:1.14),y=-2.64+1.41*j;
            const double z=.34*S(3.*j+1.14*i);
            const double tam=j==3?.94:1.07;
            auto r=[&](double h){return curvar(V(x,y,h+z));};
            const V arriba(.0,.0,1.);
            e.Bola(r(-3.78),V(.76,.92,.488)*tam,0x7D4334,FRotator(.0,.0,.0),11);
            e.Bola(r(-3.79)+V(.0,.54,.13),V(.34,.38,.17),0x4A2840);
            for(int l=0;l<11;l++){
                const double altura=-3.43+.184*l;
                Disco(e,r(altura),arriba,.332*tam,.151,l%2?0xB58666:0xC59B75);
            }
            e.Tubo({r(-1.53),r(-.61)},.095,0xE29C7B,7);
            e.Bola(r(-.35),V(.392,.438,.934)*tam,0x8EBFBC,FRotator::ZeroRotator,10);
            for(int h=0;h<4;++h){
                double ang=Tau*(h/4.+.11);
                auto mit=r(-.43)+V(.29*C(ang),.31*S(ang),.042*C(i+h));
                e.Bola(mit,V(.086,.115,.445),0xEA9D56,FRotator(3.*j,8.*i,.0),7);
            }
            e.Tubo({r(.23),r(3.76)},.132,0xCBBC99,7);
            e.Bola(r(1.89),V(.457,.51,.827)*tam,0xA584A6,FRotator::ZeroRotator,10);
            e.Bola(r(1.94)+V(.0,.228,.0),V(.317,.36,.613),0x624B85);
            e.Bola(r(3.66),V(.51,.5,.34),0x9DBABB,FRotator::ZeroRotator,9);
        }
    }
    const int via=FMath::RoundToInt(48.-24.*luz);
    for(int i=0;i<via;i++){
        const double t=Fr(v.T*.213+i*.119);
        Gas(e,curvar(V(7.98*S(5.31*i)+.15*S(10.*t+i),2.35+.15*S(i),-4.57+t*4.11)),.081,true,t*7.5+i);
    }
    if(o==81){
        const double x=-3.75;
        auto fin=curvar(V(x,2.61,4.1-8.52*AnimarEntre(.11,.81,q)));
        e.Tubo({V(-7.,3.29,6.2),fin+V(-.25,.1,.61)},.129,0xA0BDCC,11);
        e.Tubo({fin+V(-.25,.1,.61),fin},.044,0xE4E9F1,9);
        v.Marcar(d,TEXT("Microelectrodo"),fin,Ambar);
    }
    if(o!=79&&luz>.02){
        for(int i=0;i<9;++i){
            const double x=7.*S(i*9.31);
            const double u=Fr(v.T*.62+i*.22);
            e.Tubo({curvar(V(x,2.73,5.64-8.2*u)),curvar(V(x,2.73,6.14-8.2*u))},.033,0xFFDC74,6);
        }
    }
    v.Marcar(d,TEXT("Coroides"),punto(.71,.88),Coral);
    v.Marcar(d,TEXT("Segmento interno"),curvar(V(3.73,1.71,-.14)),Menta);
    v.Marcar(d,TEXT("Discos"),curvar(V(-1.84,1.61,-2.54)),Ambar);
    v.Localizar(a,d,V(.0,.0,.22),22.,13.7,-77.-6.*S(v.T*.37),9.);
    v.Fuente=o==81?TEXT("Retina de gato   ·   Recreación del método"):TEXT("Bastones y coroides   ·   Perfil ilustrado");
    v.Dibujo(a,d,TEXT("Recorrido por la retina externa"),TEXT("RETINA    /    BASTONES"),1.17);
    if(o==81){
        v.TieneRegla=true;v.ValorRegla=q;v.TipoPlano=TEXT("paso");
        v.Registro(TEXT("Retina externa con luz intensa"),TEXT("≈ ½"),TEXT("del consumo a oscuras"),TEXT("El electrodo midió presión de oxígeno a distintas profundidades. El consumo se estimó después, mediante un modelo."));
    }
}
void Vellosidad(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;
    double u=v.Ajuste>=0.?v.Ajuste:v.U;
    const double t=v.T;
    auto eje=[](double s,double angle,double r){
        return V((2.9-.83*s)*r*C(angle)+.45*S(s*5.),(2.1-.58*s)*r*S(angle),-5.75+10.31*s+.93*r*.12*C(angle*4.));
    };
    auto pared=[&](double x,double y){return eje(y,Tau*(.4+.7*x),1.);};
    Parche(e,34,32,pared,[](double x,double y){return Color(0xD78166,0xF3AC83,.46+.18*C(46.*x+8.*y));});
    for(int j=0;j<=13;j++)for(int i=0;i<15;i++){
        double s=j/13.;
        auto p=pared(i/14.,s);
        auto rad=p-eje(s,.0,.0);rad.Normalize();
        auto rt=rad.Rotation();
        const double r=.63-.13*s;
        e.Bola(p,V(.64,r,.512),Color(0xAC6055,0xDCA072,Variar(665.*i+j)),rt,9);
        e.Bola(p+rad*.34+V(.0,.17,-.093),V(.234,.239,.303),0x794567,rt,8);
        for(int h=-1;h<=1;++h){
            V ap=p+rad*.615+V(.0,.0,.131*h);
            e.Tubo({ap,ap+rad*.27},.049,0xE4B084,5);
        }
    }
    for(int j=0;j<10;++j){
        auto p=eje(1.,j*.628,.76);
        e.Bola(p+V(.0,.0,.27),V(.664,.651,.87),0xD78163,FRotator::ZeroRotator,12);
    }
    auto canal=[&](double s){
        const double h=s<=.5?s*2.:2.-2.*s;
        double z=-6.+10.8*h;
        return V((s<=.5?-1.:1.)*(1.27-.91*AnimarEntre(.79,1.,h))+.41*S(h*5.),.41+.062*S(h*6.),z);
    };
    for(int j=0;j<2;j++){
        TArray<V> vasos;
        for(int k=0;k<=49;k++)vasos.Add(canal(.5*j+k*.5/49.));
        e.Capa=1;e.Tubo(vasos,.45,j?0x52498D:0xBE3F3B,12);e.Capa=0;
    }
    for(int i=0;i<27;i++){
        double s=Fr(.118*t+i/27.);
        e.Hematie(canal(s),.393,.96-s*.43,FRotator(19.,13.*i,78.*S(t+i)));
    }
    for(int i=0;i<37;i++){
        const double h=Fr(i*.372)*.4+.054,r=Fr(t*.32+.543*i);
        auto p=FMath::Lerp(canal(h),canal(1.-h),r);p.Y+=.48+.15*S(t*.94+i);
        Gas(e,p,.081,true,t+i);
    }
    const double x=4.86;
    TArray<V> foco;
    for(int j=0;j<23;++j)foco.Add(V(x,1.1,-5.+10.*j/22.));
    e.Tubo(foco,.074,0x476474);
    for(int i:{0,1}){
        const double z=i?5.:-5.;e.Tubo({V(x-.34,1.1,z),V(x+.34,1.1,z)},.068,0x79ADBF);
    }
    v.Marcar(d,TEXT("Base"),foco[0],Celeste);
    v.Marcar(d,TEXT("Punta"),foco.Last(),Ambar);
    v.Marcar(d,TEXT("Ascenso"),canal(.12),Coral);v.Marcar(d,TEXT("Retorno"),canal(.74),Lila);
    v.Localizar(a,d,V(.43*S(u*3.),0.,u-.62),18.4,14.63,-91.+6.*C(.2*t),2.);
    v.Fuente=TEXT("Vellosidad intestinal   ·   Corte y dirección ilustrativos");
    v.Dibujo(a,d,TEXT("Dos corrientes muy próximas"),TEXT("ÍLEON    /    MUCOSA"),1.08);
}
}

