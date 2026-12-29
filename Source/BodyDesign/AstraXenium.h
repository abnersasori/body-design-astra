#pragma once

#include "CoreMinimal.h"

struct FAstraPintor;
struct FAstraEstadoXenium;

// Lector local. Los dos cortes de histología y el campo Xenium son muestras
// independientes. La selección del lector no modifica el atlas ni su cámara.
struct FAstraXenium {
    void Pintar(FAstraPintor& p,double x,double y,double ancho,double alto);
    bool Orden(const FString& codigo,double fraccion);
    bool Rueda(double delta);
    FString Seleccion()const;
    // Invocar al entrar por un acceso directo. "corazon" abre el mapa,
    // "histologia" abre el par de micrografías. La diana se conserva.
    void Muestra(const FString& tipo);
    TFunction<void(FAstraXenium&)> MemoriaDeLectura()const;
private:
    TSharedPtr<FAstraEstadoXenium> Estado;
    FAstraEstadoXenium& Abrir();
};
