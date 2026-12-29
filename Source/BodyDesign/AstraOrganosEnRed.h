#pragma once
#include "AstraEnlaceFisiologico.h"
#include "AstraLatido.h"
#include <memory>
// Salidas del ventrículo, no presiones prescritas. El tramo coronario es una
// rama de observación del circuito y no se vuelve a sumar al caudal sistémico.
namespace AstraOrganosEnRed{
namespace F=AstraEnlaceFisiologico;
namespace L=AstraLatido;
using Valores=F::Mandos;
using Respuesta=F::Lectura;
struct Resumen{
    double Perdida=-1.,Carga=-1.;
    double PA=0.,PC=0.,AI=0.,AP=0.,VS=0.,FE=0.,Qp=0.,R=0.,Deriva=0.,Diferencia=0.;
    double VTD=0.,VTS=0.,VolumenVI[F::Flujo::N]{};
    F::Flujo::Interno::Referencia Onda[F::Flujo::N]{};
};
inline Resumen Latido(double perdida,double carga){
    static_assert(F::Flujo::N*4==L::Resolucion&&F::Flujo::Periodo==L::Periodo);
    Resumen r;r.Perdida=perdida;r.Carga=carga;
    L::Entrada entrada;entrada.Deterioro=perdida;entrada.Resistencia=carga;
    auto c=std::make_unique<L::Ciclo>();c->Resolver(entrada,56);
    for(int i=0;i<L::Resolucion;i++){
        const auto& s=c->Pasos[i];constexpr double paso=1./L::Resolucion;
        r.PA+=s.P[L::Aorta]*paso;r.PC+=s.P[L::Cavas]*paso;
        r.AI+=s.P[L::AI]*paso;r.AP+=s.P[L::AP]*paso;
        r.Qp+=s.Q[L::AP]*.06*paso;
        if(i%4==0){
            // Normalización visual del acortamiento respecto de la eyección basal del ciclo.
            r.VolumenVI[i/4]=s.V[L::VI];
            r.Onda[i/4]={s.P[L::Aorta],s.P[L::VI],F::Cota((c->R.VTD-s.V[L::VI])/(c->R.VTD*.5552),0.,1.,0.)};
        }
    }
    r.VTD=c->R.VTD;r.VTS=c->R.VTS;
    r.VS=c->R.VolSistolico;r.FE=c->R.FE;
    r.Deriva=c->R.MaxDeriva;r.Diferencia=c->R.Diferencia;
    r.R=(r.AP-r.AI)/r.Qp;
    return r;
}
inline double Pulso(const Resumen& r,double t){
    const F::Flujo::Interno::Fase p(t);
    return F::Flujo::Interno::Interpolar(r.Onda[p.I].Acortamiento,r.Onda[p.J].Acortamiento,p.U);
}
inline double Volumen(const Resumen& r,double t){
    const F::Flujo::Interno::Fase p(t);
    return F::Flujo::Interno::Interpolar(r.VolumenVI[p.I],r.VolumenVI[p.J],p.U);
}
inline Respuesta Resolver(const Valores& u,Resumen& memoria){
    auto r=F::Resolver(u);
    auto& v=r.U;
    if(!v.Acoplar)return r;
    if(memoria.Perdida!=v.Perdida||memoria.Carga!=v.Carga)memoria=Latido(v.Perdida,v.Carga);
    const auto& z=memoria;
    v.Aorta=z.PA;v.Venosa=z.PC;v.Sistole=z.VS;v.Auricula=z.AI;
    r.ResistenciaPulmonar=z.R;
    r.Deriva=z.Deriva;r.BalanceCiclo=z.Diferencia;r.Eyeccion=z.FE;
    r.Gasto=z.VS*F::FC/1000.;r.Aporte=10.*r.Gasto*F::Contenido;
    r.FlujoPulmonar=z.Qp;r.Pulmonar=z.AP;
    r.Gradiente=v.Aorta-v.Venosa;
    r.Rama.Presion=F::Cota(v.Aorta+v.Diferencia,0.,135.,v.Aorta);
    r.Ciclo=F::Flujo::Resolver(r.Rama,v.Aorta,v.Venosa,z.Onda);
    r.ErrorBalance=r.Ciclo.Media+r.Ciclo.MediaNativa-r.Ciclo.MediaLecho;
    return r;
}
}

