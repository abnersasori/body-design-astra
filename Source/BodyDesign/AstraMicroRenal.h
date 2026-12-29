#pragma once

#include "CoreMinimal.h"

struct FAstraAtlas;
struct FAstraPintor;
struct FAstraLupaRenal;

// Panel de lectura opcional. FAstraAtlas conserva el estado entre repintados.
// El propietario abre y cierra el panel, y conserva el reloj y la voz de la clase.
namespace AstraMicroRenal
{
    void Abrir(FAstraAtlas& Atlas);
    void Pintar(FAstraPintor& Pintor);
    bool Mando(FAstraAtlas& Atlas,const FString& Codigo);
    bool Pulsar(FAstraAtlas& Atlas,const FVector2D& Pos);
    bool Mover(FAstraAtlas& Atlas,const FVector2D& Pos);
    void Soltar(FAstraAtlas& Atlas,const FVector2D& Pos);
    bool Rueda(FAstraAtlas& Atlas,const FVector2D& Pos,double Delta);
}

