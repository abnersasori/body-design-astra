#pragma once
#include "AstraVolumen.h"
#include "AstraMultiplanar.h"

// La geometría de la muestra es fija. El zoom altera el encuadre, nunca el espaciado de 1,5 mm.
struct FAstraAtlas;
struct FAstraPintor;
struct FColeccionMpr;
struct FAstraTriplano
{
    using FP=AstraMpr::F3;
    using FM=AstraMpr::FMascara;
    struct FFicha {
        double X=0,Y=0,W=0,H=0;
        double CX()const{return X+W/2.;}
        double CY()const{return Y+H/2.;}
        bool Contiene(FVector2D M)const{return M.X>=X&&M.Y>=Y&&M.X<X+W&&M.Y<Y+H;}
    };
    struct FHoja {
        TStrongObjectPtr<UTexture2D> Foto;
        FSlateBrush Pincel;
        FFicha Recuadro, Rango;
        double L=1.,X=0.,Y=0.;
        int32 Fila=-1, Ajuste=-1, PerfilN=0, PerfilMax=0;
        TArray<int32> Areas;
        bool Pintada=false;
        FVector2D Centro(int32 c,int32 f)const{return FVector2D(X+L*(c+.5),Y+L*(f+.5));}
    };
    FHoja Hoja[3];
    FFicha Modelo,Barras;
    FString Serie, Id;
    FP Dim{},Inicio{},Punto{}, Centro{}, Marca[2]{{-1,-1,-1},{-1,-1,-1}};
    FM Mascara{};
    AstraMpr::FMedidas Medidas{};
    int32 Plano=0, Eleccion=-1, Intensidad=0;
    int32 Actualizado=-1, UltimoPlano=-1, Ventana=-1,UltimaCara=0;
    bool TieneHU=false, Recortada=true, Capa=false;
    bool Leer=false, Marcado=false, UsarMascara=true;
    double Nivel=45., Amplitud=390., Aumento=1., Giro=0., Elevacion=0., EscalaMalla=1.;
    bool Completo=false;
    double Transicion=1.;
    FP CentroAnt{};
    bool GeneralAnt=false;
    FAstraPiel Piel;
    FVector2D Testigos[2];
    FVector2D Senal=FVector2D::ZeroVector;
    TSharedPtr<FColeccionMpr> Curso;
    TArray<FString> Lecciones;
    FString Ayuda;
    static bool Mostrar(FAstraAtlas& A);
    static bool Orden(FAstraAtlas& A,const FString& Codigo,double Fraccion);
    static bool Comando(FAstraAtlas& A,const FString& Consulta);
    static bool Tecla(FAstraAtlas& A,FKey K);
    static int32 PlanoBajo(const FAstraAtlas& A,FVector2D M,bool Barras=false);
    static bool Seleccionar(FAstraAtlas& A,FVector2D M,FString& Accion);
    static bool Mover(FAstraAtlas& A,FVector2D M,FVector2D Delta,const FString& Accion);
    static bool Rueda(FAstraAtlas& A,FVector2D M,double Signo,bool Zoom=false);
    static void Cerrar(FAstraAtlas& A);
    static void Avanzar(FAstraAtlas& A,double DT);
    bool Cargar(FAstraAtlas& A);
    void Enfocar(bool Reinicio);
    void Reubicar(FP L,int32 Eje);
    void Imagenes(AstraDatos::FSerie& Vol);
    void Textura(AstraDatos::FSerie& Vol,int32 Eje);
    void Pintar(FAstraPintor& P);
    void Muestra(FAstraPintor& P,int32 Eje);
    void Medir(FAstraPintor& P);
    void Geometria(double W,double H);
    void Reconstruir(FAstraAtlas& A);
    void Proyectar(FAstraAtlas& A);
    void ActivarVoz(FAstraAtlas& A,int32 Muestra);
    void ControlesVoz(FAstraPintor& P);
    void PararVoz();
    void Saltar(FAstraAtlas& A,int32 Paso);
    void Referencia(FAstraAtlas& A,double Tiempo);
    static bool Filmar(FAstraAtlas& A,const FString& Clave,double T);
    static void Hablar(FAstraAtlas& A);
    static bool Verificar(FAstraAtlas& A,int32 F,TFunctionRef<void(bool,const FString&)> Verifica,TFunctionRef<void(const FString&)> Foto,bool Todas);
};
