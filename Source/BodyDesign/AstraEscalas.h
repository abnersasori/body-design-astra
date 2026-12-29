#pragma once
#include "AstraEnParalelo.h"

struct FAstraOrigenParalelo {
    TArray<FAstraParalelo::FRegreso> Viaje;
};
namespace AstraEscalas{
    bool Inspeccion(FAstraParalelo& D,FAstraPintor& P,double X,double Y,double An,double Al);
    bool AdmiteFoco(const FAstraParalelo& D);
    bool Elegir(FAstraAtlas& A,FAstraParalelo& D,const FString& O);
    bool BajoCursor(FAstraAtlas& A,FAstraParalelo& D,FVector2D Mouse);
    void Encuadrar(FAstraAtlas& A,FAstraParalelo& D,double Dt);
    void Visitar(FAstraAtlas& A,FAstraParalelo& D,int Index,int Paso,bool Correr);
    void Iniciar(FAstraAtlas& A,bool Diagnostico,const FString& Tema={});
    bool Retornar(FAstraAtlas& A);
    void Guardar(const FAstraParalelo& D,FAstraParalelo::FRegreso& V);
    void Restaurar(FAstraAtlas& A,FAstraParalelo& D,const FAstraParalelo::FRegreso& V);
    bool Orden(FAstraAtlas& A,FAstraParalelo& D,const FString& O);
    void Mostrar(FAstraParalelo& D,FAstraPintor& P);
    void Reto(FAstraParalelo& D,FAstraPintor& P);
    FString TemaActual(const FAstraParalelo& D);
}
