#pragma once
#include "AstraDibujo.h"

// Todos los puntos se expresan en cm absolutos del mismo atlas.
// -1 es una vista independiente del quiasma. 0..7 son reversibles.
namespace AstraOjoFocal
{
    FVector Centro(int Nivel);
    double Alto(int Nivel);
    double Giro(int Nivel);
    double Elevacion(int Nivel);
    FVector Retina();
    void Construir(FAstraDibujo& E, double Nivel, double Tiempo);

    // La precarga es opcional. La primera llamada a Construir también inicializa los datos.
    bool Preparado();
    int IdRotulo(int Nivel, const FString& Nombre);

    // Nivel 7. Tiempo es el reloj de la escena, en segundos. El bucle de
    // 24 s compara dos estructuras. No reproduce la cinética de la reacción.
    bool RodopsinaLista();
    int Fase(double Tiempo);
    double InicioFase(int Indice);
    FString TituloFase(double Tiempo);
    FString LeyendaFase(double Tiempo);
    FVector CentroFase(double Tiempo);
    double AltoFase(double Tiempo);
}

