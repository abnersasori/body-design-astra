#pragma once
#include "AstraEnParalelo.h"

// Un mismo observador recorre el atlas, un volumen tomográfico y un
// modelo de tejido. La transición cambia de referencia de forma explícita.
struct FAstraViajeOxigeno {
    struct FSuperficie;
    using V=FVector;
    TSharedPtr<FSuperficie> Superficie;
    TArray<FAstraFlujo> Pulsos;
    double ValorRegla=0.;
    FString Titulo,Fuente,Escala,Observacion,Numero,Unidad,Medida;
    FString TipoPlano;
    int32 N=-1,Manual=-1,Actual=0,Anterior=-1,Especial=-1;
    double T=0.,U=0.,Local=0.,Reloj=0.,Ajuste=-1.,Corte=-1.;
    bool TieneRegla=false,SoloAtlas=false,Comparar=false,Evidencia=false;
    // Señal experimental y posición atómica se pueden inspeccionar por separado.
    bool Revision=false;
    int32 Senal=1,Umbral=0,Segmentos=0,ModoGuiado=-1,NivelGuiado=0;
    double ProgresoGuiado=-1.;
    int ModoDeMapa()const{return Evidencia?Senal:ModoGuiado;}
    int ComparacionMapa()const{return Evidencia?Umbral:NivelGuiado;}
    bool ConSenal(int modelo) const;
    void DibujarSenal(FAstraAtlas&,int modelo,int zona,double factor);
    // Medidas y modos de observación de la película alveolar.
    int32 Enfoque=-1;
    double Seguimiento=0.;
    int32 TemaAlveolo=0,CapasCanal=-1;
    double DatoAlveolo=0.,ComparadorAlveolo=0.;
    void CoordenadasPDB(FAstraAtlas&,FAstraParalelo&,V,double,double);
    // Nube del mismo experimento. El plano y el modelo comparten coordenadas.
    int32 MapaBomba=-1,FocoNube=-1,CapaBomba=2,IonBomba=0,NivelBomba=0;
    int32 VecinoBomba=0;
    double EspesorBomba=1.;
    void GuiarNube(FAstraParalelo&);
    double DistanciaVecino=.0;
    double PlanoBomba=0.,MuestraBomba=0.;
    FVector VistaAnterior=FVector::ZeroVector;
    void DibujarNube(FAstraAtlas&,FAstraParalelo&);
    void PanelNube(FAstraPintor&,double,double,double,double)const;
    bool OrdenNube(FAstraAtlas&,FAstraParalelo&,const FString&,double);
    void Epitelio(FAstraAtlas&,FAstraParalelo&);
    void VerCanal(FAstraAtlas&,FAstraParalelo&);
    void VerATPasa(FAstraAtlas&,FAstraParalelo&);
    void MedirAlveolo(FAstraAtlas&,FAstraParalelo&);
    void LaminaAlveolo(FAstraPintor&,double,double,double,double)const;
    void Actualizar(FAstraAtlas& A,FAstraParalelo& D);
    void Pintar(FAstraParalelo& D,FAstraPintor& P,double X,double Y,double An,double Al);
    bool Orden(FAstraAtlas& A,FAstraParalelo& D,const FString& O,double Frac);
    void Organos(FAstraAtlas&,FAstraParalelo&,bool);
    void Tomografia(FAstraAtlas&,FAstraParalelo&,int32);
    void Respiracion(FAstraAtlas&,FAstraParalelo&,int32);
    void Circulacion(FAstraAtlas&,FAstraParalelo&,int32);
    static int Proteina(int o);
    FString Deposito(const FAstraParalelo& D)const;
    bool Estudio(FAstraParalelo& D,FAstraPintor& P,double X,double Y,double An,double Al)const;
    void Destacar(FAstraAtlas&,FAstraParalelo&,int);
    void Tejido(FAstraAtlas&,FAstraParalelo&,int32);
    void Trabajo(FAstraAtlas&,FAstraParalelo&,int32);
    void Medicion(FAstraAtlas&,FAstraParalelo&,int32,int32);
    void Localizar(FAstraAtlas&,FAstraParalelo&,V,double,double,double=-90.,double=0.);
    void Marcar(FAstraParalelo&,const FString&,V,uint32=0x81E6CF);
    void Dibujo(FAstraAtlas&,FAstraParalelo&,const FString&,const FString&,double=1.);
    void Interpretar(FAstraAtlas&,FAstraParalelo&,const FString&,double,double,double);
    void Registro(const FString& Linea,const FString& Valor,const FString& Dim,const FString& Texto);
};
