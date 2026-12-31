#pragma once
#include "AstraPresionAbdominal.h"
namespace AstraQuirofano {
namespace Sim=AstraPresionAbdominal;
struct Aliento {
    int Toma=0;double Fase=0.,Estrecho=0.,Carga=0.;
    bool Ensayo=false;
    Sim::Punto Pulso;
    double Presion()const{return Sim::Curva(Pulso,Fase);}
    double Volumen()const{return Sim::Respirar(Fase*4.5).Expansion;}
};
inline Aliento Medir(int n,double u,double t){
    Aliento z;
    z.Toma=n>=71?3:n>=70?2:n>=60?1:0;
    z.Ensayo=n>=61&&n<=65;z.Fase=Sim::Respirar(t).Fase;
    // La frase sigue la entrada, la pausa y la salida de una sola respiración lenta.
    if(n==52)z.Fase=.42*Sim::Rampa(u,.01,.429)+.17*Sim::Rampa(u,.429,.551)+.406*Sim::Rampa(u,.551,.99);
    if(n==54)z.Fase=.420*Sim::Rampa(u,.06,.79);
    if(n==55)z.Fase=.420+.032*Sim::Rampa(u,.04,.64);
    if(n==56)z.Fase=.452+.132*Sim::Rampa(u,.05,.85);
    if(n==58||n==60||n==70)z.Fase=.420*Sim::Rampa(u,.05,.36)+.125*Sim::Rampa(u,.41,.8);
    if(n==62)z.Estrecho=Sim::Rampa(u,.04,.43);
    if(n==63)z.Estrecho=1.-Sim::Rampa(u,.11,.81);
    if(n==64)z.Carga=Sim::Rampa(u,.14,.59);
    if(n==65)z.Carga=1.;
    if(z.Ensayo)z.Fase=n==63?.58-.54*Sim::Rampa(u,.04,.89):n==61?.42:.42*Sim::Rampa(u,.02,.49)+.15*Sim::Rampa(u,.51,.85);
    z.Pulso=z.Ensayo?(n==61?Sim::Registro(1):Sim::Hipotesis(z.Carga>0.?1.:0.,z.Carga+z.Estrecho)):Sim::Registro(z.Toma);
    return z;
}
}

