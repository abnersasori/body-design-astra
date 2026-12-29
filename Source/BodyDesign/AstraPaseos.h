#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;
struct FAstraPerspectiva;
struct FAstraRelato;
// Los tiempos se anclan a la misma locución para el visor y la exportación.
namespace AstraPaseos {
    bool Orden(FAstraAtlas& A,const FString& Codigo);
    void Avanzar(FAstraAtlas& A,double Dt);
    void Cancelar(FAstraAtlas& A);
    void Narrar(FAstraPintor& P,bool Panel,double X,double Y,double An);
    FString Etiqueta(const FAstraPerspectiva& D);
#if !UE_BUILD_SHIPPING
    bool Filmar(FAstraAtlas& A,const FString& Nombre,double Marca);
#endif
}
