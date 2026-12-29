#pragma once
#include "AstraDibujo.h"

// Ref. 7LLL. El dibujo y la cámara usan centímetros de escena.
// La ampliación de esta vista es 10 cm virtuales por nanómetro del modelo.
// 0 entorno de membrana, 1 receptor y péptido, 2 vecindad de dos residuos.
namespace AstraReceptorGLP
{
    void Construir(FAstraDibujo& E,double Segundos,int Vista);
    FVector Centro(int Vista);
    double Alto(int Vista);
    double Giro(int Vista);
    double Elevacion(int Vista);
}

