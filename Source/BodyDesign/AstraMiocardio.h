#pragma once
#include "AstraLibroFocal.h"

struct FAstraCorazonCorte;
namespace AstraMiocardio {
    void Pared(FAstraDibujo& e,FAstraCorazonCorte& corte,FAstraLibroFocal::FDestino& cam,double tiempo,double fase);
    void Celula(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double t,double frase,bool mostrar,int estado,TArray<FVector>& reposo);
}
