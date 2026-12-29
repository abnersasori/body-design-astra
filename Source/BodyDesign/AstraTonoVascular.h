#pragma once
#include "AstraDibujo.h"

namespace AstraTonoVascular
{
    // U es la posición local [0,1] dentro de cada fase. El anfitrión inicia el dibujo.
    // 0 arteria en espasmo -> célula. 1 vía molecular. 2 relajación -> luz distendida.
    // 3 lectura en el mismo corte medio. U=0 contraído y U=1 relajado, sin escala individual.
    // Coordenadas en centímetros y cámara en grados. Modelo educativo sin ajuste a un paciente.
    void Construir(FAstraDibujo& E,int32 Fase,double U,double Segundos,FVector& CentroCM,
        double& AltoCM,double& GiroGrados,double& ElevGrados);
}
