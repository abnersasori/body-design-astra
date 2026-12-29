#pragma once
#include "CoreMinimal.h"

struct FAstraPintor;
struct FAstraEstadoECG;

// ECG abierto independiente del atlas y de toda simulación. Carga diferida,
// una sola vez por lector. Etapas 0..9. La guía depende de la frase local.
struct FAstraECG {
    void Pintar(FAstraPintor& p,double x,double y,double ancho,double alto);
    bool Orden(const FString& codigo,double fraccion);
    bool Rueda(double delta);
    FString Seleccion()const;
    void Etapa(int32 k);
    int32 PasoActual()const;
    // Índice local desde cero más el avance dentro de esa frase.
    void Guiar(double fraseContinua);
    void Manual();

    // Piel del atlas en cm, sin separación visual. RA, LA, RL, LL, V1 ... V6.
    // Ilustración anatómica de referencia. Posiciones ajenas al participante.
    static FVector Electrodo(int32 indice);
    static FVector NormalElectrodo(int32 indice);
    static FString NombreElectrodo(int32 indice);
    static FString ReferenciaElectrodo(int32 indice);
    int32 ElectrodoActivo()const; // -1 si no se está estudiando un contacto.
    TFunction<void(FAstraECG&)> MemoriaDeLectura()const;
private:
    TSharedPtr<FAstraEstadoECG> Estado;
    FAstraEstadoECG& Abrir();
};
