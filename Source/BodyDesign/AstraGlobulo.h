// Anatomy Astra · Hemoglobina y fabricación de ATP sintasa. Sin estado mundial compartido.
#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;

struct FAstraGlobulo final
{
    FAstraGlobulo() = default;
    ~FAstraGlobulo();
    FAstraGlobulo(const FAstraGlobulo&) = delete;
    FAstraGlobulo& operator=(const FAstraGlobulo&) = delete;

    // Oxígeno 31 a 50 o metabolismo 109 a 113. Progreso pertenece sólo a la escena, Segundo a la locución.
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

