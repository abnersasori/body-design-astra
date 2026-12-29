#pragma once

#include "AstraLibroFocal.h"

// CTR2. Coordenadas locales en µm. El atlas conserva el control de la cámara,
// la proyección de los rótulos y la escala física del encuadre principal.
namespace AstraAcinoEntrada
{
    bool Construir(FAstraAtlas& a, FAstraDibujo& e, FAstraLibroFocal::FDestino& cam, double f);
    void Superponer(FAstraPintor& p, double x, double y, double w, double h, double f);
}
