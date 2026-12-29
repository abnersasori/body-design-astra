#pragma once
#include "AstraLibroFocal.h"

namespace AstraBarreraEntrada {
    // Corte alveolocapilar didáctico. El campo vertical y las posiciones usan µm.
    // El intervalo [9.26,11.34] enlaza la micro-TC con AstraContenidoO2 (7.48).
    void Construir(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double f,double reloj);
    // Dos flujos netos opuestos en una sola sección, sin inferir concentraciones.
    void Intercambio(FAstraDibujo& e,FAstraLibroFocal::FDestino& cam,double f,double reloj);
}
