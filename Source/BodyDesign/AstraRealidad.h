#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"

struct FAstraAtlas;
struct FAstraPintor;

// Reproyección local de superficies tomográficas sobre una tarjeta de sobremesa.
// El modo comienza siempre con una secuencia de prueba creada en memoria.
namespace AstraRealidad {
bool Atajo(FAstraAtlas& A,const FString& orden);
bool Tocar(FAstraAtlas& A,const FString& orden,double parte);
bool Arrastrar(FAstraAtlas& A,FVector2D delta);
bool Pintar(FAstraPintor& P);
bool Tecla(FAstraAtlas& A,const FKey& K);
void AlPulsarCamara(FAstraAtlas& A);
void PrepararGuia(FAstraAtlas& A);
void Actualizar(FAstraAtlas& A,double dt);
void Fin(FAstraAtlas& A);
bool AutoPrueba(const FAstraAtlas& A,bool conCorte);
}

