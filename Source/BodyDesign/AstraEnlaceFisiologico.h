#pragma once
#include "AstraCircuitoPuente.h"
#include <cmath>

// Sin punteros al visor. Se evalúa una sola vista del mismo estado en cada instante.
// Las dependencias avanzan en orden topológico. El historial y la vuelta se guardan fuera.
namespace AstraEnlaceFisiologico {
namespace Flujo=AstraCircuitoPuente;
inline constexpr double FC=75.,Hb=15.,Sat=.967,PaO2=94.,RVP=1.5,FraccionResistencia=.10;
inline constexpr double Contenido=1.34*Hb*Sat+.0031*PaO2; // mL O2/dL de sangre
struct Mandos {
    double Aorta=95.;         // mmHg, presión arterial media que reciben las dos ramas
    double Diferencia=0.;     // mmHg = presión de origen del puente menos presión aórtica
    double Nativa=.15;        // conductancia relativa
    double Directa=1.;        // conductancia basal del puente, sin aplicar el cambio local
    double Tono=0.;           // coordenada de la ilustración. No es una dosis
    double Sistole=70.;       // mL por latido
    double Auricula=8.;       // mmHg, aurícula izquierda
    double Venosa=6.;         // mmHg, presión de salida supuesta
    bool Acoplar=false;
    double Perdida=0.,Carga=1.; // Emax y resistencia sistémica del circuito cerrado
};
struct Lectura {
    Mandos U;
    Flujo::Entrada Rama;
    Flujo::Serie Ciclo;
    double Radio=1.,ConductanciaLocal=1.,FactorPuente=1.;
    double Gasto=0.,Aporte=0.,Pulmonar=0.,Gradiente=0.;
    double ErrorBalance=0.;
    double ResistenciaPulmonar=RVP,Eyeccion=0.,Deriva=0.,BalanceCiclo=0.,FlujoPulmonar=0.;
};
inline double Cota(double x,double a,double b,double base){
    return !std::isfinite(x)?base:x<a?a:x>b?b:x;
}
inline Mandos Limitar(Mandos x){
    x.Aorta=Cota(x.Aorta,60.,115.,95.);
    x.Diferencia=Cota(x.Diferencia,-45.,30.,0.);
    x.Nativa=Cota(x.Nativa,0.,1.,.15);
    x.Directa=Cota(x.Directa,0.,1.,1.);
    x.Tono=Cota(x.Tono,0.,1.,0.);
    x.Sistole=Cota(x.Sistole,44.,90.,70.);
    x.Auricula=Cota(x.Auricula,8.,18.,8.);
    x.Venosa=Cota(x.Venosa,5.,18.,6.);
    x.Perdida=Cota(x.Perdida,0.,.58,0.);
    x.Carga=Cota(x.Carga,.86,1.18,1.);
    return x;
}
inline Mandos Entre(Mandos a,Mandos b,double f){
    const double t=Cota(f,0.,1.,0.);
    const auto mezcla=[t](double ini,double fin){return ini*(1.-t)+fin*t;};
    return Limitar({mezcla(a.Aorta,b.Aorta),mezcla(a.Diferencia,b.Diferencia),mezcla(a.Nativa,b.Nativa),
        mezcla(a.Directa,b.Directa),mezcla(a.Tono,b.Tono),mezcla(a.Sistole,b.Sistole),
        mezcla(a.Auricula,b.Auricula),mezcla(a.Venosa,b.Venosa),
        b.Acoplar,mezcla(a.Perdida,b.Perdida),mezcla(a.Carga,b.Carga)});
}
inline Lectura Resolver(const Mandos& entradas){
    Lectura r;
    const auto x=Limitar(entradas);r.U=x;
    // A. Modelo local de un tramo cilíndrico ideal a longitud y viscosidad constantes.
    // La fracción de resistencia de ese tramo se eligió para el ejercicio.
    r.Radio=1.-.705*x.Tono;
    const double radio2=r.Radio*r.Radio;
    r.ConductanciaLocal=radio2*radio2;
    r.FactorPuente=1./((1.-FraccionResistencia)+FraccionResistencia/r.ConductanciaLocal);
    // B. Fuentes de presión y ramas en paralelo de la coronaria.
    r.Rama={Cota(x.Aorta+x.Diferencia,0.,135.,x.Aorta),x.Nativa,x.Directa*r.FactorPuente};
    r.Ciclo=Flujo::Resolver(r.Rama,x.Aorta,x.Venosa);
    r.ErrorBalance=r.Ciclo.Media+r.Ciclo.MediaNativa-r.Ciclo.MediaLecho;
    // C. Circulación global cerrada en media. Sin cortocircuitos, ni regurgitación.
    // El caudal de UN injerto no se vuelve el gasto cardíaco.
    r.Gasto=x.Sistole*FC/1000.;
    r.Aporte=r.Gasto*10.*Contenido;
    r.Pulmonar=x.Auricula+RVP*r.Gasto;
    r.Gradiente=x.Aorta-x.Venosa;
    return r;
}
}

