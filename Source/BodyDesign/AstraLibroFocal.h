#pragma once
#include "AstraPerspectiva.h"
#include "AstraDibujo.h"

// Estado local del órgano y su clase. Abrir el índice o una referencia no
// cambia la coordenada de estudio. El mismo reloj gobierna la voz y la imagen.
struct FAstraLibroFocal {
    using D=FAstraPerspectiva;
    using A=FAstraAtlas;
    using P=FAstraPintor;
    using J=AstraDatos::FObjeto;
    struct FDestino {
        FVector Punto=FVector::ZeroVector;
        double Alto=1.,Giro=-90.,Elev=0.;
    };
    struct FMarca {
        double Inicio=0.,Final=0.,A=0.,B=0.;
        int32 Plano=0;
        FString Titulo,Pista;
        bool Dano=false;
    };
    TSharedPtr<struct FAstraDorso> Dorso;
    TSharedPtr<struct FAstraEstudioCorazon> Corazon;
    static void Transferir(FAstraPiel& m,UProceduralMeshComponent* mesh,bool especial,const FVector& ancla,const FVector& centro,double esc,double alto,int capa,const TArray<FVector>* reposo=nullptr);
    FString Zona,Frase,Objeto,Motivo,MarcaActual;
    TArray<FMarca> Guion;
    TArray<int32> Adyacentes;
    TArray<FAstraRango> Anclas;
    TArray<FVector2D> Pantalla;
    J Base,Contexto,Citas;
    double Nivel=0.,Objetivo=0.,Anterior=-1.,Max=3.,T=0.,TiempoSec=0.,Dano=0.,Foco=0.,CerrarEn=0.;
    bool Congelado=false,Glosa=false;
    double RelojLocal=0.;
    double Aumento=1.,ZoomExtra=1.,Apertura=0.,Velocidad=0.;
    bool Visible=true,Rinon=false,Ojo=false,Izq=true,Lesion=false,Nombre=true,Guia=false,ActualizarCapa=true;
    bool Medicion=false,Quiasma=false,Barra=false,Libre=false,Referir=false,Extra=false,AudioPrevio=false;
    int32 Plano=0,Grupo=-1,Id=-1,Tipo=0,AnteriorGrupo=-99;
    FVector Centro=FVector::ZeroVector,Mirar=FVector::ZeroVector,Aim=FVector::ZeroVector;
    FVector2D Diana=FVector2D::ZeroVector;
    double Campo=0.,Pixel=0.;
    TStrongObjectPtr<UMaterialInterface> Inicial,Material;
    bool Activo(const D& d)const;
    static void Iniciar(D& d,double posicion=-1.);
    static bool Comando(A& a,const FString& k);
    static bool Orden(A& a,const FString& k,double u);
    static bool Rueda(A& a,double delta);
    static bool Tecla(A& a,const FKey& k);
    static void Limpiar(A& a,D& d);
    static bool Actualizar(A& a,D& d,double dt,double w,double h);
    static bool Cabecera(P& p,D& d);
    static bool Filmar(A& a,const FString& ruta,double t);
    bool CargarVoz(A& a,D& d,const FString& clave,double inicio=0.);
    void Aplicar(D& d,const FAstraRelato& r);
    void Camara(A& a,D& d,double dt,double w,double h);
    void Capas(A& a,D& d,bool puntos);
    void Dibujar(P& p,D& d);
    void MostrarPuntos(P& p,D& d,bool film);
    void Escala(P& p,D& d,bool film);
    void Referencia(P& p,D& d);
    void Detalles(P& p,D& d);
    void Retirar(A& a,D& d);
    void Buscar(D& d,double q,bool manual=true);
    void Detener(D& d);
    void Ampliar(D& d,int i);
    FDestino Central(const D& d,double l)const;
    double Normal(double q)const;
    double Region()const;
    double Siguiente(int sentido)const;
    J FichaNivel()const;
    FString Etapa()const;
    FString Datos()const;
    FString Estudio()const;
    FString Titulo()const;
};
