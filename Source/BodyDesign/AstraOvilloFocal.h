#pragma once
#include "AstraDibujo.h"

// Posiciones y alturas en micrómetros. El llamador se ocupa de la cámara y la escala.
// (−145,0,25) aferente R=11, (−145,0,−25) eferente R=8,5, (145,0,0) proximal R=24.
namespace AstraOvilloFocal
{
    FVector Centro(int Nivel);
    // Parada intermedia en 7,58. Alto 0,115, giro -90 y elevación 72 grados.
    FVector CentroMalla();
    double Alto(int Nivel);
    double Giro(int Nivel);
    double Elevacion(int Nivel);
    void Construir(FAstraDibujo& E,double Nivel,double Tiempo);
    // Lesion recoge la comparación didáctica. 0 conserva la barrera de referencia,
    // 1 muestra cambios asociados a pérdida de proteínas. No es un porcentaje.
    void Construir(FAstraDibujo& E,double Nivel,double Tiempo,double Lesion);
}
