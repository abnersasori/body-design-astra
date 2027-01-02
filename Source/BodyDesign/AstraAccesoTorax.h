#pragma once
#include "CoreMinimal.h"

struct FAstraDibujo;

// Coordenadas del atlas. +X corresponde a la izquierda de la persona,
// +Y a la cara anterior, +Z a la cabeza. No necesita Capas del atlas.
namespace AstraAccesoTorax
{
    // Referencias de la pieza 893. La pared y el origen arterial se pueden
    // dibujar sin volver a crear el tramo que se moviliza en la ampliación T.
    // La fuga y el volumen son adimensionales. Se calculan en AstraBarreraPiel.
    void PielTorax(FAstraDibujo& E,int32 Plano,double U,double Segundos,double Escape,double Visible,
                   FVector& CentroCM,double& AltoCM,double& GiroGrados,double& ElevGrados);
    bool AtlasParedListo();
    void Cayado(FAstraDibujo& E);
    void HombroIzquierdo(FAstraDibujo& E);
    void VentanaCampo(FAstraDibujo& e,double segundos);
    FVector MamariaOriginal(double Z);
    FVector DorsoEsternon(double Z);
    // Punto sobre los músculos intercostales del mismo modelo. X y Z antes de abrir.
    FVector ParedProfunda(double X,double Z,double Apertura);
    void Lecho(FAstraDibujo& E,double Apertura,double Segundos,bool Frente,bool UnLado=false,bool YaDibujada=false);

    struct Seguimiento {
        double Cerca=0.,Visible=-1.,Punta=0.,Contacto=0.;
        // 0 conserva la cámara de operación, 1 completa la de la lupa.
        double VistaDeLaLupa=1.;
        bool Plano=false,Esqueleto=false,Mapa=false,Detalle=false;
    };
    // El anfitrión llama a Inicia() una sola vez antes de construir el plano.
    // Secuencia frontal 0 ubicación, 1 piel, 6 esternotomía, 2 separación,
    // 7 pericardio. Vista 3 posterior independiente. 4 cierre y 5 cicatriz.
    // La fase 6 usa E.Piel[1] translúcida desde U=0,58 hasta antes de 0,90.
    void Construir(FAstraDibujo& E, int32 Fase, double U, double Segundos,
                   FVector& CentroCM, double& AltoCM, double& GiroGrados, double& ElevGrados, const Seguimiento* Enlace=nullptr);
}
