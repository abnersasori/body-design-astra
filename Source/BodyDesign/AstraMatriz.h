// Anatomy Astra · Escena local de metabolismo y cadena respiratoria. Sin estado mundial compartido.
#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;

struct FAstraMatriz final
{
    FAstraMatriz() = default;
    ~FAstraMatriz();
    FAstraMatriz(const FAstraMatriz&) = delete;
    FAstraMatriz& operator=(const FAstraMatriz&) = delete;

    // Paso empieza en 1. Progreso pertenece sólo a la escena, Segundo a la locución.
    void Actualizar(FAstraAtlas& A,const FString& Fase,const FString& Ruta,
        int32 Paso,double Segundo,double Progreso,double Giro,double Eleva,double Zoom);
    // X,Y,An,Al son el rectángulo del panel derecho. Las guías 3D usan el izquierdo.
    void Pintar(FAstraPintor& P,double X,double Y,double An,double Al);
    bool Orden(const FString& O,double Frac);
    bool Lista() const;
private:
    struct FEstado;
    TSharedPtr<FEstado> Estado;
};



