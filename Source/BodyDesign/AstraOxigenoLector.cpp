#include "AstraOxigenoPaso.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"

namespace AstraHistologiaO2 {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;
static void Manguito(E& e,V c,double fase,int j){
    const double fuerza=AnimarEntre(.04,.39,fase)*(1.-AnimarEntre(.41,.92,fase));
    const double paso=1.-AnimarEntre(.26,.76,fuerza);
    TArray<V> arteria;
    for(int k=-19;k<=19;++k){
        double x=k/2.09;
        arteria.Add(c+V(x,.16-.11*C(x),.12*S(x)));
    }
    for(int m=0;m<2;m++){
        auto sup=[&](double i,double z){
            const double a0=Tau*(i*.80+.35),h=.16*C(a0*7.);
            double x=18.*(z-.5);
            double r=(2.07-.64*m+.09*j+.09*h)-fuerza*.43*FMath::Exp(-FMath::Square(x*.28));
            return c+V(x,(r*1.25)*C(a0),r*S(a0));
        };
        Parche(e,33,38,sup,[&](double i,double z){return Color(0xB66D51,0xD8A682,.44+.17*C(22.*i+z)+.23*S(31.*z));},m==1);
    }
    e.Capa=1;e.Tubo(arteria,.654-.37*fuerza,0xDA5F3C,17);e.Capa=0;
    for(int i=0;i<17;i++){
        double s=Fr(i/17.+fase*(1.31-1.19*fuerza)),r=37.99*s;
        int k=FMath::FloorToInt(r);
        e.Hematie(FMath::Lerp(arteria[k],arteria[k+1],r-k),.4-.17*fuerza,.968,FRotator(47.*S(i),.0,54.*i));
    }
    auto manga=[&](double i,double z){
        const double a0=Tau*(i*.762+.377);
        double r=2.44+.14*j+.51*fuerza*S(UE_DOUBLE_PI*z);
        return c+V(5.*(z-.5),(r+.23)*C(a0),r*S(a0));
    };
    Parche(e,51,23,manga,[&](double i,double z){return Color(0x314F67,0x346E82,.4+.42*C(z*14.));});
    for(int k:{0,1}){
        TArray<V> aro;for(int i=0;i<33;i++)aro.Add(manga(i/32.,k));
        e.Tubo(aro,.049,0xB4CED4);
    }
    const V sonda=c+V(5.32,3.71,1.46);
    e.Caja(sonda,V(.86,.41,.634),0x5A7F92);
    for(int i=-2;i<=2;++i)e.Tubo({sonda,c+V(6.+.47*i,.0,.0)},.031,Color(Celeste,Ambar,paso),5);
}
void Lector(Viaje& v,A& a,D& d,int o){
    auto& e=a.E;
    if(o==172){
        const double tob=v.Ajuste>=0.?60.+100.*v.Ajuste:90.;
        double f=Fr(.093*v.T);
        Manguito(e,V(.0,.0,3.56),f,0);Manguito(e,V(.0,.0,-3.58),f*.93,1);
        v.Marcar(d,TEXT("Brazo  ·  120 mmHg"),V(-5.6,.47,3.44),Ambar);
        v.Marcar(d,TEXT("Tobillo  ·  ")+Num(tob)+TEXT(" mmHg"),V(-5.6,.47,-3.46),Menta);
        v.Marcar(d,TEXT("Sonda Doppler"),V(5.32,3.71,-2.11),Celeste);
        v.Localizar(a,d,V::ZeroVector,23.8,15.04,-91.+2.3*C(.21*v.T),6.8);
        v.Fuente=TEXT("Ejemplo de cálculo    ·    Manguitos y señales ilustrados");
        v.Dibujo(a,d,TEXT("Índice tobillo-brazo"),TEXT("PRESIONES    /    DOPPLER"),1.18);
        v.TieneRegla=true;v.ValorRegla=(tob-60.)/100.;
        v.Registro(TEXT("Relación entre presiones sistólicas"),Num(tob/120.,2),TEXT("sin unidades"),Num(tob)+TEXT(" mmHg en el tobillo divididos por 120 mmHg en el brazo. Se usa la presión de referencia adecuada en cada sitio."));
        return;
    }
    if(o==76||o==105){
        const bool cerebral=o==76;
        const double paso=v.Ajuste>=0.?v.Ajuste:v.U;
        const double f=AnimarEntre(.12,.63,paso);
        for(int rama=0;rama<2; ++rama){
            const double dir=rama?-1.:1.;
            V origen(-8.,.0,.0),bif(-3.41,.0,.0),fin(1.91,.0,dir*3.12);
            auto camino=[&](double x){
                return x<=.43?FMath::Lerp(origen,bif,x/.43):
                    Bezier(bif,bif+V(2.21,.0,.0),fin-V(2.,.0,.0),fin,(x-.43)/.57);
            };
            TArray<V> arr;
            for(int i=0;i<61;i++)arr.Add(camino(i/60.));
            e.Capa=1;e.Tubo(arr,.43,0xA14D46,12);e.Capa=0;
            double tope=rama?.678:.999;
            if(rama)e.Bola(camino(.708),V(.481,.452,.52),0xA4413C);
            for(int j=0;j<34;j++){
                double u=Fr(v.T*.213+j/34.)*f*tope;
                e.Bola(camino(u),V(.254),0xDFBE83,FRotator::ZeroRotator,7);
            }
            for(int i=0;i<29;i++){
                double w=Tau*i/29.;
                V p=fin+V(2.81+2.26*C(w)*Variar(i+6.),.72*S(i*4.73),1.75*S(w));
                e.Bola(p,V(.59,.812,.677),Color(0x693A4A,0xDD9471,rama?.25:.34+f*.62),FRotator(49.*C(2.*w),0.,.0),10);
                if(cerebral){
                    double via=rama?.12:.52;
                    e.Bola(p+V(via*C(v.T*6.+i),.72,via*S(4.*v.T+i)),V(.082),Celeste);
                }
            }
        }
        v.Marcar(d,TEXT("Contraste"),V(-5.11,.0,.0),Ambar);
        v.Marcar(d,TEXT("Interrupción"),V(-1.,.0,-1.3),Coral);
        v.Marcar(d,cerebral?TEXT("Difusión restringida"):TEXT("Menor realce"),V(4.81,.8,-3.17),Lila);
        v.Localizar(a,d,V(.0,.0,.0),21.,13.1,-84.+6.*S(v.T*.24),6.45);
        v.Fuente=TEXT("Comparación recreada   ·   Cada fila corresponde a un territorio");
        v.Dibujo(a,d,cerebral?TEXT("Vaso y movimiento del agua"):TEXT("Arteria y pared intestinal"),TEXT("ISQUEMIA    /    MODELO"),1.06);
        return;
    }
    // El sentido del Doppler se compara con la referencia de la sonda.
    const double p=v.Ajuste>=.0?v.Ajuste:v.U;
    const bool vuelve=o==126&&p>.56;
    V a0(-9.7,.0,-2.54),b0(1.,.0,-2.37);
    auto vaso=[&](double q){return Bezier(a0,V(-4.,.15,-1.14),V(-3.82,-.6,-3.1),b0,q);};
    for(int rama:{-1,1}){
        TArray<V> arco;
        for(int j=0;j<=48;j++)arco.Add(vaso(j/48.));
        V fin(9.79,.0,-.97+2.63*rama);
        for(int i=1;i<=21;i++)arco.Add(FMath::Lerp(b0,fin,i/21.));
        e.Capa=1;e.Tubo(arco,.782,0x9165AC,15);e.Capa=0;
        for(int j=0;j<19;j++){
            double s=68.98*Fr(j/19.+(vuelve?-1.:1.)*.167*v.T);
            int l=int(s);
            if(rama<0&&l<48)continue;
            e.Hematie(FMath::Lerp(arco[l],arco[l+1],s-l),.571,.71,FRotator(17.,37.*j,38.));
        }
    }
    const V sonda(-7.,.0,5.1),punto=vaso(.55);
    e.Caja(sonda,V(1.49,.79,.72),0x547B91);
    for(int k=-6;k<=6;k++){
        auto destino=punto+V(.82*k,.0,.0);
        e.Tubo({sonda,destino},.018,0x688CA1,6);
    }
    e.Capa=1;e.Bola(punto,V(1.84,1.14,1.08),vuelve?0xAF4641:0x337AC7);e.Capa=0;
    v.Marcar(d,TEXT("Sonda"),sonda,Celeste);
    v.Marcar(d,TEXT("Vena porta"),punto,Lila);
    v.Marcar(d,TEXT("Hacia el hígado"),V(7.73,.0,.82),Ambar);
    v.Localizar(a,d,V::ZeroVector,24.,13.8,-89.+3.2*S(.2*v.T),5.);
    v.Fuente=TEXT("Reconstrucción de la lectura    ·    Escala de color ilustrativa");
    v.Dibujo(a,d,TEXT("Sentido del flujo portal"),TEXT("HÍGADO    /    DOPPLER"),1.2);
    v.TieneRegla=true;v.ValorRegla=p;
    v.Registro(TEXT("Dirección ilustrada"),vuelve?TEXT("Hepatófuga"):TEXT("Hepatópeta"),vuelve?TEXT("sale del hígado"):TEXT("hacia el hígado"),
      TEXT("El sentido anatómico se deduce al localizar el vaso y comparar el color con la escala y la orientación de la sonda."));
}
}

