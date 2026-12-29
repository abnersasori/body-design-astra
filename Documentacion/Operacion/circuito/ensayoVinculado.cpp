#include "AstraOrganosEnRed.h"
#include <cassert>
#include <cstdio>
#include <chrono>
using namespace AstraOrganosEnRed;
int main(){
    const auto t0=std::chrono::steady_clock::now();
    Resumen m;
    double balance=0.,deriva=0.,cierre=0.,dif=0.,pres=0.;
    int n=0;
    for(int k=0;k<=16;k++)for(int j=0;j<=10;j++){
        Valores v;v.Acoplar=true;v.Perdida=.058*j;v.Carga=.86+.02*k;
        auto r=Resolver(v,m);
        double media=0.;
        for(auto& s:r.Ciclo.P)media+=s.Aorta/F::Flujo::N;
        assert(std::isfinite(r.Gasto)&&r.Gasto>0&&r.Rama.Presion>50.);
        assert(std::abs(r.Pulmonar-r.U.Auricula-r.FlujoPulmonar*r.ResistenciaPulmonar)<1.e-9);
        balance=std::fmax(balance,std::abs(r.ErrorBalance));
        deriva=std::fmax(deriva,r.Deriva);cierre=std::fmax(cierre,r.BalanceCiclo);
        dif=std::fmax(dif,std::abs(r.Gasto-r.FlujoPulmonar));pres=std::fmax(pres,std::abs(media-r.U.Aorta));
        if(k==7&&(j==0||j==5||j==10))
            printf("Perdida %.0f %%: VS %.3f, GC %.3f, PAM %.3f, PVC %.3f, AI %.3f, AP %.3f, DO2 %.1f, FE %.2f, DPr %.2f, Qg %.3f\n",100.*v.Perdida,r.U.Sistole,r.Gasto,r.U.Aorta,r.U.Venosa,r.U.Auricula,r.Pulmonar,r.Aporte,r.Eyeccion,r.Gradiente,r.Ciclo.Media);
        for(double a:{0.,.5,1.})for(double b:{0.,1.})for(double g:{0.,1.}){
            v.Tono=a;v.Nativa=b;v.Directa=g;v.Diferencia=-35.;
            auto z=Resolver(v,m);
            assert(z.Gasto==r.Gasto&&z.Pulmonar==r.Pulmonar&&z.Gradiente==r.Gradiente&&std::isfinite(z.Ciclo.Media));
            balance=std::fmax(balance,std::abs(z.ErrorBalance));
            n++;
        }
    }
    const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count();
    printf("%d casos, maximo error regional %.3g mL/min, deriva %.3g mL, periodicidad %.3g mL, |QP-QS| %.6f L/min, PAM %.4f mmHg. %.1f ms/ciclo con 12 variaciones\n",n,balance,deriva,cierre,dif,pres,ms/187.);
    fflush(stdout);
    if(balance>=1.e-7||deriva>=1.e-7||cierre>=.001||dif>=.001||pres>=.001)return 1;
}
