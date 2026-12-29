#pragma once
#include "AstraOrganosEnRed.h"

// Lección del corazón. Se muestrean los mismos mandos que usa el estudiante.
// Cualquier posición se recupera sin depender del fotograma procesado antes.
namespace AstraClaseVinculo{
using Mandos=AstraEnlaceFisiologico::Mandos;
constexpr int Total=37;
struct Fotograma{
    Mandos Valores{},Previos{};
    double Reloj=0.;
    int Frase=0;
    bool Regresa=false,Guardado=false;
};
inline double Rampa(double t,double a,double b){
    const double u=t<=a?0.:t>=b?1.:(t-a)/(b-a);
    return u*u*(3.-2.*u);
}
inline Fotograma En(double tiempo,const double* inicio,double duracion){
    Fotograma d;auto& v=d.Valores;
    v.Acoplar=true;d.Previos.Acoplar=true;
    int i=0;
    while(i<Total-1&&tiempo>=inicio[i+1])i++;
    d.Frase=i;
    const auto avance=[&](int j,double a,double z){
        const double fin=j+1<Total?inicio[j+1]:duracion;
        return Rampa((tiempo-inicio[j])/(fin-inicio[j]),a,z);
    };
    const bool primero=i<=30;
    const int k=primero?30:35;
    const double t0=primero?0.:inicio[31];
    if(primero){
        v.Perdida=.58*avance(8,.08,.82);
        v.Carga=1.+.18*avance(23,.08,.79);
    }else if(i<36)v.Tono=.5/.705*avance(31,.08,.78);
    if(i==k){
        const double r=primero?avance(30,.04,.71):avance(35,.03,.69);
        d.Previos=v;
        v=AstraEnlaceFisiologico::Entre(d.Previos,Mandos{95.,0.,.15,1.,0.,70.,8.,6.,true,0.,1.},r);
        // Mostrar como máximo dos ciclos en sentido inverso. El salto mantiene
        // la fase del corazón y termina exactamente en el estado guardado.
        const double f=AstraCircuitoPuente::Periodo;
        d.Reloj=(f+std::fmod(inicio[k]-t0,f))*(1.-r);
        d.Regresa=r>0.&&r<1.;d.Guardado=r>=1.;
    }else d.Reloj=tiempo-(i==36?inicio[36]:t0);
    return d;
}
struct Desplazamiento{double injerto=0.,nativa=0.,distal=0.;};
// En un plano de flujo estable la posición integra el caudal interpolado
// exactamente por partes. Un cambio de plano recompone el reloj del plano.
// Son marcas de dirección del flujo, no eritrocitos identificados.
inline Desplazamiento Posicion(const AstraCircuitoPuente::Serie& serie,double reloj){
    namespace C=AstraCircuitoPuente;
    const double t=std::fmax(0.,reloj),completos=std::floor(t/C::Periodo)*C::Periodo;
    const double resto=t-completos;
    Desplazamiento delta{completos*serie.Media,completos*serie.MediaNativa,completos*serie.MediaLecho};
    for(int n=0;n<C::N&&n*C::Paso<resto;n++){
        const double paso=std::fmin(C::Paso,resto-n*C::Paso);
        const auto m=serie.En(n*C::Paso+.5*paso);
        delta.injerto+=paso*m.QPuente;delta.nativa+=paso*m.QNativa;delta.distal+=paso*m.QLecho;
    }
    return {delta.injerto/35.48412,delta.nativa/22.,delta.distal/48.79};
}
// La vuelta de la sonda recorre sólo las dos últimas pulsaciones del ensayo.
// Se mantiene la fase inicial de los tres trazadores de AstraInjerto.inl.
// Devuelve cero exacto en la referencia. El número de marcas es simbólico.
inline Desplazamiento RegresoSonda(const AstraCircuitoPuente::Serie& serie,double reloj,double largo){
    const double f=AstraCircuitoPuente::Periodo;
    const double tramo=f+std::fmod(largo,f);
    const auto a=Posicion(serie,largo-tramo);
    auto r=Posicion(serie,reloj);
    const double k=reloj/tramo;
    r.injerto+=k*std::remainder(a.injerto,.336/1.35);
    r.nativa+=k*std::remainder(a.nativa,.336/1.12);
    r.distal+=k*std::remainder(a.distal,.336/1.35);
    return r;
}
}

