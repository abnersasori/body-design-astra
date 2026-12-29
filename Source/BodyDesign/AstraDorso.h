#pragma once
#include "AstraLibroFocal.h"

// Se usan los diez componentes precargados del atlas. El comparador solo
// conmuta el material de músculos. La cámara de referencia mantiene su pose.
struct FAstraDorso {
    using A=FAstraAtlas;
    using D=FAstraPerspectiva;
    using P=FAstraPintor;
    using F=FAstraLibroFocal;
    int32 Plano=0,Tejido=-1,Tocado=-1,Antes=-2;
    double Piel=12.,Acercamiento=1.,FOVAnterior=-1.;
    bool Abierto=false,Marco=false,Cuadro=false,Actual=true,Rotulos=true,Enfocar=false;
    TMap<int32,FVector> Puntos;
    TArray<int32> IDs;
    static bool Abrir(A& a,D& d,bool antes=false);
    static bool Filmar(A& a,const FString& ruta,double t);
    static bool Comando(A& a,const FString& q);
    void Camara(A& a,D& d,double dt,double w,double h);
    void Limpiar(A& a);
    void Visibilidad(A& a,D& d);
    void Dibujar(P& p,D& d);
    bool Orden(A& a,D& d,const FString& k,double u);
    bool Tecla(A& a,D& d,const FKey& k);
    bool Rueda(double delta);
    void Marcar(D& d,int32 parte);
    void Centrar(D& d);
    void Prueba(A& a,D& d,int n);
};
