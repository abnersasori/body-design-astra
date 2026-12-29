#pragma once
#include "AstraDibujo.h"

namespace AstraCanalCOX
{
    // Frase local en [2,4). Centro y alto en cm, giro y elevación en grados.
    // El anfitrión prepara e.Inicia() y aplica su escala de escena microscópica.
    void Construir(FAstraDibujo& e, double frase, double segundos, FVector& centro,
                   double& alto, double& giro, double& eleva);
}
