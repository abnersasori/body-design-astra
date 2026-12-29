#pragma once
#include "AstraLibroFocal.h"

// Escala del canal en micrómetros. El archivo describe dos muestras distintas en nm.
namespace AstraRelajacion {
    bool Escena(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double frase,double reloj);
    FString Titulo(double frase);
    FString Explicar(double frase);
}
