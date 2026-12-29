#include "AstraEpitelioPiezas.h"

namespace AstraParedAlveolar {
static void Polirribosoma(E& e,V pt,double factor,double t,bool primerPlano){
    const int n=primerPlano?24:13;
    e.Bola(pt+V(-.14,.0,.44)*factor,V(1.26,.9,.76)*factor,0x7D5B99,FRotator(-5.,3.,-2.),n);
    e.Bola(pt+V(.0,.0,-.72)*factor,V(1.69,1.31,.94)*factor,0x4C8085,FRotator(3.,7.,14.),n);
    for(int j=0;j<(primerPlano?34:9);j++){
        double a=j*2.41,z=.5*C(4.71*j),r=FMath::Sqrt(1.-z*z);
        bool alto=j%2==0;
        V cerca=V((alto?1.14:1.48)*r*C(a),(.89+.21*(!alto))*S(a)*r,z+(alto?.58:-.73));
        double tam=.26+.34*Variar(j*17.+4.);
        e.Bola(pt+cerca*factor,V(tam,tam*.88,tam*.91)*factor,alto?Color(0x796387,0xCE9DA6,Variar(j)):Color(0x42727D,0x78BCC1,Variar(j)),
          FRotator(33.*C(j),51.*j,11.*S(.25*j+t*.26)),11);
    }
}
// Cadenas de color sin secuencia codificada. El dibujo enseña lectura en tripletes.
static V CentroMensaje(double x,double t){
    return V(x,1.88+.35*C(1.31*x+t),2.21+.28*S(.72*x+t)+.18*C(1.61*x-.7*t));
}
static void Traduccion(Tour& v,A& a,D& d,int m,double avance){
    E& e=a.E;
    double t=avance*8.;
    auto membrana=[](double x,double y){return -.53+.19*C(.82*x+.13*y)+.13*S(.65*y);};
    // En un corte del núcleo se distingue el poro de salida en la envoltura.
    V nuc(-10.61,.0,1.19);
    e.Bola(nuc,V(4.76,3.42,4.63),0x86577F,FRotator::ZeroRotator,47);
    for(int j=0;j<18;j++){
        double c=Tau*j/18.;
        e.Bola(nuc+V(3.83*C(c),1.83+.52*S(c),3.59*S(c)),V(.61,.48,.43),0xAF7598,FRotator(7.*j,5.,22.),17);
    }
    V poro=CentroMensaje(-6.24,.0);
    for(int j=0;j<8;j++){
        double ang=Tau*j/8.;
        e.Bola(poro+V(-.23*C(ang),.61*C(ang),.67*S(ang)),V(.31,.41,.33),0xD5A483,FRotator(13.*j,4.,7.),13);
    }
    const V sitio(.0,1.47,membrana(.0,1.47));
    for(int nivel=0;nivel<2;++nivel){
        // Dos hojas del retículo, unidas en los extremos del dibujo.
        for(int k=0;k<2;k++){
            auto hoja=[&](double u,double w){
                double x=-5.58+15.39*u,y=(w-.5)*4.17-.11;
                double esp=(nivel?1.1:2.98)*AnimarEntre(.0,.09,u)*(1.-AnimarEntre(.88,1.,u));
                return V(x,y,membrana(x,y)-4.16*nivel-k*esp);
            };
            Parche(e,72,23,hoja,[&](double u,double w){
                return Color(0x873C51,0xE89673,.48+.23*S(u*8.+w)+.14*C(u*55.+w*5.));},k!=0);
            TArray<V> borde;
            for(int j=0;j<=58;j++)borde.Add(hoja(j/58.,1.));
            e.Tubo(borde,.084,0xF6AC75,8);
            if(nivel==0&&k==0){
                for(int j=0;j<17;j++){
                    const V q=hoja((j+.5)/17.,.11+.42*Variar(12.+j*5.));
                    if(FMath::Abs(q.X)<1.57)continue;
                    Polirribosoma(e,q+V(0,0,.412),.233,t,false);
                }
            }
        }
    }
    const V rib(.0,1.13,2.18);
    Polirribosoma(e,rib,1.,t,true);
    TArray<V> mensaje;
    double fin=m==8?Mezcla(-5.89,7.91,AnimarEntre(.01,.83,avance)):7.91;
    for(int j=0;j<=120;j++){
        double x=-6.32+(fin+6.32)*j/120.;
        mensaje.Add(CentroMensaje(x,t*.314));
    }
    e.Tubo(mensaje,.086,0xFDCD67,9);
    for(int j=0;j<74;j++){
        double x=-6.22+.206*j+.20*Fr(t*.91);
        if(x>fin)break;
        V q=CentroMensaje(x,t*.314)+V(.0,.085,.108);
        e.Bola(q,V(.075,.083,.126),((j/3)%2)?0xF9AA72:0xFDDD88,FRotator::ZeroRotator,8);
    }
    if(m>=9){
        for(int j=0;j<2;j++){
            const double u=Fr(t*.42+.5*j);
            V q=V(-1.43+3.4*u,2.41,2.64+1.22*FMath::Square(u*2.-1.));
            TArray<V> adaptador;
            const uint32 color=j?0x75CAAE:0x94B5E2;
            for(int k=0;k<=34;k++){
                const double w=k/34.;
                adaptador.Add(q+V(.11*S(22.*w)+.53*AnimarEntre(.59,.86,w),.18*C(22.*w),w*1.06));
            }
            e.Tubo(adaptador,.079,color,7);
            if(u<.56)Ion(e,adaptador.Last(),0xEC9860,.167);
        }
    }
    if(m>=10){
        for(int j=0;j<9;j++){
            const double ang=Tau*j/9.;
            V c=sitio+V(.51*C(ang),.81+.39*S(ang),.0);
            e.Bola(c,V(.306,.35,.62),j%2?0x7DC0A8:0x579896,FRotator(C(ang)*18.,.0,0.),14);
        }
        for(int j=0;j<44;j++){
            const double x=-4.67+j*.299;
            if(FMath::Abs(x)<.72)continue;
            for(double lado:{-1.,1.})Lipido(e,V(x,2.24,membrana(x,2.24)+.29*lado),V(0,0,-lado),.116,0xF2AD77);
        }
    }
    if(m>=9){
        const double n= m==9?.21+.14*avance:m==10?.36+.64*avance:1.;
        TArray<V> cadena;
        for(int j=0;j<=75;j++){
            double g=j/75.;
            if(g>n)break;
            V tr;
            if(g<.37)tr=V(.176*C(49.*g),2.59+.118*S(49.*g),1.03-5.42*g);
            else{
                double l=(g-.37)/.63;
                double r=.78*(.93+.16*C(38.*l));
                tr=V(2.49*l+r*S(l*13.9),2.65+.67*C(l*15.7),-1.11-1.08*S(l*9.7)*S(l*2.6)-.11*l);
            }
            if(m==11){
                V ret=V(2.49+.175*C(g*54.),2.77+.17*S(g*54.),-1.37+2.29*(g-.77)/.23);
                tr=FMath::Lerp(tr,ret,AnimarEntre(.72,.86,g)*AnimarEntre(.06,.68,avance));
            }
            tr+=Ruido(t,j,.014);
            if(cadena.Num()&&(tr-cadena.Last()).Size()<.008)continue;
            cadena.Add(tr);
            if(j%2==0)Ion(e,tr,g<.37||g>.83?0x76EBCC:0x6EB6E2,.119);
        }
        e.Tubo(cadena,.075,0x69B3BF,7);
        if(cadena.Num())v.Marcar(d,TEXT("Cadena"),cadena.Last(),Menta);
    }
    if(m==8){
        v.Marcar(d,TEXT("Núcleo"),nuc+V(.1,2.19,.0),Lila);
        v.Marcar(d,TEXT("Poro nuclear"),poro,Ambar);
    }
    if(m<=10)v.Marcar(d,TEXT("ARN mensajero"),CentroMensaje(FMath::Min(fin,-1.91),t*.314),Ambar);
    if(m==9)v.Marcar(d,TEXT("ARN de transferencia"),V(.44,2.31,3.45),Celeste);
    if(m==10)v.Marcar(d,TEXT("Translocón"),sitio+V(0.,1.,.0),Menta);
    if(m<=10)v.Marcar(d,TEXT("Ribosoma"),rib+V(1.26,.69,.0),Lila);
    v.Marcar(d,m==11?TEXT("Lípidos"):TEXT("Retículo"),V(4.,1.97,membrana(4.,1.97)),Coral);
    if(m==11){
        v.Marcar(d,TEXT("Luz del retículo"),V(-.92,1.41,-1.98),Celeste);
        v.Marcar(d,TEXT("Citoplasma"),V(2.98,1.41,.83),Ambar);
    }
    V cc=m==8?V(-4.47,.4,.37):m==9?V(.0,1.21,1.39):m==10?V(.0,1.64,.31):V(1.37,1.86,-.91);
    double campo=m==8?14.96-2.*avance:m==9?10.31-2.26*avance:m==10?10.42-1.25*avance:7.54-1.43*avance;
    v.Localizar(a,d,cc,1.61*campo,campo,-94.+9.*S(avance*3.4),6.+4.*C(avance*4.66));
    v.Fuente=TEXT("Vía secretora   /   Etapas y dimensiones esquemáticas");
    v.Dibujo(a,d,m==8?TEXT("Del núcleo al citoplasma"):m==9?TEXT("Traducción del mensaje"):m==10?TEXT("Síntesis en el retículo"):TEXT("Inserción y plegamiento"),TEXT("CÉLULA    /    MODELO"),1.11);
}

static void TransporteVesicular(Tour& v,A& a,D& d,int m,double u){
    auto& e=a.E;
    const double t=u*6.8;
    const bool fusion=m==13;
    const double a1=fusion?1.:AnimarEntre(.0,.896,u);
    const double f=fusion?AnimarEntre(.116,.87,u):.0;
    const double llega=fusion?AnimarEntre(.0,.118,u):.0;
    const double radio=2.176;
    const double alto=3.94;
    const double x0=Mezcla(-3.61,1.07,a1);
    const double z0=Mezcla(-1.18,1.31,a1)+.449*llega;
    // Aparato de Golgi con cisternas a distinta profundidad.
    for(int j=0;j<6;j++){
        TArray<V> fila;
        for(int h=0;h<58;h++){
            double r=h/57.;
            fila.Add(V(-10.38+(.43+6.87-.31*C(j))*r+.24*S(j*.88),.134+.25*C(j*.66+r*5.),-.27-(j-2.5)*.655+1.9*FMath::Square(r-.42)+.108*C(r*8.3-j*.54)));
        }
        const auto clr=Color(0xB25147,0xF2AB6F,j*.17);
        e.Tubo(fila,.26,clr,15);
        for(V ext:{fila[0],fila.Last()})e.Bola(ext,V(.45,.42,.31),clr,FRotator(-6.,.0,.0),13);
        for(int h=0;h<3;h++){
            V punto=fila.Last()+V(.51+.71*Variar(h+j*3.),-.21-.27*h,.62*S(t+h*3.71+j*2.15))*(.8+.39*C(j+t*.54));
            Ion(e,punto,clr,.131+.11*Variar(7.*j+h));
        }
    }
    Mito(e,V(5.38,-.86,-2.26),.87,-17.,t);
    const double apertura=3.21*AnimarEntre(.0,.723,f);
    auto bordeSup=[&](double x,double y){
        return alto+.08*C(.83*y+.29*x+.53*t)*(1.-AnimarEntre(.0,.901,f));
    };
    // El cuello del poro comunica el medio luminal con el exterior. El lado
    // marcado de la carga se mantiene siempre hacia arriba en este corte.
    const double theta=UE_DOUBLE_PI-.99*UE_DOUBLE_PI*AnimarEntre(.0,.976,f);
    const double anchoBoca=radio*S(theta);
    const double radioMayor=FMath::Max(anchoBoca,apertura);
    const double achatamiento=AnimarEntre(.38,.998,f);
    const double fondo=Mezcla(z0-radio,alto,achatamiento);
    auto ves=[&](double h,double w){
        double polo=h*theta;
        double r=radio*S(polo)+FMath::Max(.0,radioMayor-anchoBoca)*h*h;
        double az=Tau*(-.023-.458*w);
        const double z=Mezcla(z0-radio*C(polo),alto,achatamiento)+
            (alto-Mezcla(z0-radio*C(theta),alto,achatamiento))*FMath::Pow(h,5.)*llega;
        return V(x0+r*C(az),r*S(az)+.82,z);
    };
    Parche(e,54,27,ves,[](double u0,double w){return Color(0x984D49,0xEA8C67,.61+.19*C(15.*u0+4.*w)+.17*S(28.*w-.82));});
    for(double w:{0.,1.}){
        TArray<V> r;
        for(int j=0;j<=43;j++){
            V pt=ves(j/43.,w);
            r.Add(pt);
            if(j%2==0)e.Bola(pt,V(.102,.088,.102),0xEB9668,FRotator::ZeroRotator,8);
        }
        e.Tubo(r,.075,0xE98E6F,7);
    }
    for(double sig:{-1.,1.}){
        auto pared=[&](double l,double w){
            const double x=x0+sig*Mezcla(radioMayor,13.,l),y=.82-4.9*w;
            return V(x,y,bordeSup(x,y));
        };
        Parche(e,42,18,pared,[&](double u0,double w){return Color(0xA25841,0xF1A26F,.5+.28*C(14.*u0+3.*w));},sig>0.);
        TArray<V> r;
        for(int j=0;j<=60;j++){
            V pt=pared(j/60.,0.);
            r.Add(pt);Ion(e,pt,0xD98A50,.114);
        }
        e.Tubo(r,.084,0xF8B574,7);
    }
    const V pos(x0,.78,fondo);
    AstraCanalENaC::Dibujar(e,pos,.0226,FRotator::ZeroRotator,true);
    for(int j=0;j<5;j++){
        double g=Fr(.063*t+j*.2);
        H2O(e,V(6.2*(g-.5)+x0,.54,5.34+.43*S(5.*t+j*1.7)),.61*t+2.*j,.135);
    }
    v.Marcar(d,fusion&&f>.6?TEXT("Cara exterior"):TEXT("Hacia la luz"),pos+V(.04,.72,1.71),Menta);
    v.Marcar(d,TEXT("Cara citosólica"),pos-V(.0,.0,.37),Lila);
    if(!fusion)v.Marcar(d,TEXT("Golgi"),V(-6.48,.17,.33),Ambar);
    if(f<.78)v.Marcar(d,TEXT("Vesícula"),ves(.46,.0),Coral);
    v.Marcar(d,TEXT("Cara apical"),V(x0+4.18,.73,alto),Ambar);
    if(fusion&&f>.27&&f<.78)v.Marcar(d,TEXT("Poro de fusión"),ves(1.,1.),Celeste);
    V centro=fusion?V(1.07,.73,1.61+2.*achatamiento):V(-2.27+1.13*a1,.69,.46);
    double campo=fusion?11.21-2.3*f:13.8;
    v.Localizar(a,d,centro,campo*1.56,campo,-84.-8.83*u,6.+3.*C(3.3*u));
    v.Fuente=TEXT("Transporte vesicular    /    Inserción ilustrativa de ENaC 6BQN");
    v.Dibujo(a,d,fusion?TEXT("Fusión con la superficie"):TEXT("Clasificación y transporte"),TEXT("VÍA SECRETORA"),1.06);
}
void Sintetizar(Tour& v,A& a,D& d,int m){
    const double f=v.Ajuste>=0.?v.Ajuste:v.U;
    if(m<=11)Traduccion(v,a,d,m,f);
    else TransporteVesicular(v,a,d,m,f);
    const TCHAR* valores[]={TEXT("ARN"),TEXT("3 bases"),TEXT("Retículo"),TEXT("Entorno"),TEXT("Golgi"),TEXT("Fusión")};
    const TCHAR* unidades[]={TEXT("mensajero"),TEXT("por codón"),TEXT("endoplásmico"),TEXT("agua y lípidos"),TEXT("vía secretora"),TEXT("de membranas")};
    v.Registro(TEXT("Biología celular    /    Orientación de la proteína"),valores[m-8],unidades[m-8],d.Texto(TEXT("idea")));
    v.TipoPlano=TEXT("alv_paso");v.TieneRegla=true;v.ValorRegla=f;
}
}