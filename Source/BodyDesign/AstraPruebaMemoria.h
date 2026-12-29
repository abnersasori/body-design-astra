#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
namespace AstraPruebaMemoria {
bool Verificar(FAstraAtlas& a,int32 paso,TFunctionRef<void(bool,const FString&)> constatar,TFunctionRef<void(const FString&)> captura);
}

