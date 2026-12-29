#pragma once
#include "AstraViajeOxigeno.h"
namespace AstraHistologiaO2 {
    using A=FAstraAtlas;
    using Viaje=FAstraViajeOxigeno;
    using D=FAstraParalelo;
    void Perfusion(Viaje&,A&,D&,int);
    void Coroides(Viaje&,A&,D&,int);
    void Vellosidad(Viaje&,A&,D&,int);
    void Pulpa(Viaje&,A&,D&,int);
    void Esteroide(Viaje&,A&,D&,int);
    void Colageno(Viaje&,A&,D&,int);
    void Lector(Viaje&,A&,D&,int);
}

