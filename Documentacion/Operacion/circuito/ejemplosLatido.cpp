// Comprobación de los estados citados en la demostración del latido.
#include "AstraOrganosEnRed.h"
#include <cstdio>
#include <cassert>
#include <cmath>
using namespace AstraOrganosEnRed;
int main(){
    Resumen cache;
    Valores basal; basal.Acoplar=true;
    puts("perdida,carga,radio,volumen_ml,fraccion_izq_pct,gasto_lpm,arterial_mmHg,venosa_mmHg,auricula_mmHg,pulmonar_mmHg,resist_pulm_UW,gradiente_mmHg,aporte_ml_min,injerto_ml_min,nativa_ml_min,region_ml_min");
    for(double p:{0.,.29,.58})for(double k:{1.,1.18,.86})for(bool local:{false,true}){
        if(local&&(p!=0.||k!=1.))continue;
        Valores e=basal;e.Perdida=p;e.Carga=k;e.Tono=local?.5/.705:0.;
        const auto r=Resolver(e,cache);const auto& v=r.U;
        assert(std::abs(r.ErrorBalance)<1.e-8);
        assert(std::abs(r.Gradiente-(v.Aorta-v.Venosa))<1.e-8);
        printf("%.2f,%.2f,%.3f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",p,k,r.Radio,v.Sistole,r.Eyeccion,r.Gasto,v.Aorta,v.Venosa,v.Auricula,r.Pulmonar,r.ResistenciaPulmonar,r.Gradiente,r.Aporte,r.Ciclo.Media,r.Ciclo.MediaNativa,r.Ciclo.MediaLecho);
    }
}
