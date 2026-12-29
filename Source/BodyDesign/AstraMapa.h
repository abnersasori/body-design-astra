#pragma once
#include "CoreMinimal.h"
struct FAstraAtlas;
struct FAstraPintor;
struct FAstraMapa {
    double Actual=0.,Destino=-1.,TBase=0.;
    int32 N=-1;
    bool Guiado=false,EsFoto=false;
    bool Disponible()const{return N>0;}
    void Iniciar(FAstraAtlas& A);
    void Avanzar(FAstraAtlas& A,double dt);
    void Soltar(FAstraAtlas& A,bool Reubicar);
    bool Solicitar(FAstraAtlas& A,double Nivel);
    bool Rueda(FAstraAtlas& A,double Delta);
    bool Mando(FAstraAtlas& A,const FString& Orden,double Frac);
    bool Dibujar(FAstraAtlas& A);
    void Pintar(FAstraPintor& P,double Iz,double Arr,double An,double Ab);
};
void AstraViaPulmon(FAstraAtlas& A,double Nivel);
void AstraViaRenal(FAstraAtlas& A,double Nivel);
void AstraViaCardio(FAstraAtlas& A,double Nivel);
void AstraViaMusculo(struct FAstraDibujo& E,double Nivel);
void AstraNutrientes(FAstraAtlas& A,double S);
void AstraProteina(FAstraAtlas& A);
void AstraLectura(FAstraPintor& P,double Iz,double T,double An,double B);

