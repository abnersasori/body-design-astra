#pragma once
#include "AstraDibujo.h"

// Un solo reloj permite avanzar, preguntar, comparar, repetir y rebobinar de forma determinista.
// Posiciones geométricas en cm del atlas. En la voz los ordinales comienzan en 1.
namespace AstraQuirofano {
inline constexpr int Total=81;
inline constexpr int Inicios[]={0,6,13,20,25,31,40,47,54,61,69,72,79};
inline constexpr int Grupos=UE_ARRAY_COUNT(Inicios);
inline constexpr int Plano(int f){int k=0;while(k+1<Grupos&&f>=Inicios[k+1])++k;return k;}
inline constexpr int Limite(int k){return k+1<Grupos?Inicios[k+1]:Total;}
inline constexpr bool Foto(int n){return n==23||n==36||n==43||(n>=75&&n<=78);}
inline constexpr bool Datos(int n){return n==16||n==17||n==18||(n>=54&&n<=58)||n==60||(n>=61&&n<=65)||n==70||n==71;}
inline constexpr int Laboratorio[]={0,1,1,1,0,0,1,1,3,3,3,3,3,3,3,3,3,3,3,3,0,1,3,3,0,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,3,3,3,1,3,3,3,2,5,6,8,8,8,9,9,13,14,7,15,10,22,16,17,19,20,23,25,26,26,27,28,29,4,2,2,2,1,4,4,31,31};
static_assert(UE_ARRAY_COUNT(Laboratorio)==Total);
struct Relacion{int32 A=-1,B=-1;FString Verbo;};
struct Nodo{
    FString Id,Titulo,Clave,Pregunta,Grupo,Tipo;
    FString Termino,PreguntaInicial,Explicacion,CitaInicial;
    TArray<FString> Organos,Fuentes,Urls;
    TArray<Relacion> Arcos;
};
struct Etiqueta{
    FVector Punto;FString Texto;uint32 Color;double Tam;int32 Alineacion;
};
struct Toma{
    TArray<Etiqueta> Nombres;
    TArray<FVector> Puntos;
    TArray<FVector2D> Imagen;
    void Inicia(){Nombres.Reset();Puntos.Reset();Imagen.Reset();}
    void Texto(FVector p,const FString& s,uint32 c=0xE7FCFF,double tam=16.,int32 al=1){Nombres.Add(Etiqueta{p,s,c,tam,al});}
};
struct Sala{
    TArray<Nodo> Nodos;
    Toma Vista;
    bool VolverSonido=false,DesdeLaboratorio=false;
    int32 Grupo=-1,Origen=-1,Pagina=0;
    TArray<double> Rastro;
    double Regreso=-1.;
    void Inicia(){Vista.Inicia();Grupo=Origen=-1;Pagina=0;VolverSonido=DesdeLaboratorio=false;Rastro.Reset();Regreso=-1.;}
};
inline constexpr int Tramos[]={0,4,8,13,16,19,23};
void Trayecto(FAstraDibujo& e,int n,double u,double t,FVector& centro,double& alto,double& giro,double& eleva);
void Construir(FAstraDibujo& e,int n,double u,double t,FVector& centro,double& alto,double& giro,double& eleva,Toma& q);
}

