#pragma once
#include "CoreMinimal.h"

// Todas las longitudes de la geometría local están en unidades de escena.
// Eje X de izquierda a derecha, Z hacia arriba, +Y hacia la cámara.
// En un plano frontal caben X [-11,11], Z [-7,7]. Construir en Y [-5,5].
// Colores hex sRGB de 24 bits. Cada cuadro empieza vacío. No mantener estado global.
struct FAstraFlujo
{
    double Radio=1, Esfuerzo=1, Frecuencia=72, Volumen=0, Caudal=0, 
        PAO2=100, SaO2=.97, CaO2=19.8, Gasto=5, DO2=990, VO2=250, SvO2=.73,
        VO2Musculo=45, OfertaMusculo=200, FraccionATP=1, Latido=0, Estimulo=0, Calcio=1,
        Pvi=0,Pai=0,Pao=0,Vvi=0,Pvd=0,Pad=0,Pap=0,Qmi=0,Qao=0,
        Isquemia=0,FallaBomba=0,Estenosis=0,CapacidadOxidativa=1,
        Hb=15, Filtrado=120, PerfusionRenal=1100, Diuresis=1.1, NaFiltrado=16.8, 
        VO2Renal=16, O2Renal=220, Ventilacion=4.2, PCO2=40, Respuesta=0, 
        Tono=1, PH=7.4, DanioRenal=0, CargaAcida=0,
        PerfusionDigestiva=1200,VO2Digestivo=55,OfertaDigestiva=240,Glicemia=92,Insulina=.5,
        Tiroidea=1,Linfa=1,Gonadal=1,VO2Cerebro=49,OfertaCerebro=148;
};
struct FAstraEscena
{
    FString Id;
    double T=0;            // segundos locales, pausables
    double U=0;            // progreso 0..1 de toda la escena con locución
    int32 Frase=0;         // índice de oración desde 0
    double Fase=0;         // posición 0..1 dentro de la oración
    FAstraFlujo Flujo;     // caudales en ml/min excepto Gasto L/min, saturaciones en 0..1
    // Mallas en el mismo mundo. Resolución moderada: <= ~70 mil triángulos por cuadro.
    virtual void Bola(FVector Centro,FVector Radios,uint32 RGB,FRotator Ang=FRotator::ZeroRotator,int32 N=16)=0;
    virtual void Tubo(const TArray<FVector>& Puntos,double Radio,uint32 RGB,int32 N=10)=0;
    virtual void Caja(FVector Centro,FVector Semitamanos,uint32 RGB,FRotator Ang=FRotator::ZeroRotator)=0;
    virtual void Hematie(FVector Centro,double Radio,double Saturacion,FRotator Ang=FRotator::ZeroRotator)=0;
    virtual void Malla(const TArray<FVector>& Vertices,const TArray<int32>& Indices,uint32 RGB)=0;
    // Etiqueta con conector a punto 3D. Lado +1 derecha, -1 izquierda. Altura sugerida -6..6; usa máximo 4.
    virtual void Rotulo(FVector Ancla,const FString& Texto,int32 Lado,double Altura,uint32 RGB=0x87DBCF)=0;
    // Métricas dinámicas, máximo 3, sin tapar el contenido. 
    virtual void Dato(const FString& Clave,const FString& Valor,uint32 RGB=0x91DFCE)=0;
    // Solo si se necesita la anatomía real de la aplicación, coordenadas mundiales cm de datos.json.
    // Conservar MISMO centro, distancia y orientación durante escena o interpolar suavemente.
    virtual void Anatomia(const TArray<int32>& Ids,FVector Centro,double Distancia,double Yaw=-90,double Pitch=0,int32 Modo=0)=0;
    virtual void Tomografia(const FString& Key,FVector Centro,double EscalaMayor,uint32 Color=0)=0;
    virtual ~FAstraEscena()=default;
};
void AstraCardio(FAstraEscena& E);
void AstraMusculo(FAstraEscena& E);
void AstraKrebs(FAstraEscena& E);
void AstraVisceras(FAstraEscena& E);
void AstraNeuro(FAstraEscena& E);
