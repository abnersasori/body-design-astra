#pragma once
#include "AstraDibujo.h"

// Suplemento gráfico a partir de BodyParts3D 3.0, registrado sobre el atlas 4.0.
// Las coordenadas están en cm de Unreal y pertenecen exclusivamente a la postura de reposo.
// Disponible no abre ventanas ni crea actores. Si falta el archivo, Construir no añade caras.
namespace AstraDorsal
{
    bool Disponible();
    FVector Ancla(bool Izquierdo);
    FVector Normal(bool Izquierdo);
    void Construir(FAstraDibujo& E, bool Izquierdo, bool Derecho);
}
