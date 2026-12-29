#pragma once
#include "AstraDibujo.h"
#include "AstraPantalla.h"
namespace AstraMedicionSangre{
    void Construir(FAstraDibujo& e,int32 tema,double frase,double tiempo,FVector& centro,double& alto,double& giro,double& eleva);
    void Panel(FAstraPintor& p,int32 tema,double frase,double x,double y,double w,double h,bool cine);
    void Credito(FAstraPintor& p,int32 tema,double frase,double x,double y,double w,double h);
}
