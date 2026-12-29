#include "AstraCircuitoPuente.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <limits>
#include <initializer_list>
using namespace AstraCircuitoPuente;
static double maxNudo=0.,maxBalance=0.,maxCiclo=0.,maxMedia=0.;
static int ensayos=0;
static void verificar(Entrada e)
{
    const auto s=Resolver(e);
    ++ensayos;
    double mediaOrigen=0.,mediaAorta=0.,mediaSalida=0.,pico=-1.e9,valle=1.e9;
    for(int i=0;i<N;++i){
        const auto& m=s.P[i];const auto& prox=s.P[(i+1)%N];
        for(double v:{m.T,m.Aorta,m.Origen,m.Distal,m.Externa,m.Reservorio,m.QPuente,m.QNativa,m.QLecho,m.QSalida})
            assert(std::isfinite(v));
        assert(m.Distal>=-1.e-8 && m.Reservorio>=-1.e-8 && m.QSalida>=0.);
        if(e.Nativa==0.)assert(m.QNativa==0.);
        if(e.Puente==0.)assert(m.QPuente==0.);
        assert(std::abs(m.QNativa+m.QPuente-m.QLecho)<1.e-10);
        assert(std::abs(m.QNativa-9.*e.Nativa*(m.Aorta-m.Distal))<1.e-9);
        assert(std::abs(m.QPuente-3.6*e.Puente*(m.Origen-m.Distal))<1.e-9);
        maxNudo=std::fmax(maxNudo,std::abs(m.QLecho-3.*(m.Distal-m.Reservorio)));
        double dv=(prox.Reservorio-m.Reservorio)*.0014;
        double neto=(prox.QLecho+m.QLecho-prox.QSalida-m.QSalida)*Paso/120.;
        maxBalance=std::fmax(maxBalance,std::abs(dv-neto));
        maxCiclo=std::fmax(maxCiclo,std::abs(m.QPuente-s.En(m.T-2.*Periodo).QPuente));
        mediaOrigen+=m.Origen/N;mediaSalida+=m.QSalida/N;mediaAorta+=m.Aorta/N;
        pico=std::fmax(pico,m.QPuente);valle=std::fmin(valle,m.QPuente);
    }
    assert(std::abs(mediaOrigen-e.Presion)<1.e-10 && std::abs(mediaAorta-95.)<1.e-10);
    maxMedia=std::fmax(maxMedia,std::abs(mediaSalida-s.MediaLecho));
    assert(std::abs(s.MediaLecho-s.MediaNativa-s.Media)<1.e-9 && s.MediaLecho>=-1.e-8);
    assert(std::isfinite(s.IndicePI) && s.Maximo==pico && s.Minimo==valle);
    if(s.PIValido)assert(s.Media>0. && std::abs(s.IndicePI-(pico-valle)/s.Media)<1.e-9);
    if(s.Media<=0.)assert(!s.PIValido);
    if(e.Puente==0.)assert(!s.PIValido&&!s.DiastolicaValida&&!s.RetrogradoValido);
    for(double u:{s.Diastolica,s.Retrogrado})assert(std::isfinite(u)&&u>=0.&&u<=100.);
    assert(s.En(0.).QPuente==s.En(Periodo).QPuente);
}
int main(){
    std::puts("Caso     media  minima  maxima      PI    D+%    R%    nativa  lecho   Pdist  lechoPrevio");
    for(int k=0;k<4;k++){
        const Entrada e=Casos[k];verificar(e);
        const Serie s=Resolver(e),antes=Resolver({e.Presion,e.Nativa,0.});
        std::printf("%4d %9.3f %7.3f %7.3f ",k,s.Media,s.Minimo,s.Maximo);
        if(s.PIValido)std::printf("%7.3f ",s.IndicePI);else std::printf("     -- ");
        std::printf("%6.1f %6.1f %7.2f %7.2f %7.2f %7.2f\n",s.Diastolica,s.Retrogrado,s.MediaNativa,s.MediaLecho,s.MediaDistal,antes.MediaLecho);
    }
    auto ref=Resolver(Casos[0]),baja=Resolver(Casos[1]),competencia=Resolver(Casos[2]),estrecho=Resolver(Casos[3]);
    assert(ref.Media>0. && ref.Diastolica>50. && ref.Minimo>=0.);
    assert(baja.Media<0. && baja.Minimo<0. && baja.Maximo>0. && !baja.PIValido && baja.Retrogrado>50.);
    assert(competencia.Media<ref.Media && competencia.MediaLecho>ref.MediaLecho && competencia.Minimo<0.);
    assert(estrecho.Media<ref.Media && estrecho.MediaLecho<ref.MediaLecho && estrecho.Minimo>0.);
    for(int j=0;j<=135;j+=5) for(int n=0;n<=10;n++)for(int g=0;g<=10;g++)verificar({double(j),.1*n,.1*g});
    for(double x:{1.e-14,1.e-9,1.e-6,.0001,.005,.995}){
        verificar({x,x,x});verificar({95.,x,x});verificar({0.,x,1.});verificar({135.,1.,x});
    }
    assert(maxNudo<1.e-9 && maxBalance<1.e-10 && maxCiclo<1.e-8 && maxMedia<1.e-9);
    const double nan=std::numeric_limits<double>::quiet_NaN(),inf=std::numeric_limits<double>::infinity();
    assert(Resolver({nan,inf,-inf}).Media==ref.Media && ref.En(nan).QPuente==ref.En(0.).QPuente);
    assert(Resolver({-4.,1.5,-1.}).MediaLecho==Resolver({0.,1.,0.}).MediaLecho);
    assert(Resolver({190.,-1.,2.}).Media==Resolver({135.,0.,1.}).Media);
    for(int i=-2000;i<=2000;i++)assert(Contraccion(.001*i)>=0. && Contraccion(.001*i)<=1.);
    assert(Contraccion(CierreMitral)==0. && Contraccion(AperturaAortica)==0.);
    assert(Contraccion(CierreAortica)==1. && Contraccion(AperturaMitral)==1.);
    assert(!EsDiastole(.30)&&EsDiastole(.55)&&EsDiastole(.02));
    std::printf("%d casos. Error maximo del nudo %.3g mL/min, volumen por paso %.3g mL, periodicidad %.3g mL/min, balance medio %.3g mL/min.\n",ensayos,maxNudo,maxBalance,maxCiclo,maxMedia);
    const auto inicio=std::chrono::steady_clock::now();
    volatile double suma=0.;
    for(int i=0;i<400;++i)suma+=Resolver({45.+i*.2,.15,.75}).Media;
    const double tiempo=std::chrono::duration<double>(std::chrono::steady_clock::now()-inicio).count()/400.;
    std::printf("Resolver ~%.3f ms/ajuste (prueba local).\n",1000.*tiempo);
}
