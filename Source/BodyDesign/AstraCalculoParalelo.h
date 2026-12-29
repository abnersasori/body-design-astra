#pragma once
#include "CoreMinimal.h"

struct FAstraPintor;

// Panel de lectura dentro de Sistemas en paralelo. No modifica el reloj de la simulación.
struct FAstraCalculoParalelo
{
    bool Abrir(const FString& PinInicial);
    void Pintar(FAstraPintor& P);
    bool Orden(const FString& Codigo,double Frac);
    void Rueda(double Delta);
    FString Pin()const;
    FString Ruta()const;
    int32 Variables()const {return Nodos.Num();}
    int32 Enlaces()const {return Aristas.Num();}

private:
    struct FBloque
    {
        FString Titulo;
        TArray<int32> Miembros;
    };
    struct FVariable
    {
        FString Clave,Nombre,Breve,Lectura,Unidad,Medida,Tipo,Regla,Memoria,Lineas;
        FString Destino,Clase,Apoyo;
        int32 Grupo=INDEX_NONE,Nivel=INDEX_NONE;
        TArray<int32> Entran,Salen;
    };
    struct FConexion
    {
        FString Id,Lectura;
        int32 Desde=INDEX_NONE,Hasta=INDEX_NONE;
        bool Previa=false;
    };
    struct FVisita
    {
        int32 Nodo=INDEX_NONE,Nexo=INDEX_NONE;
        bool ComoEntrada=true;
    };
    TArray<FBloque> Grupos;
    TArray<FVariable> Nodos;
    TArray<FConexion> Aristas;
    TArray<FVisita> Pasado,Futuro;
    FVisita Actual;
    int32 Origen=INDEX_NONE,GrupoVisible=INDEX_NONE;
    bool VerGrupos=true,EsperarMovimiento=true;
    FVector2D UltimoCursor=FVector2D(-1000.,-1000.);
    bool Cargar();
    int32 Buscar(const FString& Clave)const;
    void Visitar(int32 Nodo,int32 Nexo=INDEX_NONE,bool ComoEntrada=true);
    void Recorrer(bool Adelante);
    void Desplazar(int32 Sentido);
    void Indice(FAstraPintor& P,double X,double Y,double Ancho);
    void Ficha(FAstraPintor& P,double X,double Y,double Ancho);
    void Ramal(FAstraPintor& P,double X,double Y,double Ancho,bool Entradas,FVisita& Destacada);
    void Tiempo(FAstraPintor& P,double X,double Y,double Ancho,const FVisita& Destacada);
};

