#pragma once
#include "CoreMinimal.h"

struct FAstraPintor;
struct FAstraEstadoLectorClinico;

// Estudio guiado, sin datos de pacientes de la app ni decisiones clínicas.
// Etapa usa índices 0..15. Repetir una etapa restablece la vista inicial.
// La comparación de imágenes utiliza una lámina local, sin acceder a la red.
struct FAstraLectorClinico {
    static constexpr int32 Cantidad=16;
    void Pintar(FAstraPintor& p,double x,double y,double ancho,double alto);
    bool Par3D()const;
    bool Control()const;
    double Instante()const;
    void Pareja(FAstraPintor& p,double x,double y,double ancho,double alto,bool film);
    bool Orden(const FString& codigo,double fraccion);
    bool Rueda(double delta);
    FString Seleccion()const;
    void Etapa(int32 k);
    // Índice local desde 0 más el progreso de la frase. Sin reloj adicional.
    // Usar tras Etapa(k). Manual conserva la opción que se estaba leyendo.
    void Guiar(double fraseContinua);
    void Manual();
    int32 PasoActual()const;
    FString Pregunta()const;
    TFunction<void(FAstraLectorClinico&)> MemoriaDeLectura()const;
private:
    TSharedPtr<FAstraEstadoLectorClinico> Estado;
    FAstraEstadoLectorClinico& Abrir();
};

