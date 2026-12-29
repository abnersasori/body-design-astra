#include "AstraEnlaceFisiologico.h"
#include <cmath>
#include <cassert>
#include <cstdio>
#include <limits>
#include <initializer_list>
namespace F=AstraEnlaceFisiologico;
static bool Igual(double x,double y){return std::abs(x-y)<1e-7;}
int main(){
    const F::Mandos referencia{};
    const auto r=F::Resolver(referencia);
    const auto base=F::Flujo::Resolver();
    assert(Igual(r.Gasto,5.25)&&Igual(r.Gradiente,89.)&&Igual(r.Pulmonar,15.875)&&r.Aporte>1035.&&r.Aporte<1037.);
    for(int j=0;j<F::Flujo::N;j++){
        const auto& a=r.Ciclo.P[j];const auto& b=base.P[j];
        assert(a.QPuente==b.QPuente&&a.QNativa==b.QNativa&&a.QLecho==b.QLecho);
    }
    F::Mandos u=referencia;u.Diferencia=-33.;
    const auto desv=F::Resolver(u);
    assert(desv.Ciclo.Media<0.&&desv.Gasto==r.Gasto&&desv.Pulmonar==r.Pulmonar&&desv.Gradiente==r.Gradiente);
    u=referencia;u.Tono=1.;
    const auto tono=F::Resolver(u);
    assert(Igual(tono.Radio,.295)&&Igual(tono.ConductanciaLocal,.007573350625)&&tono.Ciclo.Media<r.Ciclo.Media);
    u=referencia;u.Sistole=44.;
    const auto pem=F::Resolver(u);
    assert(pem.Gasto==3.3&&pem.Gradiente==r.Gradiente&&pem.Ciclo.Media==r.Ciclo.Media&&pem.Aporte<r.Aporte&&pem.Pulmonar<r.Pulmonar);
    u=referencia;u.Auricula=18.;
    const auto pulm=F::Resolver(u);
    assert(Igual(pulm.Pulmonar-r.Pulmonar,10.)&&pulm.Gasto==r.Gasto&&pulm.Ciclo.Media==r.Ciclo.Media);
    const double nan=std::numeric_limits<double>::quiet_NaN();
    const auto limpio=F::Resolver({nan,nan,nan,nan,nan,nan,nan,nan});
    assert(limpio.Gasto==r.Gasto&&limpio.Gradiente==r.Gradiente&&limpio.Ciclo.Media==r.Ciclo.Media);
    u=referencia;u.Venosa=18.;u.Aorta=85.;
    const auto renal=F::Resolver(u);
    assert(Igual(renal.Gradiente,67.)&&renal.Gasto==r.Gasto);
    auto v=F::Entre(tono.U,referencia,1.);
    assert(F::Resolver(v).Ciclo.Media==r.Ciclo.Media);
    double maxError=0.;int n=0;
    for(double a:{60.,85.,95.,115.})for(double dv:{-45.,-33.,0.,20.})
    for(double cn:{0.,.15,.6,1.})for(double cg:{0.,.08,1.})
    for(double s:{0.,.35,.8,1.})for(double pv:{5.,6.,18.}){
        const auto x=F::Resolver({a,dv,cn,cg,s,70.,8.,pv});
        double m=0.,g=0.;
        for(const auto& p:x.Ciclo.P){
            assert(std::isfinite(p.QLecho)&&p.QSalida>=0.&&std::isfinite(p.QPuente));
            assert(Igual(p.QPuente+p.QNativa,p.QLecho));
            m+=p.Aorta;g+=p.Origen;
        }
        assert(Igual(m/F::Flujo::N,a)&&Igual(g/F::Flujo::N,a+dv));
        assert(Igual(x.Gradiente,a-pv));
        maxError=std::fmax(maxError,std::abs(x.ErrorBalance));
        n++;
    }
    assert(maxError<1.e-8);
    std::printf("Casos %d. Muestras %d. Maximo residuo de la suma regional %.12g mL/min\n",n,n*F::Flujo::N,maxError);
    std::printf("Referencia %.4f. Tramo %.4f. Menos presion en origen %.4f mL/min.\n",r.Ciclo.Media,tono.Ciclo.Media,desv.Ciclo.Media);
    std::printf("Aporte %.4f -> %.4f mL/min. Gradiente %.1f -> %.1f mmHg.\n",r.Aporte,pem.Aporte,r.Gradiente,renal.Gradiente);
}
