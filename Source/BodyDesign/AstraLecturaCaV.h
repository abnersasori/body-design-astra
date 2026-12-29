#pragma once
#include "AstraLibroFocal.h"

// Plano 1030. La parte decimal sigue el tiempo local de cada frase.
// Si la vista no tiene un inserto, Escena devuelve false sin modificar e ni cam.
// Los dos textos devuelven una cadena vacía en ese caso.
namespace AstraLecturaCaV {
    bool Escena(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double frase,double reloj);
    FString Titulo(double frase);
    FString Explicar(double frase);
}

