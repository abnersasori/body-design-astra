// Anatomy Astra · Del gastrocnemio al mecanismo de contracción. Sin estado mundial compartido.
#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;

struct FAstraContraccion final
{
    FAstraContraccion() = default;
    ~FAstraContraccion();
    FAstraContraccion(const FAstraContraccion&) = delete;
    FAstraContraccion& operator=(const FAstraContraccion&) = delete;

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

