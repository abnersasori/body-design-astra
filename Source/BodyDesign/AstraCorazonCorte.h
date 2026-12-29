#pragma once
#include "AstraDibujo.h"
#include "AstraLatido.h"

struct FAstraMallaLatido;
struct FAstraCorazonCorte {
    TSharedPtr<FAstraMallaLatido> Forma;
    TSharedPtr<AstraLatido::Ciclo> Modelo;
    TArray<int32> Identidad;
    TArray<FVector> Reposo;
    TArray<FVector> Senal;
    TArray<FVector> SenalRamas;
    double Estado=-1.,Resistencia=-1.,Aire=-1.,T=0.,Contraccion=0.,ContraccionA=0.;
    int32 Plano=1,Selec=0;
    bool Posterior=false;
    bool Cargar();
    void Resolver(double Dano=0.,double Carga=1.,double Saturacion=.98);
    void Construir(FAstraDibujo& e,double segundos,int plano,bool exterior,bool grandes,bool impulso,bool trayecto,int seleccionado=0);
    void Rotulos(FAstraDibujo& e);
    void MitralPosterior(FAstraDibujo& e,double segundos);
    int Fase()const;
    static FString Nombre(int paso);
    static FVector Centro(int plano);
    static double Alto(int plano);
    static double Giro(int plano);
    static double Elevacion(int plano);
    static FVector PuntoAnatomico(int id);
    static FVector Posicion(double x,double y,double d);
    FVector Actual(FVector v)const;
    static FVector HaciaPlano(FVector v);
    FVector RotuloReal(int id,FVector cerca)const;
    double Abertura(int n)const;
    bool ParcheMitral(FVector& centro,FVector& normal)const;
};
