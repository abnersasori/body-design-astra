#pragma once

#include "CoreMinimal.h"

struct FAstraAtlas;
struct FAstraRedLocal;

// Los Id son los identificadores canónicos de la red, no texto de búsqueda.
// N = 0 abre la ficha o el recorrido desde el principio. N >= 1 elige una frase.
// Una pregunta es una ficha. Su propio campo N señala el paso de la guía.
namespace AstraEnlaceRed
{
    bool Abrir(FAstraAtlas& A, const FAstraRedLocal& Red, const FString& Id, int32 N);
    bool Admite(const FAstraRedLocal& Red, const FString& Id, int32 N);
    FString Aqui(FAstraAtlas& A, const FAstraRedLocal& Red, int32& N);
}
