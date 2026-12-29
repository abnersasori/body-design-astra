#pragma once
#include "CoreMinimal.h"

struct FAstraDibujo;
struct FAstraPintor;
struct FAstraAbdomenInterno;

// Anatomía del GLB, cortes geométricos del atlas y figuras publicadas, sin
// registro paciente/atlas. Las coordenadas de la cámara se expresan en cm.
struct FAstraCorteAbdomen {
    void Construir(FAstraDibujo& e,double dt,double x,double y,double ancho,double alto);
    void Pintar(FAstraPintor& p,double x,double y,double ancho,double alto,double frase=-1.,bool pelicula=false);
    bool Orden(const FString& codigo,double fraccion);
    bool Rueda(double delta);
    FString Seleccion()const;

    FVector Centro()const;
    // Alto visible del rectángulo dado a Construir, en el plano de Centro.
    double Alto()const;
    double Giro()const;
    double Elevacion()const;
    double FraccionX()const;
    double FraccionY()const;
    // Llamar después de posicionar la cámara, antes de Pintar. Distancia a
    // Centro proyectada sobre el eje óptico, sin sumar el desplazamiento XY.
    void ConsultaAxial(FAstraPintor& p,int32 indice,double x,double y,double w,double h,double lupa);
    void Optica(double distanciaCm,bool centroOptico=false);

    void Tiempo(double segundos);
    double Tiempo()const;
    double Duracion()const;
    void Pausa(bool detenida);
    bool EnPausa()const;
    // Índice de etapa 0..8. Salta a la vista de lectura y detiene el reloj.
    void Etapa(int32 indice);
    int32 Etapa()const;
    TFunction<void(FAstraCorteAbdomen&)> MemoriaDeLectura()const;
private:
    TSharedPtr<FAstraAbdomenInterno> Estado;
    FAstraAbdomenInterno& Abrir();
};
