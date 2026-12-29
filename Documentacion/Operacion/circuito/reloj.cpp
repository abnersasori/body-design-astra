// Lectura local de referencia del reloj basal del curso. El circuito es independiente.
#include "AstraLatido.h"
#include "AstraCircuitoPuente.h"
#include <cstdio>
#include <cassert>
int main(int argc,char**){
    using namespace AstraLatido;
    namespace P=AstraCircuitoPuente;
    static Ciclo c;
    c.Resolver();
    if(argc>1){
        for(int i=0;i<Resolucion;i++){
            const auto& a=c.Pasos[i];
            std::printf("%d %.8f %.8f %.8f\n",i,a.P[Aorta],a.P[VI],(c.R.VTD-a.V[VI])/(c.R.VTD-c.R.VTS));
        }
        return 0;
    }
    double sum=0.,errorVol=0.,errorAo=0.;
    const auto serie=P::Resolver();
    int marcas=0;
    std::puts("t PAo PVI PAI Qmitral Qaortica VVI");
    for(int i=0;i<Resolucion;i++){
        const auto& a=c.Pasos[i];
        const auto& q=c.Pasos[(i+Resolucion-1)%Resolucion];
        sum+=a.P[Aorta]/Resolucion;
        const double acortamiento=(c.R.VTD-a.V[VI])/(c.R.VTD-c.R.VTS);
        errorVol=std::fmax(errorVol,std::abs(acortamiento-P::Contraccion(a.Tiempo)));
        errorAo=std::fmax(errorAo,std::abs(a.P[Aorta]-serie.En(a.Tiempo).Aorta));
        if(i%4==0){
            const auto& muestra=P::Interno::Base[i/4];
            assert(std::abs(muestra.Aorta-a.P[Aorta])<1.e-6);
            assert(std::abs(muestra.VI-a.P[VI])<1.e-6);
            assert(std::abs(muestra.Acortamiento-acortamiento)<1.e-6);
        }
        if((q.Q[AI]>0.)!=(a.Q[AI]>0.)){
            ++marcas;
            assert(std::abs(a.Tiempo-(a.Q[AI]>0.?P::AperturaMitral:P::CierreMitral))<1.e-6);
        }
        if((q.Q[VI]>0.)!=(a.Q[VI]>0.)){
            ++marcas;
            assert(std::abs(a.Tiempo-(a.Q[VI]>0.?P::AperturaAortica:P::CierreAortica))<1.e-6);
        }
        if(i%40==0||(q.Q[AI]>0.)!=(a.Q[AI]>0.)||(q.Q[VI]>0.)!=(a.Q[VI]>0.))
            std::printf("%.3f %.1f %.1f %.1f %.1f %.1f %.1f\n",a.Tiempo,a.P[Aorta],a.P[VI],a.P[AI],a.Q[AI],a.Q[VI],a.V[VI]);
    }
    assert(marcas==4);
    std::printf("Media P %.3f. Error maximo P aortica %.5f mmHg, contraccion %.6f. %d eventos verificados.\n",sum,errorAo,errorVol,marcas);
}
