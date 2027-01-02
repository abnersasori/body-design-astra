#pragma once
#include "AstraDibujo.h"

// Todas las posiciones y alturas usan centímetros del atlas. El anfitrión inicia E.
namespace AstraInjerto
{
    // 0–5 puente torácica interna izquierda–DA. 6/7 ETE antes/después.
    // 8/9 otra situación clínica, robo coronario-subclavio e injerto compuesto.
    // 10/11 plano de cuatro cámaras. 12/13 otro caso de espasmo y alivio temporal.
    // Secuencia exterior 1 → 14 estabilización → 15 aproximación y sutura → 2 corte.
    // 16 referencia anatómica del territorio, sin representar el resultado clínico.
    void Construir(FAstraDibujo& E,int32 Fase,double U,double Segundos,
                   FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados);

    // Solo las fases 3 y 4 leen los tres relojes de circulación en segundos
    // integrados. Al pausar, mantener cada valor. Un paso decreciente invierte
    // la marcha. Segundos sigue controlando corazón y ultrasonido.
    void Caudal(FAstraDibujo& E,int32 Fase,double U,double Segundos,
                double PasoInjerto,double PasoNativo,double PasoDistal,
                FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados,
                double PulsoRed=-1.);

    // Mismo plano de 12 y 13, con el corte abierto y fijo. En el centro de la
    // ventana, radio interno relativo = 1 - .705 * clamp(Espasmo,0,1).
    void Calibre(FAstraDibujo& E,double Espasmo,double Segundos,
                 FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados);

    // El módulo de tórax aporta la mamaria PROXIMAL hasta este punto.
    FVector SalidaAlta();
    // U recorre en orden el arco completo, desde la subclavia (0) al
    // extremo del puente (1). Libre = 0 unido, Libre = 1 aún separado.
    // Pulso es la contracción instantánea entre 0 y 1. Radio en cm.
    FVector RecorridoMamaria(double Pulso,double Libre,double U,double& Radio);
    void MuestrearMamaria(double Pulso,double Libre,TConstArrayView<double> U,TArray<FVector>& Puntos,TArray<double>& Radios);
    // El mismo corazón y raíz de la aorta antes de que llegue la torácica.
    bool BifurcacionIzquierda(FAstraDibujo& E,int32 objetivo,bool otras,bool marcar);
    void CampoDeTorax(FAstraDibujo& E,double Segundos,bool unido,bool detalle);
    void AntesDeConectar(FAstraDibujo& E,double Segundos);
    FVector PuntoDA(double Segundos,double S,double Radio=.07);
    void EnTorax(FAstraDibujo& E,double Segundos,bool ConPuente,double Pulso=-1.,bool RamasAltas=false);

    // 0 cara emisora, 1 AI, 2 mitral, 3 VI, 4 AD, 5 VD.
    FVector ReferenciaETE(int32 Parte,double Segundos);
    void PlanoETE(FAstraDibujo& E,double Segundos);
    // 10 y 11 usan fase volumétrica normalizada. 0 fin de diástole, 1 fin de sístole.
    double ContraccionETE(double Segundos);
    struct DatoDeCiclo{double PAuricula,PVentriculo,Volumen,QMitral,QAorta,Apertura;};
    DatoDeCiclo DatosETE(double Segundos);
    double PresionAortaETE(double Segundos);
}
