#pragma once
#include "AstraViajeOxigeno.h"
#include "AstraOxigenoFormas.h"
#include "AstraPanelParalelo.h"
#include "AstraCanalENaC.inl"
namespace AstraParedAlveolar {
using namespace AstraCapaCelular;
using namespace AstraLienzoParalelo;
using A=FAstraAtlas;
using Tour=FAstraViajeOxigeno;
constexpr uint32 Sodio=0x45E0FF,Potasio=0xD48AFF,Cloro=0x9CDA74,Agua=0x79BCF3;
inline V Ruido(double t,int k,double f=.1){
    return V(S(.74*t+k*13.12)+.54*C(t*2.13+9.3*k),S(.82*t+k*31.37),C(t*1.43+55.*k)+.27*S(3.182*t+k*8.))*f;
}
inline void Ion(E& e,V p,uint32 col,double r){
    e.Bola(p,V(r),col,FRotator::ZeroRotator,12);
}
inline void H2O(E& e,V p,double t,double r){
    e.Bola(p,V(r),Agua,FRotator::ZeroRotator,10);
    for(double s:{-1.,1.}){
        V v=V(s*.796*C(t),s*.796*S(t),-.606);
        e.Bola(p+v*(1.15*r),V(r*.59),0xCFEAFF,FRotator::ZeroRotator,8);
    }
}
inline void Mito(E& e,V p,double tam,double giro,double t){
    FRotator rot(giro,4.*S(t*.31),13.);
    auto pos=[&](V q){return p+rot.RotateVector(q*tam);};
    auto capa=[&](double u,double w){
        const double ang=3.14159265358979*(u-.5),v=Tau*(.50+.31*(w-.5));
        const double r=C(ang)*(.96+.04*S(23.*u+2.*w));
        return pos(V(1.72*S(ang),.86*r*C(v),.76*r*S(v)+.27*S(4.*u)));
    };
    Parche(e,34,17,capa,[](double u,double w){return Color(0x8E382F,0xEF9370,.42+.20*C(13.*u+3.*w));});
    for(double w:{0.,1.}){
        TArray<V> borde;
        for(int j=0;j<=42;j++)borde.Add(capa(j/42.,w));
        e.Tubo(borde,.071*tam,0xE68952,9);
    }
    e.Bola(pos(V(.0,-.12,.14)),V(1.58,.44,.59)*tam,0x9C4D3F,rot,27);
    TArray<V> crestas;
    for(int j=0;j<=110;j++){
        double u=j/110.,x=1.38*(2.*u-1.);
        double z=.156+.145*C(x*1.43)+.393*S(u*Tau*5.)*FMath::Sqrt(1.-x*x*.43);
        crestas.Add(pos(V(x,.38,z)));
    }
    e.Tubo(crestas,.083*tam,0xF8B670,8);
}
void Sintetizar(Tour& v,A& a,D& d,int m);
void VolumenDeCanales(Tour& v,A& a,D& d);
void CicloDePuertas(Tour& v,A& a,D& d,int m);
inline double Limite(double x,double y,double t,bool alta){
    return (alta?2.91:-3.06)+.36*S(.47*x+.28*y)+.22*C(.67*y+.34*x)+.073*S(.41*t+.79*y+.44*x);
}
// Lípidos en vista de canto con dos hileras de cabezas polares y colas centrales.
template<typename Forma,typename Omitir>
inline void Bicapa(E& e,double ancho,double fondo,double medio,double paso,const Forma& plano,const Omitir& ocultar){
    for(double cara:{-1.,1.}){
        auto p=[&](double u,double w){
            double x=(u-.5)*ancho,y=(w-.5)*fondo;
            return V(x,y,plano(x,y)+cara*medio);
        };
        const uint32 base=cara>0?0xD88B64u:0xAE645Fu;
        Parche(e,71,19,p,[&](double u,double w){return Color(0x813E3F,base,.71+.245*C(u*55.+w*1.71)+.13*S(w*25.-u*7.));},cara<0.);
        int n=FMath::CeilToInt(ancho/paso);
        for(int i=0;i<n;i++){
            double k=(i+.5)/n,x=(k-.5)*ancho;
            if(ocultar(x))continue;
            const double r=paso*(.38+.11*Variar(9.+i*17.));
            auto q=p(k,1.)+V(0,0,cara*.31*r);
            e.Bola(q,V(1.07,.97,.81)*r,Color(0xCF664E,0xFFBB77,.37+.53*Variar(i+13.)),FRotator::ZeroRotator,8);
            for(double sig:{-1.,1.}){
                V a=q+V(sig*r*.34,.0,-r*.44*cara);
                e.Tubo({a,a+V(.1*r*sig,.0,-cara*.46*medio),q+V(r*.65*sig,.08*r,-cara*.99*medio)},r*.221,0xB15D43,5);
            }
        }
    }
}
inline void ProteinaCorta(E& e,V p,double tam,double k,double l){
    // Acceso alternante. Los segmentos no pretenden ser hélices de un PDB.
    for(int j=0;j<10;j++){
        const double f=j/10.,ang=Tau*f,c=C(ang),s=S(ang);
        if(s>.54)continue;
        const V arriba=p+V(c*(.55+.66*k),s*.73,1.19+.09*C(j*1.7))*tam;
        const V abajo=p+V(c*(.55+.66*l),s*.73,-1.12+.11*S(j*.91))*tam;
        const V cen=p+V(c*.53,s*.61,.12*c)*tam;
        TArray<V> punto;
        for(int h=0;h<=24;h++){
            double w=h/24.;
            V desl=V(C(w*Tau*6.+j),S(w*Tau*6.+j),-.08)*(.092*tam);
            punto.Add(Bezier(abajo,cen,cen,arriba,w)+desl);
        }
        e.Tubo(punto,tam*.135,j>=7?0x79BAAD:0x56A7AA,8);
    }
    // Masa de la cabeza citosólica. Colores en continuidad con el depósito.
    double g=.58+.43*k;
    e.Bola(p+V(-g,-.28,1.61)*tam,V(.67,.73,.89)*tam,0xD77955,FRotator(-12.+21.*l,.0,.0),18);
    e.Bola(p+V(.43,-.4,1.52)*tam,V(.73,.67,.73)*tam,0xC9605A,FRotator::ZeroRotator,17);
    for(int j=0;j<16;j++){
        V cc=C(j*.83)>0.?V(-g,-.28,1.61):V(.43,-.4,1.52);
        V eje=V(.56*C(j*2.3),.47*S(j*2.3),.47*S(.86*j));
        e.Bola(p+(cc+eje)*tam,V(.25,.26,.32)*tam,j%3==0?0xEBA366:0xCA7452,FRotator::ZeroRotator,9);
    }
}
}
