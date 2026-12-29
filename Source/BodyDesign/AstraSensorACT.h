#pragma once
#include "CoreMinimal.h"
struct FAstraDibujo;
struct FAstraPintor;

// Un único reloj del relato. El ángulo compartido gobierna el tubo, el
// atrapamiento del imán, su posición y la lectura. No equivale a segundos de ACT.
namespace AstraSensorACT {
struct Estado {
    double Tubo,Iman,Fibrina,Progreso;
    bool Corriendo,Detectado;
};
inline int Grupo(double frase){return frase<2.?0:frase<4.?1:frase<7.?2:0;}
inline Estado En(double frase){
    const double q=FMath::Clamp(frase-5.,0.,1.);
    const double captura=.29,fin=.699;
    // Al quedar atrapado, el imán acompaña el giro del tubo. Se detienen
    // al alcanzar el extremo ilustrado del intervalo. Sin umbrales clínicos.
    const double avance=FMath::Clamp((q-captura)/(fin-captura),0.,1.);
    const double giro=.5*UE_DOUBLE_PI/(fin-captura);
    return {giro*(FMath::Min(frase-5.,fin)-captura),.5*UE_DOUBLE_PI*avance,
            FMath::SmoothStep(.067,captura+.07,q),FMath::Min(1.,q/fin),frase>=5.&&q<fin,q<fin};
}
void Construir(FAstraDibujo& e,double frase,FVector& centro,double& alto,double& giro,double& eleva);
void Panel(FAstraPintor& p,double x,double y,double w,double h,double frase);
}
