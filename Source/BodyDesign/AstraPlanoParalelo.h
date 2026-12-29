#pragma once

#include "CoreMinimal.h"

struct FAstraPintor;

// Ventana interna de Sistemas en paralelo. Se llama desde el hilo de juego.
// El sonido y el reloj pertenecen a la clase. La ventana sólo sigue su fase.
struct FAstraPlanoParalelo
{
    void Preparar(int32 PasoGlobalUno,double Fase);
    void Pintar(FAstraPintor& P,double X,double Y,double An,double Al);
    bool Listo()const;
    int32 Indice()const;    // Fotograma actual desde cero. INDEX_NONE si no puede mostrarse.
    int32 Cantidad()const;  // Cero sin plano. Uno para una foto de revisión.
    void Soltar();

private:
    struct FEstado;
    TSharedPtr<FEstado> Estado;
};

