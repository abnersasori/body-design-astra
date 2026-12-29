#pragma once
#include "AstraLibroFocal.h"
#include "AstraCorazonCorte.h"
#include "AstraCorteAbdomen.h"
#include "AstraLectorClinico.h"
#include "AstraXenium.h"
#include "AstraMicroscopio.h"
#include "AstraECG.h"
#include "AstraConsultaCardio.h"

// El identificador es el mismo en la biblioteca, el índice semántico, la
// grabación y los vínculos de cada pieza. El orden sirve para recorrer la clase.
// Estado ligero del estudiante. Las coordenadas se expresan en la escena del tema.
struct FAstraPuntoCardio {
    int Actual=-1,Anterior=-1,Vena=1,Contacto=0,ModeloCa=0,PlanoOCT=0,VentanaOCT=0,Capa=-1;
    // Reloj local del tema. Cero corresponde a la primera frase de cada escena.
    int FraseLocal=-1,VistaXa=-1;
    double Profundidad=0.;
    bool Vecinas=true;
    double FraseContinua=0.;
    FVector2D Parche=FVector2D::ZeroVector,NormalParche=FVector2D::ZeroVector;
    bool VerParche=false;
    int VistaCiclo=-1;
    bool Hemoglobina=false,MuestraAire=false,AcinoListo=false,EnlacePulmon=false;
    FString Senalado;
    int Marcador=-1;
    double Tiempo=0.,Progreso=0.,Latido=0.,Carga=1.,Dano=0.,Oxigeno=.98,COX=0.,Hto=.45,Calcio=1.2,Trauma=0.;
    double Zoom=1.,Aumento=1.,Centro=0.,Comienzo=0.,Fin=0.,Distancia=0.,FaseManual=-1.;
    bool Parado=false,Rotulos=true,Via=true,Exterior=false,Vasos=true,Visible=true;
    bool SoloLamina=false,Anatomia=true,ConSoporte=false,Destacar=true,ImagenReal=false;
    FString Pieza;
    FVector Destino=FVector::ZeroVector;
    FVector2D Eje=FVector2D::ZeroVector;
    double Pixel=0.,Campo=0.;
};

struct FAstraEstudioCorazon : FAstraPuntoCardio {
    using A=FAstraAtlas;
    using D=FAstraPerspectiva;
    using P=FAstraPintor;
    using F=FAstraLibroFocal;
    struct Nodo {
        FString Id,Familia,Titulo,Pregunta,Corto,Detalle,Limite;
        TArray<FString> Fuentes,Relaciones,Puntos;
        TArray<FString> Frases;
        TArray<double> Inicios;
        int Primera=INDEX_NONE;
        int Orden=0,Grupo=0,Nivel=0;
        double Inicio=0.,Fin=0.;
    };
    struct Ventana {
        double X=0.,Y=0.,W=0.,H=0.,Panel=0.,Pie=0.;
    };
    TArray<Nodo> Nodos;
    TMap<FString,int> Indice;
    struct FVisita {
        FAstraPuntoCardio Punto;
        double Giro=0.,Elevacion=0.,Instante=0.,Reloj=0.;
        bool Relato=false,Pausa=false,Fin=false,Libre=true,Voz=true,Guia=false;
        TFunction<void(FAstraEstudioCorazon&)> Lectura;
    };
    TArray<FVisita> Recuerdo;
    TArray<int> Lista;
    int Hoja=0,Grupo=-1,Salto=0,Resultado=0;
    bool Consulta=false,Preflight=false,Copia=false,Uso=false,Revisar=false;
    FString Entrada,Mensaje;
    bool PausaAnterior=false,ParadoAnterior=false,ConHoja=false;
    FVisita Guardar(const D& d)const;
    void Recordar(FVisita&& punto);
    void Recuperar(A& a,D& d,FVisita&& punto);
    TArray<double> Tiempos;
    FAstraConsultaCardio Busqueda;
    FAstraCorazonCorte Corte;
    FAstraMicroscopio Micro;
    FAstraXenium Espacial;
    FAstraECG Electro;
    FAstraCorteAbdomen Abdomen;
    FAstraLectorClinico Caso;
    static TSharedPtr<FAstraEstudioCorazon> De(A& a);
    static bool Comando(A& a,const FString& q);
    static bool Abrir(A& a,D& d);
    static bool Escribir(A& a,TCHAR c);
    static bool Teclado(A& a,const FKey& k,bool control);
    bool Cargar();
    void Cambiar(D& d,int n,bool recordar=true);
    void Aplicar(D& d,const FAstraRelato& r);
    void Voz(A& a,D& d,bool iniciar=false);
    void MoverVoz(A& a,D& d,double t);
    void Inicio(D& d);
    void Navegar(A& a,D& d,int n,bool grabar=true);
    void IndiceDe(int g);
    void HojaDe(D& d,int tipo);
    bool Orden(A& a,D& d,const FString& k,double u);
    bool Tecla(A& a,D& d,const FKey& k);
    bool Rueda(A& a,D& d,double delta);
    void Capas(A& a,int visible);
    void Camara(A& a,D& d,double dt,double w,double h);
    void Construir(A& a,D& d,F::FDestino& cam,FAstraDibujo& e,double dt,const Ventana& v,double& x,double& y);
    Ventana Area(double w,double h,bool film)const;
    bool Plana()const;
    bool Lector()const;
    void Dibujar(P& p,D& d);
    void Marcadores(P& p,D& d,const Ventana& v,bool film);
    void Panel(P& p,D& d,const Ventana& v,bool film);
    void Fondo(P& p,D& d,const Ventana& v,bool film);
    void Cuaderno(P& p,D& d);
    void Graficas(P& p,double x,double y,double w,double h);
    void Instrumento(P& p,double x,double y,double w,double h,bool film);
    void Factor(P& p,const Ventana& v);
    void Buscar(A& a,D& d);
    double InicioDeFrase(const FAstraResultadoCardio& r)const;
    void Consultas(P& p,double x,double y,double w,double h);
    void MostrarCaso(int etapa);
    const Nodo& N()const{return Nodos[Actual];}
    bool ConRecorrido()const{return Es(TEXT("canal"))||Es(TEXT("venas"))||Es(TEXT("plaqueta"))||Es(TEXT("farmaco"));}
    bool Es(const TCHAR* familia)const{return N().Familia==familia;}
};
