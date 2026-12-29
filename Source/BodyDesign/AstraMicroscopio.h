#pragma once
#include "CoreMinimal.h"

struct FAstraDibujo;
struct FAstraPintor;
struct FAstraConfocalDatos;
struct FAstraMicroscopio {
    TSharedPtr<FAstraConfocalDatos> Datos;
    int32 Serie=160129,Z=152,Modo=0,Tipo=0,PasoActual=-1;
    bool Regiones=false,Contorno=true,Vecindad=false,Automatico=false,Medir=false,Enfocar=false,Errores=false,NoDisponible=false;
    double Barrido=0.,Contraste=1.,Ampliacion=1.,Fase=0.;
    // Estado ligero del visor. Se puede copiar en el historial sin duplicar imágenes.
    double FraseMicro=-1.,GiroMicro=-70.,ElevMicro=12.;
    FVector2D PuntoMicro=FVector2D(-1.e5,-1.e5);
    void Dirigir(double frase);
    void Enmarcar(const FVector& eje,const FVector& der,const FVector& arr,
        double focal,double w,double h,double px,double py,double ancho,double alto,double aumento,
        FVector& centro,double& campo);
    bool Abrir(int32 numero=160129);
    void Etapa(int paso,double fase=0.);
    void Construir(FAstraDibujo& e,double dt);
    void Pintar(FAstraPintor& p,double x,double y,double ancho,double alto);
    bool Orden(const FString& codigo,double fraccion);
    bool Rueda(double delta);
    FVector Centro()const;
    double Alto()const;
    double Giro()const;
    double Elevacion()const;
    static double FraccionX(){return .206;}
    static double FraccionY(){return .473;}
    FString Seleccion()const;
};
