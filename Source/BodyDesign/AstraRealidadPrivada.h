#pragma once
#include "AstraRealidad.h"
#include "AstraAtlas.h"
#include "AstraCamaraLocal.h"
#include "AstraMarcador.h"

struct FMarcaRA {
    float X=0,Y=0,Inversa=0,Luz=0,Brillo=0,Z=0;
};
struct FAstraMesaRA {
    using V=FVector;
    FString Previo;
    bool EnPausa=false,Entorno=false,Seccion=false,Pedir=false,Detenido=false,Mostrar=true;
    bool Localizado=false,Alerta=false,Renovar=true,Rotulos=true;
    int32 ID=0,W=1280,H=720,Estado=0,Corte=0,Primero=0,Ultimo=0,Pixeles=0,PixCorte=0;
    double Reloj=0.,Acumulado=0.,Campo=62.,Focal=0.,Giro=0.,Cabeceo=8.,Zoom=1.,InicioSinSenal=0.;
    FAstraPostura Marco;
    TUniquePtr<FAstraCamaraLocal> Origen;
    TArray<FColor> Fondo,Compuesta;
    TStrongObjectPtr<UTexture2D> Textura;
    FSlateBrush Pincel;
    TArray<FMarcaRA> Mapa;
    TArray<float> Z;
    TArray<int32> Piezas;
    int32 IndiceCPU=0,Maximo=0,PrimeraCota=0;
    TArray<int32> Conteos;
    V O{0.,0.,0.},I{0.,0.,0.},J{0.,0.,0.},K{0.,0.,0.},Medio{0.,0.,0.},Caja{0.,0.,0.};
    double Escala=1.,Altura=0.;
    FVector2D Ancla{-1.,-1.};
    FString Aviso;
    void Elegir(FAstraAtlas& A,int32 num,bool mantener=false);
    void Limites(FAstraAtlas& A);
    void Regresar(FAstraAtlas& A,bool saltar);
    void PintarModelo(FAstraAtlas& A);
    void Superficie(const AstraDatos::FPiezaTC& P,bool Principal);
    void Tomografia(FAstraAtlas& A);
    void Enviar();
    V Lugar(V p)const{return O+I*p.X+J*p.Y+K*p.Z;}
    V Punto(V p)const{return Lugar((p-Medio)*Escala);}
    FVector2D Pantalla(V a)const{
        if(a.Z<.03)return FVector2D(-1.,-1.);
        return {W*.5+Focal*a.X/a.Z,H*.5+Focal*a.Y/a.Z};
    }
};
