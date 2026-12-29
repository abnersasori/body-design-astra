#pragma once
#include "AstraAtlas.h"

// Se guarda el estado de la guía y se conserva la pregunta del gráfico.
// El estudio publicado y el paciente simulado son referencias independientes.
struct FAstraEvidencia {
    AstraDatos::FObjeto Datos;
    TWeakPtr<struct FAstraTaller> Guia;
    bool Continuar=false,Copiado=false;
    int32 Pagina=0;
    static bool Pulsar(FAstraAtlas&,FVector2D);
    static bool Tecla(FAstraAtlas&,FKey);
    static bool Orden(FAstraAtlas&,const FString&);
    static void Dibujar(FAstraPintor&);
    static FString Titulo(const FAstraAtlas&);
};
