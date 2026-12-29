// C++17 con -I a Source/BodyDesign. Sin dependencias adicionales.
#include "AstraCompararCaudal.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace C=AstraCompararCaudal;
void igual(double x,double y,double e=1.e-7){if(std::abs(x-y)>e||!std::isfinite(x+y)){std::fprintf(stderr,"No coincide %.11f vs %.11f\n",x,y);std::abort();}}
int main(){
    C::Comparacion s;
    static constexpr double caudal[3][2]={{31.2208615,23.9936057},{30.,20.},{29.3865565,19.7528342}};
    static constexpr double pi[3][2]={{1.29427899,1.35910321},{1.2860668,1.38628087},{2.25567021,2.36510133}};
    int casos=0,tomas=0;
    for(int externa=0;externa<=1;externa++){
        s.Empezar(externa!=0);
        assert(s.Grupo==(externa?2:1)&&s.Variante==1&&!s.Sonda&&!s.Pausa);
        s.Tick(6.*C::Duracion);igual(s.Vueltas,1.);igual(s.Fraccion,0.);
        s.Sonda=true;
        for(int v=0;v<3;v++)for(int g=0;g<3;g++){
            s.Elegir(g,v);
            assert(s.Sonda&&s.Grupo==g&&s.Variante==v&&s.Serie.PIValido&&s.Serie.DiastolicaValida);
            assert(s.Publicado().Total==(g==2?212:50)&&s.Publicado().ConFraccion==(g==2?193:50));
            assert(s.Publicado().MediaDF==(g!=2));
            igual(s.Serie.Media,caudal[v][g!=0]);
            igual(s.Serie.IndicePI,pi[v][g!=0]);
            igual(s.Referencia.Media,caudal[1][g!=0]);
            assert(s.Serie.Minimo>= -10.&&s.Serie.Maximo<60.);
            if(v==2)assert(s.Serie.Minimo<0.);
            if(v<2)assert(s.Serie.Minimo>0.);
            s.Posicion(0.);
            auto p=s.Viaje();
            for(int i=0;i<=1000;i++){
                const double f=i*.001;
                s.Posicion(f);s.Tick(.08);igual(s.Fraccion,f);
                const auto q=s.Instante();
                igual(q.QPuente+q.QNativa,q.QLecho);
                igual(s.Reloj(),C::Duracion*f);
                if(!g)igual(q.QNativa,0.);
                const auto d=s.Viaje();
                igual(d.Distal*48.79,d.Injerto*35.48412+d.Nativa*22.);
                igual(q.QPuente,s.Serie.En(s.Reloj()+C::Duracion).QPuente);
                if(i>0&&i<1000&&i%5){
                    s.Posicion(f-1.e-6);double a=s.Viaje().Injerto;
                    s.Posicion(f+1.e-6);double b=s.Viaje().Injerto;
                    igual(35.48412*(b-a)/2.e-6/C::Duracion,q.QPuente,.000002);
                }
                ++tomas;
            }
            igual(35.48412*(s.Viaje().Injerto-p.Injerto)/C::Duracion,s.Serie.Media);
            igual(s.Instante().QPuente,s.Serie.P[0].QPuente);
            if(externa==0)std::printf("%d,%d,%.10f,%.10f,%.10f\n",g,v,s.Serie.Media,s.Serie.IndicePI,s.Serie.Diastolica);
            ++casos;
        }
        s.Elegir(5,2);s.Elegir(-1,-1);s.Elegir(1,10);assert(s.Grupo==2&&s.Variante==2);
        s.Posicion(-1.);igual(s.Fraccion,0.);s.Posicion(12.);igual(s.Fraccion,1.);
        s.Rebobinar();s.Tick(.425);igual(s.Fraccion,.5);
        s.Tick(.425);assert(s.Pausa&&!s.Sonda&&s.Grupo==(externa?2:1)&&s.Variante==1);
        igual(s.Fraccion,0.);igual(s.Vueltas,0.);
    }
    std::printf("OK %d recorridos, %d lecturas de fase\n",casos,tomas);
}
