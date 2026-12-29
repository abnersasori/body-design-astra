#pragma once
#include "AstraAtlas.h"
#include "AstraConsultaCardio.h"
#include "AstraCircuitoPuente.h"
#include "AstraOrganosEnRed.h"
#include "AstraPrediccion.h"
#include "AstraLecturaCaso.h"
#include "AstraCompararCaudal.h"
#include "AstraPresionAbdominal.h"

// Una vista conserva los IDs de las piezas. La evidencia tiene su propio caso y reloj.
struct FAstraPasoBypass{
    FString Id,Nombre,Grupo,Modelo,Panel,Pregunta,Entrada,Instrumento,Resultado,Limite,Consulta;
    FString Padre,Antes,Despues,Caso,Rama;
    int32 Indice=-1,Orden=0,Seccion=0,Fase=0,Local=0,Total=0;
    TArray<int32> Piezas;
    TArray<FString> Organos;
    TArray<FString> Ramas;
    TArray<double> Marcas;
    bool Principal()const{return Padre.IsEmpty();}
};
struct FAstraGuardadoBypass{
    FString Id;
    double Tiempo=0.,Giro=0.,Elev=0.,Zoom=1.,Reloj=0.,U=0.;
    bool Pausa=false,Manual=false,Fijo=false;
    AstraCircuitoPuente::Entrada Mandos;
    FVector Viaje=FVector::ZeroVector;
    int32 Parte=-1,Pieza=-1;
    double Organo=-1.;
    FVector Posicion=FVector::ZeroVector;
    bool Comparar=false,FaltaRegistro=false;
    FString NombrePieza;
    AstraCircuitoPuente::Entrada Traza;
};
struct FAstraBypassMedia{
    TStrongObjectPtr<UTexture2D> Textura;
    FSlateBrush Brocha;
    int32 W=0,H=0;
};
struct FAstraOperacion {
    using A=FAstraAtlas;
    using P=FAstraPintor;
    using Paso=FAstraPasoBypass;
    using Registro=FAstraGuardadoBypass;
    using Medida=AstraCircuitoPuente::Serie;
    using Control=AstraCircuitoPuente::Entrada;
    TArray<Paso> Pasos;
    TMap<FString,int32> PorID;
    TMap<FString,TSharedPtr<FAstraBypassMedia>> Archivo;
    TArray<int32> Principal,Ramas;
    int32 Actual=-1,Frase=0,Pieza=-1,Parte=-1,VolverA=-1,Visible=0;
    double Local=0.,U=0.,Reloj=0.,Anterior=0.,Pulso=0.,Evaluacion=0.,EstadoOrgano=0.;
    double Foco=0.,Acercar=1.,An=1600.,Al=900.,PX=0.,PY=0.,PW=0.,PH=0.,AltoCM=0.,AnchoMarca=0.;
    double MomentoVuelta=-1.,Desde=0.,TiempoBase=0.,LibreSistema=-1.,TiempoVuelta=0.,FaseVuelta=0.;
    bool PausaMenu=false,Visitando=false,Auto=true,Ayuda=true,Repite=false,Etiquetas=true,Manual=false,Fijo=false,Silencio=false;
    bool EnRetorno=false,Comparar=false,Oculto=false,Conviene=false,Explorar=false,Ensayo=false;
    bool Propuesta=false,Rastro=false,FaltaRegistro=false;
    FString Panel,Estado,Texto,Escala,NombreParte,Visita,EtapaVisitada;
    Registro Regreso,Contexto;
    Registro AntesDeLeer;
    AstraLecturaCaso::Lectura Lector;
    AstraCompararCaudal::Comparacion Estudio;
    bool GrupoEstudio()const{return Es(TEXT("mediciones"))||Es(TEXT("externa"));}
    AstraCompararCaudal::Comparacion Narrado;
    void SincronizarEstudio(double t);
    void GraficaNarrada(P& p,double x,double y,double w,double h);
    void MostrarEstudio(P& p);
    bool AccionEstudio(A& a,const FString& cmd,double valor);
    bool HabilitaCaso()const;
    bool MandoDeCaso(A& a,const FString& cmd,double posicion);
    void CentrarCaso(A& a);
    void MostrarCaso(P& p);
    void TrazadoCaso(P& p,double x,double y,double w,double h);
    void ImagenDeCaso(P& p,double x,double y,double w,double h);
    TArray<Registro> Pila;
    TArray<FVector2D> Anclas;
    TArray<FVector> Trayecto;
    TStrongObjectPtr<UMaterialInterface> Material,Previo;
    FAstraConsultaCardio Busca;
    FVector FocoCM=FVector::ZeroVector,Posicion=FVector::ZeroVector;
    FVector Viaje=FVector::ZeroVector,AntesDeVolver=FVector::ZeroVector;
    Medida Serie,Base,Traza;
    Control Ajuste,Guardada;
    int32 Caso=0,GrupoMapa=-1;
    using Banco=AstraEnlaceFisiologico::Lectura;
    using Variables=AstraEnlaceFisiologico::Mandos;
    int32 Enlace=-1;
    double VueltaRed=-1.,RelojRed=0.;
    bool Demostracion=false,ClaseLatido=false,CorteRed=false;
    TArray<FString> PistaTitulo,PistaTexto,TituloLatido,TextoLatido;
    TArray<int32> FocosLatido;
    void PracticaLatido(A& a);
    bool EnfasisLatido(int32 x,int32 y)const;
    TArray<FVector> PracticaPulso;
    int CifraBajoCursor=-1,CifraFija=-1;
    void ElegirCifra(A& a,int id);
    bool TeclaCifra(A& a,FKey tecla);
    FVector2D PunteroEnsayo{-1.,-1.};
    bool PruebaManual=false,MantenerEncuadre=false;
    void Practica(A& a);
    void MostrarPractica(P& p);
    bool MandoPractica(A& a,const FString& c,double f);
    bool NotasRed=false,RedGuardada=false,RedPausa=false,SenalAntes=true;
    Banco Vivo,Comparacion,Alterado;
    Variables Previa;
    AstraOrganosEnRed::Resumen ResultadoCiclo;
    struct EstadoRed{
        Variables U{},Copia{},Anterior{};
        double Tiempo=0.,Marca=0.;
        FVector Viaje=FVector::ZeroVector,Guardado=FVector::ZeroVector;
        bool Comparando=false,Sinal=false,Antes=false,Existe=false,Corte=false;
    } Alternativa;
    // La visita suspende el ensayo local, incluidas las comparaciones del otro modo.
    struct RegresoExperimento{
        bool Existe=false,Explicacion=false,TomaManual=false,Vinculo=false,EnMarcha=false;
        bool Quieto=false,Mantener=false;
        int32 Indice=-1,Plano=0,Linea=0,Fijada=-1;
        double RelojAula=0.,Vuelta=-1.,Desde=0.;
        EstadoRed Actual{},Otra{};
        Variables Mandos{};
        Registro Encuadre{};
        FVector Inicio=FVector::ZeroVector;
        FString Leyenda;
    } DesdeSala;
    // La práctica no reemplaza las referencias de la persona que explora.
    RegresoExperimento DesdePrediccion;
    AstraPrediccion::Laboratorio Prediccion;
    void ConfigurarPrediccion(A& a,int indice);
    void SalirPrediccion(A& a);
    bool MandarPrediccion(A& a,const FString& accion,double valor);
    static int PracticaDe(const FAstraResultadoCardio& r);
    static const TCHAR* NombrePractica(int numero);
    bool AbrirPractica(A& a,int numero);
    void AnimarPrediccion(double dt);
    void CuadernoPrediccion(P& p,double x,double y,double ancho);
    void BotonesPrediccion(P& p);
    struct PausaExperimental {
        int Caso=-1,Eleccion=-1;
        AstraPresionAbdominal::Mesa Anterior;
        Registro Encuadre;
        bool Mantener=false;
        bool Activa()const{return Caso>=0;}
        bool Respondida()const{return Eleccion>=0;}
    } Meseta;
    bool PreguntarEnAbdomen(A& a,const FString& accion);
    void MesetaEnPantalla(P& p);
    bool ClaseAbdomen=false;
    AstraPresionAbdominal::Mesa Abdomen;
    TArray<FString> TituloAbdominal,TextoAbdominal;
    TArray<int32> PlanosAbdomen;
    void VisitarAbdomen(A& a);
    void RetornarLaboratorio(A& a);
    void ProcesarAbdomen(A& a,double dt);
    void PintarAbdomen(P& p);
    bool MandoAbdomen(A& a,const FString& c,double f);
    void AlternarModo();
    FString NotaRed;
    static bool OrdenRed(A& a,const FString& c,double f);
    void AvanzarRed(double dt);
    void Red(P& p,bool cine=false);
    void EsquemaRed(P& p,double x,double y,double w,double h,bool cine);
    void FundamentoRed(P& p);
    void IniciarRed(A& a);
    void Seleccionar(A& a,int32 indice);
    void Recalcular(const Variables& valor);
    void Asignar(const FString& accion,double f);
    void SalirRed(A& a);
    static bool Cargar(A& a);
    static bool Abrir(A& a,const FString& orden);
    static bool Activa(const A& a);
    static bool Orden(A& a,const FString& c,double f);
    static bool Tecla(A& a,FKey k,bool control);
    static bool Letra(A& a,TCHAR c);
    static bool Rueda(A& a,double paso,FVector2D cursor);
    static void Arrastrar(A& a,const FString& uso,double f,FVector2D d);
    static void Retomar(P& p);
    const Paso& N()const{return Pasos[Actual];}
    bool Portada()const{return Actual==0;}
    bool Es(const TCHAR* id)const{return N().Id==id;}
    bool Grafica()const;
    bool EsSistema()const;
    void Preparar(A& a);
    void MaterialNormal(A& a);
    void Cambiar(A& a,const FString& id,double tiempo=0.);
    Registro Guardar(A& a)const;
    void Restaurar(A& a,const Registro& r);
    void Derivar(A& a,const FString& cmd,int32 frase=INDEX_NONE);
    void Regresar(A& a);
    void Menu(A& a,const FString& panel);
    void Ajustar(A& a,const FString& variable,double valor);
    void Retroceder(A& a);
    void ModoManual(A& a);
    void Actualizar(A& a,double dt);
    void Calcular(A& a,double dt);
    void Geometria(A& a);
    void Capas(A& a,bool mixto);
    void Paneles(P& p);
    void Modelo(P& p);
    void Trazar(P& p);
    void Inicio(P& p);
    void Mapa(P& p);
    void Informacion(P& p);
    void Lectura(P& p,double x,double y,double w,double h);
    void Datos(P& p,double x,double y,double w,double h);
    void Instrumentos(P& p,double x,double y,double w,double h);
    void Curvas(P& p,double x,double y,double w,double h);
    void Sistemas(P& p,double x,double y,double w,double h);
    void Placas(P& p,double x,double y,double w,double h);
    FAstraBypassMedia* Imagen(const FString& id);
    FSlateRect Cuadro(P& p,const FString& id,double x,double y,double w,double h,int32 fotograma=-1,double sx=0.,double sy=0.,double fx=1.,double fy=1.);
};
