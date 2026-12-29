#pragma once
#include "AstraRedLocal.h"
#include "InputCoreTypes.h"

struct FAstraAtlas;
struct FAstraPintor;
struct FAstraCaminos {
    using FResultado=FAstraRedLocal::FResultado;
    using FNodo=FAstraRedLocal::FNodo;
    using FPaso=FAstraRedLocal::FPaso;
    struct FPos {
        FString Id;
        int32 Paso=0;
        int32 Hoja=0;
        int32 Pag=0;
        int32 Resalte=INDEX_NONE;
        bool CitasDelVinculo=false;
    };
    FAstraRedLocal Red;
    bool Abierta=false,Teclado=false,Reanudar=false,VerConsulta=false;
    bool Ordenada=false,SoloEstructuras=false;
    FString Inicio,Consulta,Ultima,Fijado,Aviso,Tipo;
    int32 FraseInicial=0,PagBus=0,Marca=0,PagRutas=0;
    FPos Pos;
    TArray<FPos> Atras,Adelante;
    TArray<FResultado> Lista;
    TArray<int32> Vinculos,Camino;
    TArray<FString> Historia;
    TArray<FString> Trayecto;
    TArray<int32> Referencias;
    TArray<int32> FrasesConFuente;
    TArray<FString> Busquedas;
    TWeakObjectPtr<class UAudioComponent> Voz;
    int CantFuentes() const;
    void Ver(const FString& Id,int32 Paso=0,int32 Hoja=0,bool Anotar=true);
    void ConsultaNueva(const FString& Q);
    void Actualizar();
    void HallarCamino();
    void Restaurar(FAstraAtlas&);
    bool Ejecutar(FAstraAtlas&,const FString&);
    void Trazar(FAstraPintor&);
    void DibujarNodos(FAstraPintor&,double,double,double,double);
    void DibujarPasos(FAstraPintor&,double,double,double,double);
    void DibujarFuentes(FAstraPintor&,double,double,double,double);
    void DibujarRuta(FAstraPintor&,double,double,double,double);
    void DibujarIndice(FAstraPintor&,double,double,double,double);
    static bool Abrir(FAstraAtlas&,const FString& Q=TEXT(""));
    static bool Activo(const FAstraAtlas&);
    static bool Tecla(FAstraAtlas&,FKey,bool Ctrl=false);
    static bool Letra(FAstraAtlas&,TCHAR);
    static bool Rueda(FAstraAtlas&,FVector2D,double);
    static bool Orden(FAstraAtlas&,const FString&);
    static bool Pulsar(FAstraAtlas&,FVector2D);
    static FString Rotulo(const FString& Tipo);
    static FString Tiempo(double Seg);
    static uint32 Tinta(const FString& Tipo);
};
