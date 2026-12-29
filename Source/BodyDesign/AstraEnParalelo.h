#pragma once
#include "AstraParalelos.h"
#include "AstraPerspectiva.h"
#include "AstraRelato.h"
#include "AstraPantalla.h"

struct FAstraCalculoParalelo;
struct FAstraPlanoParalelo;
struct FAstraParalelo {
    using J=AstraDatos::FObjeto;
    using Q=AstraVital::FCuadro;
    struct FSenal {
        const TCHAR* Id;
        const TCHAR* Titulo;
        const TCHAR* Unidad;
        const TCHAR* Pin;
        double Minimo,Maximo;
        int32 Decimales;
        double(*Leer)(const Q&);
    };
    struct FPunto {
        FString Nombre;
        FVector Centro;
        uint32 Tinte;
    };
    struct FMarco {
        FVector Centro=FVector::ZeroVector,Radio=FVector(31.,14.,86.);
        double Giro=-90.,Altura=0.;
    };
    TArray<J> Fichas,Bloques,Retos;
    bool Escalas=false,Ejercicio=false;
    int32 Pregunta=-1,Opcion=-1;
    FString Tema;
    bool Emergen()const{return Escalas||Ejercicio||Calculo||Indice||Detalle;}
    TSharedPtr<FAstraCalculoParalelo> Grafo;
    TSharedPtr<FAstraPlanoParalelo> Inserto;
    TSharedPtr<struct FAstraDetalleO2> DetalleO2;
    TSharedPtr<struct FAstraViajeOxigeno> Viaje;
    TSharedPtr<struct FAstraCineTorax> Torax;
    TSharedPtr<struct FAstraEstudioOptico> Optica;
    TSharedPtr<FAstraPerspectiva> Region;
    TArray<TArray<Q>> Laboratorio;
    TArray<FPunto> Puntos;
    FString Aviso,VistaId;
    FString FichaRed;
    int32 PasoRed=INDEX_NONE;
    // Los cambios de disciplina conservan el encuadre y el instante sin mantener
    // mallas, audio ni recursos de vídeo duplicados durante la visita siguiente.
    struct FRegreso {
        FString Curso;
        double T,Giro,Eleva,Zoom;
        bool Rotulos;
        int32 Rama,Senal;
        double Manual;
        TArray<double> Extras={};
    };
    TArray<FRegreso> Regresos;
    int32 Curso=0;
    FString Paseo()const{return Curso==7?TEXT("sintesis_criomapa"):Curso==6?TEXT("sintesis_alveolar"):Curso==5?TEXT("sintesis_senales"):Curso==1?TEXT("sintesis_circuitos"):Curso==2?TEXT("sintesis_destinos"):Curso==3?TEXT("sintesis_diagnostico"):Curso==4?TEXT("sintesis_torax"):TEXT("sintesis_paralela");}
    FString TituloCurso()const{return Curso==7?TEXT("Del mapa al ion"):Curso==6?TEXT("El líquido del alvéolo"):Curso==5?TEXT("De la señal a la proteína"):Curso==1?TEXT("Las 177 conexiones"):Curso==2?TEXT("Los destinos del oxígeno"):Curso==3?TEXT("Diagnóstico por imágenes"):Curso==4?TEXT("Interior del tórax"):TEXT("Sistemas en paralelo");}
    FString OrdenCurso()const{return Curso==7?TEXT("criomapa"):Curso==6?TEXT("alveolar"):Curso==5?TEXT("senales"):Curso==1?TEXT("circuitos"):Curso==2?TEXT("destinos"):Curso==3?TEXT("diagnostico"):Curso==4?TEXT("torax"):TEXT("paralelos");}
    FString Direccion()const{return OrdenCurso()+TEXT(" ")+Texto(TEXT("local"));}
    FString DireccionGrafo()const{auto cod=Texto(TEXT("conexion"));return cod.Len()?TEXT("dependencias ")+cod:Direccion();}
    bool Indice=false,Detalle=false,Calculo=false,Retomar=false,ConRotulos=true,EnPlano=false;
    int32 N=-1,RamaLibre=-1,UltimoCuadro=-1,SenalLibre=-1,Hoja=0;
    double Fase=0.,TiempoManual=-1.,Giro=0.,Eleva=0.,Zoom=1.,AnteriorVoz=-1.,Segundos=0.,XMax=0.;
    FVector Pos=FVector::ZeroVector,Frente=FVector::ForwardVector,Derecha=FVector::RightVector,Arriba=FVector::UpVector;
    double Focal=0.;
    double Corte(double ancho)const{return Curso==3?ancho*.36:(Curso==2||Curso==5||Curso>=6)?ancho*.555:FMath::Clamp((Curso==1?.364:.464)*ancho,Curso==1?525.:642.,ancho-775.);}
    static const FSenal* Canal(const FString& Id);
    static void Ejecutar(int32 Caso,int32 Grupo,TArray<Q>& Trayecto);
    static FMarco Encaje(FAstraAtlas& A,const FString& Zona);
    static double Entrada(int32 Caso,int32 Grupo,double T);
    const TArray<Q>& Serie(int32 Caso,int32 Grupo);
    const Q& Muestra(int32 Caso,int32 Grupo,double T);
    FString Texto(const TCHAR* K)const{return Fichas.IsValidIndex(N)?AstraDatos::Cadena(Fichas[N],K):FString();}
    int32 Valor(const TCHAR* K)const{return Fichas.IsValidIndex(N)?int32(Fichas[N]->GetNumberField(K)):0;}
    FString Pin()const;
    int32 Grupo()const{return RamaLibre<0?Valor(TEXT("rama")):RamaLibre;}
    bool Cargar(FAstraAtlas& A);
    void Aplicar(FAstraAtlas& A,double Tiempo);
    void Pausar(FAstraAtlas& A,bool Si);
    void Saltar(FAstraAtlas& A,double T,bool Continuar);
    void CambiarPanel(FAstraAtlas& A,int Seleccion);
    void Colocar(FAstraAtlas& A,double Dt);
    void Dibujar(FAstraPintor& P);
    void PintarIndice(FAstraPintor& P);
    void PintarFuentes(FAstraPintor& P);
    void PintarEspacio(FAstraPintor& P);
    void PintarCircuito(FAstraPintor& P,double X,double Y,double An,double Al);
    void PintarDestino(FAstraPintor& P,double X,double Y,double An,double Al);
    void PintarMedida(FAstraPintor& P,double X,double Y,double An,double Al);
    void PintarComparacion(FAstraPintor& P,double X,double Y,double An,double Al);
    void PintarReparto(FAstraPintor& P,double X,double Y,double An,double Al);
    void PintarLamina(FAstraPintor& P,double X,double Y,double An,double Al);
    void PintarClinica(FAstraPintor& P,double X,double Y,double An,double Al);
};
