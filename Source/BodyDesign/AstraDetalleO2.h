#pragma once
#include "AstraEnParalelo.h"
struct FAstraDetalleO2 {
    struct FVista;
    TSharedPtr<FVista> Actual;
    int32 Grupo=-1;
    bool Actualizar(FAstraAtlas& A,FAstraParalelo& D);
    void Pintar(FAstraPintor& P,double X,double Y,double An,double Al);
    bool Orden(FAstraAtlas& A,FAstraParalelo& D,const FString& O,double Frac);
    bool Lista() const;
};

