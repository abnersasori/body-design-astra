#pragma once
#include "AstraDibujo.h"

namespace AstraRinonFocal {
    bool Listo();
    // Los centros se expresan siempre en el sistema del atlas, en cm.
    FVector Centro(bool Izq,int Nivel);
    FVector Polo(bool Izq);
    double Alto(int Nivel);
    double Giro(int Nivel);
    double Elevacion(int Nivel);
    void Construir(FAstraDibujo& E,bool Izq,double Nivel,double T,int Detalle,double Lesion);
    void Contorno(bool Izq,TArray<FVector2D>& Borde,FVector2D& Sitio);
}
