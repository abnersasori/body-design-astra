#pragma once
#include "CoreMinimal.h"

struct FAstraAtlas;
struct FAstraPintor;
struct FAstraIndiceGuias;

namespace AstraBuscaTalleres {
    bool Mostrar(FAstraPintor& P);
    bool Mando(FAstraAtlas& A,const FString& Orden);
    bool Activo(const FAstraAtlas& A);
    bool ConRegreso(const FAstraAtlas& A);
    bool RotuloRegreso(FAstraPintor& P);
}

