#pragma once
#include "AstraProteinas.h"

// El flujo, la historia natural, el contacto molecular y los resultados del ensayo
// corresponden a escalas distintas. No traducir los valores de una escala a otra.
struct FAstraHematologia {
    using L=FAstraProteinas;
    using D=FAstraDibujo;
    using V=FVector;
    using J=AstraDatos::FObjeto;
    using P=FAstraPintor;
    struct FPolimero {
        FString Cadena;
        TArray<V> CA,Ox;
        TArray<double> Helice;
    };
    struct FAtomo {
        V Pos;
        FString Nombre,Cadena,Elemento,Grupo;
        int Residuo;
    };
    struct FTrama {
        double Sigma=0.;
        FString Clase;
        TArray<TArray<V>> Lineas;
    };
    struct FPar {
        int I,Jota;
        double Ang;
    };
    struct FFase {
        double Nivel=0.,Carga=0.,Oclusion=0.,Densidad=0.,Transito=0.,Demora=0.;
        int Medir=0,Estudio=0;
        bool Control=false,Par=false;
        FString Imagen;
    };
    TArray<FPolimero> Cadenas;
    TArray<FAtomo> Atomos;
    TArray<FIntVector> Enlaces;
    TArray<FTrama> Mallas;
    TMap<int,FPar> Pares;
    TArray<FFase> Fases;
    TMap<FString,int32> Fuentes;
    V Centro;
    FFase F;
    double T5=0.,Instante=0.,Seg=0.;
    bool Libre=false;
    int Anterior=INDEX_NONE;
    J Pruebas,Farmaco;
    static double Numero(const J& Obj,const TCHAR* Nombre,double Def=0.);
    bool Leer(L& Guia,const J& Datos);
    bool Coordenadas();
    void Posicion(L& Guia);
    void Componer(L& Guia,FAstraAtlas& A);
    void Cristal(L& Guia,D& E);
    void Dibujar(L& Guia,P& Pincel);
    void Panel(L& Guia,P& Pincel);
    void Imagen(L& Guia,P& Pincel);
    void Medula(L& Guia,D& E);
    void Respuesta(L& Guia,P& Pincel);
    void DatosEnsayo(L& Guia,P& Pincel);
    FString NotaEnsayo()const;
    void Demora(L& Guia,P& Pincel);
    bool Orden(L& Guia,FAstraAtlas& A,const FString& Codigo,double Frac);
    int Referencia(const L& Guia)const;
    FString Explicar(const L& Guia)const;
    bool TresD(const L& Guia)const;
};
void AstraHematieVivo(FAstraDibujo& E,double Nivel,double Carga,double Ocupacion,double Revelar);

