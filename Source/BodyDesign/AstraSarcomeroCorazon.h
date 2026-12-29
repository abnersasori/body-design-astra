#pragma once
#include "AstraLibroFocal.h"

// La frase continua es local al tema (índice desde cero). Reloj es el tiempo
// compartido por el cardiomiocito, antes de aplicar el factor lento de 0,33.
// Sólo consume un dibujo vacío y sólo cuando el recorrido lo requiere.
// El segundo prototipo conserva las coordenadas de textura del sarcolema.
namespace AstraSarcomeroCorazon {
    bool Escena(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,int tema,double frase,double reloj,int estado);
    bool Escena(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,int tema,double frase,double reloj,int estado,TArray<FVector>* reposo);
}

