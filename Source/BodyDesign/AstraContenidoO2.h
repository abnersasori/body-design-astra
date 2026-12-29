#pragma once
#include "AstraLibroFocal.h"

namespace AstraContenidoO2 {
    // Comparte los datos de 2DN1 con la ruta del eritrocito. Unidades de cámara en µm.
    bool Escena(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double frase,double reloj,double saturacion);
}
