#pragma once
#include "AstraDibujo.h"

// Escena local sobre el mismo hombro de la placa de AstraCoronariaFocal.
// Espacio del atlas en cm y FVector de doble precisión. Ver Integración.md.
namespace AstraHemostasia {
    FVector Centro(int32 Etapa);
    double Alto(int32 Etapa);
    double Giro(int32 Etapa);
    double Elevacion(int32 Etapa);
    // Tema = índice del curso (73 a 79 o 83). Frase empieza en cero y
    // su fracción indica el avance de la voz. Instante y BloqueoCOX
    // se pasan a Construir junto con Tema y Frase, sin guardar estado.
    void Guiar(int32 Tema,double Frase,double Segundos,FVector& CentroAtlas,
               double& AltoCm,double& GiroGrados,double& ElevacionGrados,
               double& Instante,double& BloqueoCOX);
    // Segundos desde la entrada a la etapa. CampoMicras es la altura
    // interpolada del visor en micrómetros, 0 usa el valor de la etapa.
    // BloqueoCOX sólo atenúa la señal ilustrativa de TXA2 en la etapa 2.
    void Construir(FAstraDibujo& E,double Segundos,int32 Etapa,
                   double BloqueoCOX=0.,double CampoMicras=0.,
                   int32 Tema=-1,double Frase=-1.);
}
