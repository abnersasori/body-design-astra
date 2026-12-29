#pragma once
#include "AstraAtlas.h"
#include "AstraContraste.h"

// Los dos paneles se superponen a la clase en curso sin alterar su reloj.
// El modelo de comparación tiene estados independientes del caso que se observa.
struct FAstraRetorno {
    FString Clave;
    int32 Frase=-1;
    double Seg=0.;
    bool Pausa=false;
};
struct FAstraEncuadre {
    TStrongObjectPtr<UTexture2D> Textura;
    FSlateBrush Brocha;
    FString Archivo;
    void Preparar(const FString& Nombre);
    void Pintar(FAstraPintor& P,double X,double Y,double An,double Al);
};
struct FAstraPerspectiva {
    TSharedPtr<struct FAstraParalelo> Paralelos;
    TSharedPtr<struct FAstraLibroFocal> Libro;
    using OBJ=AstraDatos::FObjeto;
    bool Comparando=false,Reanudar=false,Preparado=false,Contexto=true,Reproduce=false;
    bool CapaPrevia=false,Activar=true,Avanza=false;
    int32 Pagina=0,Medida=0,Caso=0,IdPieza=-1,Periodo=-1,Orden=-1;
    FString Id,Aviso;
    OBJ Clases,Zonas,Ficha,Zona,Plano;
    FAstraEncuadre Fotos[2];
    TArray<int32> Solidos;
    double Pos=0.,Destino=0.,Giro=0.,Elevacion=0.,Tiempo=60.,Parcial=0.;
    FVector2D Objetivo=FVector2D::ZeroVector;
    FVector2D Eje=FVector2D::ZeroVector;
    double Radio=0.;
    AstraContraste::FResultado Serie;
    bool Mostrar(FAstraAtlas& A,const FString& Clave,int32 Frase);
    void Detalle(int32 Pag);
    void Ensayo(int32 C);
    FAstraRetorno Retomar;
    TSharedPtr<struct FAstraRelato> Relato;
    TSharedPtr<struct FTejidoAstra> Tejido;
    TSharedPtr<struct FAstraReferencias3D> Referencias;
};

namespace AstraPerspectiva {
    // El rótulo y la apertura de la TC deben resolver la misma pieza y el mismo lado.
    FString EnlaceTC(const FAstraPerspectiva& D);
    bool Orden(FAstraAtlas& A,const FString& O,double Frac=.5);
    bool Comando(FAstraAtlas& A,const FString& K);
    void Tecla(FAstraAtlas& A,const FKey& K);
    void Pintar(FAstraPintor& P);
    void DibujarContraste(FAstraPintor& P,FAstraPerspectiva& D);
    bool Ajustar(FAstraAtlas& A,FAstraPerspectiva& D,const FString& O,double Frac);
    void Movimiento(FAstraAtlas& A,const FString& O,const FVector2D& D);
    void Rueda(FAstraAtlas& A,double Delta);
    bool Ir(FAstraAtlas& A,const FString& Id,int32 Frase=-1,double Segundo=0.,bool Pausa=false,bool Retorno=false);
    void Cerrar(FAstraAtlas& A,bool Continuar=true);
    double Margen(double An);
}

