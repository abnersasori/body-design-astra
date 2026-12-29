#pragma once
#include "AstraDibujo.h"

// Coordenadas del atlas en cm. +X es la izquierda del paciente, +Y anterior,
// +Z superior. Desde atrás, la izquierda del paciente queda a la izquierda.
// 0 superior izquierda, 1 inferior izquierda, 2 superior derecha, 3 inferior derecha.
namespace AstraVenasPulmonares
{
    FVector Centro(int Vista,int Seleccion=1);
    double Alto(int Vista,int Seleccion=1);
    double Giro(int Vista,int Seleccion=1);
    double Elevacion(int Vista,int Seleccion=1);
    void Guiar(FAstraDibujo& E,int NivelActual,double Frase,double Segundos,FVector& CentroCamara,double& AltoCamara,double& GiroCamara,double& ElevacionCamara);
    void AcompanamientoArterial(FAstraDibujo& E,double Frase,FVector& CentroCamara,double& AltoCamara,double& GiroCamara,double& ElevacionCamara);
    void Construir(FAstraDibujo& E,double Vista,double Segundos,int Seleccion);
}
