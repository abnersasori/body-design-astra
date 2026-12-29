#pragma once
#include "AstraCoronariaFocal.h"

class UTexture2D;

namespace AstraCoronariaFocal
{
    // 0 = casquete, 76 µm distal al ancla. +1 = 500 µm proximal. −1 = 500 µm distal.
    // Las vistas sintéticas comparten campo cuadrado de 3,5 mm. Se regeneran por centésimas de etapa.
    UTexture2D* OCTModelo(double Isquemia,int32 Plano=0);
    UTexture2D* OCTAnatomia(double Isquemia,int32 Plano=0);
    // Marca el plano transversal en el vaso ya abierto de los niveles 2 y 3.
    void MarcarPlanoOCT(FAstraDibujo& E,int32 Plano=0);

    // Figura íntegra de Sheng et al. CC BY 4.0. El HUD debe identificar su procedencia.
    UTexture2D* OCTReferencia();
    // Si no hay espacio para una sonda virtual, el trazado óptico se omite. Anatomía sigue disponible.
    bool OCTLegible(double Isquemia,int32 Plano=0);
}
