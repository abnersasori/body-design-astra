#pragma once
#include "AstraDibujo.h"

// Anatomía celular. Todas las posiciones y la altura de pantalla están en µm.
// Orden recomendado 0 cardiomiocito, 3 túbulo T, 1 díada, 2 canal CaV1.2, 4 filtro.
// El reloj de simulación se comparte con el corazón de la vista general.
namespace AstraCanalCardiaco
{
    FVector Centro(int Vista);
    double Alto(int Vista);
    double Giro(int Vista);
    double Elevacion(int Vista);
    // Exterior e Interior son concentraciones libres de Ca²⁺ en mmol/L.
    // Los estados 0, 1 y 2 son reposo, latido normal e isquemia ilustrativa.
    // Los modelos PDB conservan la conformación cerrada en los tres estados.
    void Construir(FAstraDibujo& E,double Segundos,int Vista,double Exterior,double Interior,int Estado,TArray<FVector>* reposo=nullptr);
    double Escala(double Segundos,int Estado,double X=0.);
    FVector Deformar(FVector P,double Segundos,int Estado,bool mio=false);
}
