#pragma once
#include "CoreMinimal.h"
#include "Async/Future.h"

struct FAstraCamaraLocal {
    bool Iniciar();
    int32 Leer(TArray<FColor>& salida,int32& ancho,int32& alto);
    void Detener();
    ~FAstraCamaraLocal(){Detener();}
private:
    // Estado 0 en espera, 1 imagen, 2 sin cambio, -1 sin acceso.
    TFuture<void> Hilo;
    TAtomic<bool> Parada{false};
    FCriticalSection Seguro;
    int32 Estado=0,W=0,H=0;
    TArray<FColor> Ultima;
    void Procesar();
};

