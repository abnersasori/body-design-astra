#pragma once
#include "AstraDibujo.h"

// Unidades de atlas (cm). Cada nivel define altura total en el plano del centro, en formato 16:9.
// La cámara y la llamada Inicia() pertenecen al anfitrión. En 0 y 1 se oculta el corazón estático.
namespace AstraCoronariaFocal
{
    FVector Centro(int32 Nivel);
    double Alto(int32 Nivel);
    double Giro(int32 Nivel);
    double Elevacion(int32 Nivel);

    // Borde proximal de la lesión en el corte. La normal apunta al interior de la luz arterial.
    // Para el estado sano se devuelve la pared original en la misma estación longitudinal.
    FVector AnclaMicro(double Isquemia);
    FVector NormalMicro(double Isquemia);

    // Q(H)/Q(.45) para tubo de 2.05 mm, misma presión, geometría y viscosidad plasmática.
    double FlujoRelativo(double Hematocrito);

    // Contornos de la misma sección para el modelo óptico. Distancias en µm del plano local U, Ojo.
    // Los perfiles son simétricos respecto al corte longitudinal y se indexan de 0 a Radio por |y|.
    struct FSeccionOCT
    {
        double Longitudinal=0.,Radio=0.,CentroSonda=0.,RadioSonda=450.,AreaPaso=0.;
        double Cobertura[257]{},Casquete[257]{},Pared[257]{},Libre[257]{},Exterior[192]{};
        bool Cabe=false;
    };
    bool SeccionOCT(double Isquemia,int32 Plano,FSeccionOCT& Salida);

    // Añade sólo las arterias coronarias superficiales del atlas en reposo, sin rótulos ni latido.
    // El anfitrión puede aplicar a esos vértices la misma transformación que a su pared cerrada.
    void Epicardio(FAstraDibujo& E);

    // Opcional al saltar entre tomas con relojes propios. El rebobinado también reinicia la integración.
    void ReiniciarFlujo();

    // 0 sano, 0.33 placa íntegra, 0.67 rotura con agregado, 1 oclusión.
    // Hematocrito como fracción de volumen (0.35 a 0.60). No gobierna esas cuatro fases.
    void Construir(FAstraDibujo& E,double Nivel,double Segundos,double Isquemia,double Hematocrito=.45);
}

namespace AstraCoronariaFocal
{
    // Figura 2 de Dhawan y cols. K = 4 angiografía, 5 OCT, 6 RM. Frase local continua o -1 en manual.
    // Control elige la segunda adquisición. Sólo geometría docente, sin registro con imágenes clínicas.
    void ConstruirCaso(FAstraDibujo& E,int32 K,double Segundos,double Frase,bool Control,
        FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados);
}
