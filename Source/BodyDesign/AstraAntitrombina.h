#pragma once

#include "AstraDibujo.h"

// PDB 1TB6. E llega ya inicializado desde la vista de Operación.
// Frase es el índice local continuo del nodo heparina, desde 2 hasta antes de 4.
// Devuelve false sin modificar la escena si falta el modelo o no se valida.
namespace AstraAntitrombina
{
    bool Construir(FAstraDibujo& E,double Frase,double Segundos,FVector& CentroCM,
                   double& AltoCM,double& GiroGrados,double& ElevGrados);
}
