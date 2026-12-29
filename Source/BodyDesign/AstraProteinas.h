#pragma once
#include "AstraRelato.h"
#include "AstraPantalla.h"

// Superposición nativa. Una instancia conserva su propio reloj, geometría y sonido.
// Las posiciones moleculares de origen (Å) nunca se mezclan con las anatómicas (cm).
struct FAstraProteinas : FAstraRelato {
    using J=AstraDatos::FObjeto;
    using Pinta=FAstraPintor;
    struct FFoco {
        FVector Centro{0.,0.,0.}, Ojo{0.,-1.,.03}, Arriba{0.,0.,1.};
        double R=12.;
    };
    struct FMuestra {
        FString Id,Estado,Modo,Etiqueta;
        J Datos;
        int Ref=0;
        FFoco F;
        double PH=7.24,Gas=40.,Bic=24.;
    };
    struct FNota {
        FVector Lugar;
        FString Texto;
        uint32 Color;
        int Lado;
    };
    struct FMedida {
        FVector V0=FVector::ZeroVector,V1=FVector::ZeroVector;
        FString Rotulo;
        double Distancia=0.;
    };
    struct FAtomo {
        FVector P;
        FString Cadena,Residuo,Nombre,Elemento,Grupo;
        int R;
    };
    struct FHebra {
        FString Id;
        TArray<FVector> P;
        TArray<int32> R;
    };
    struct FEstado {
        FString Id,Pdb;
        double Resolucion=0.,Altura=0.;
        TArray<FAtomo> Atomos;
        TArray<FHebra> Hebras;
        TArray<FIntVector> Enlaces;
        TMap<FString,FIntPoint> Pares;
        TMap<FString,FFoco> Focos;
        TArray<int32> Plano;
    };
    struct FCuadro {
        double X=0.,Y=0.,W=0.,H=0.;
        double CX()const{return X+W*.5;}
        double CY()const{return Y+H*.5;}
        bool Contiene(FVector2D A)const{return A.X>=X&&A.Y>=Y&&A.X<X+W&&A.Y<Y+H;}
    };
    TSharedPtr<struct FAstraHematologia> SangreViva;
    TArray<FMuestra> Etapas;
    TArray<FString> Fuentes,Enlaces;
    TMap<FString,FEstado> Estados;
    TArray<FNota> Notas;
    FMedida Medida;
    TStrongObjectPtr<UTexture2D> Imagen,Espectro;
    FSlateBrush Pincel,Calor;
    FString Archivo,Banda,Curso,Titulo,Capitulo,EstadoManual,Actualizada,Aviso;
    J Conexion,AudioDatos;
    TArray<double> Ondas;
    double Giro=0.,Altura=0.,Zoom=1.,Fase=0.,Paso=0.,PH=7.24,Gas=40.,Bic=24.,Grado=-1.,Reloj=-1.,Hasta=0.;
    int Anterior=-1;
    bool Ajuste=false,Fuente=false,Manual=false,MallaAnterior=true,Retomar=false,Entrando=true;
    FCuadro Lienzo,Panel;
    FFoco Vista;
    FVector CentroOjo=FVector::ZeroVector,Frente=FVector::ForwardVector,Derecha=FVector::RightVector,Arriba=FVector::UpVector;
    double Distancia=0.,Focal=0.;
    const FMuestra& PasoActual()const{return Etapas[Frase];}
    FString Modelo()const{return EstadoManual.Len()?EstadoManual:PasoActual().Estado;}
    bool Es3D()const;
    FString Explicacion()const;
    int Referencia()const;
    bool Cristal()const{return Modelo().Len()>0;}
    bool Cargar(const FString& Clave);
    bool LeerModelos(const FString& Ruta);
    static FString Contexto(const FString& Id);
    static bool Abrir(FAstraAtlas& A,FString Clave);
    static void Cerrar(FAstraAtlas& A,bool Continuar=true);
    static bool Comando(FAstraAtlas& A,const FString& K);
    static bool Orden(FAstraAtlas& A,const FString& Codigo,double Frac);
    static void Tecla(FAstraAtlas& A,FKey K);
    static bool Filmar(FAstraAtlas& A,const FString& Clave,double Tiempo);
    void Pausar(bool Q);
    void Posicionar(FAstraAtlas& A,double Tiempo,bool Reproducir=true);
    void Reiniciar();
    void Actualizar(FAstraAtlas& A,double Dt);
    void Disponer(double W,double H);
    void Girar(FVector2D Delta);
    void Acercar(double Signo);
    void DibujarMolecula(FAstraAtlas& A);
    void DibujarEsquema(FAstraAtlas& A);
    void Componer(FAstraAtlas& A);
    void Camara(FAstraAtlas& A);
    FVector2D SobrePantalla(FVector V)const;
    void Rotulos(Pinta& P);
    void CristalFicha(Pinta& P);
    void Trazar(Pinta& P);
    void DibujarBohr(Pinta& P);
    void DibujarCortes(Pinta& P);
    void DibujarBomba(Pinta& P);
    void ReaccionYMedida(FAstraDibujo& E);
    void PanelReflujo(Pinta& P);
    int Carbonatos()const;
    double InstanteSonda()const;
    bool Sonda()const;
    bool MedirReflujo()const;
    void DibujarEquilibrio(Pinta& P);
    void DibujarEscucha(Pinta& P);
    void Ficha(Pinta& P,const FString& T1,const FString& V1,const FString& T2,const FString& V2,const FString& Info,uint32 Color=0x77E2CB);
    void Regular(Pinta& P,int I,const FString& T1,const FString& V1,double U,const FString& Accion,uint32 Color=0x77E2CB);
    void Escala(Pinta& P,double X,double Y,double W,double H,int Nx,int Ny,double Dx,double Dy,int DecX=0,int DecY=0,double X0=0.,double Y0=0.);
    void AlinearImagen(Pinta& P,const FString& Nombre,double X,double Y,double W,double H,double X0,double Y0,double W0,double H0,double& Ox,double& Oy,double& U);
    static FString Num(double V,int N=2);
    static bool Verificar(FAstraAtlas& A,TFunctionRef<void(bool,const FString&)> Evalua);
};
