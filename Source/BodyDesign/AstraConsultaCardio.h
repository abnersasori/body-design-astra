#pragma once

#include "CoreMinimal.h"

struct FAstraTrabajoConsultaCardio;

struct FAstraRelacionCardio {
    FString Id,Titulo,Comando,Origen,Tipo,Sentido,Detalle;
    int32 Orden=0;
};

struct FAstraResultadoCardio {
    FString Id,Titulo,Pregunta,Texto,Detalle,Limite,Fuente,Comando,Origen,Familia,Nivel;
    int32 Orden=0;
    FString TextoRelato;
    FString LeyendaOperacion,AccesoOperacion;
    int32 FraseOperacion=INDEX_NONE;
    int32 Plano=INDEX_NONE,FraseLocal=INDEX_NONE,FraseGlobal=INDEX_NONE;
    bool Exacto=false;
    double Puntaje=0.;
    TArray<FString> Fuentes;
    TArray<FAstraRelacionCardio> Relaciones;
};

// Una consulta por instancia. Mantener el objeto entre repintados del visor.
// No abre ventanas ni aplica una orden de navegación. Solo devuelve destinos.
struct FAstraConsultaCardio {
    // Enviar devuelve false si ya hay un proceso o si hubo un fallo inicial.
    bool Enviar(const FString& Pregunta,const FString& Contexto=FString(),
                int32 Limite=6,bool Preflight=false);
    // Llamar desde el visor. True una vez al recibir una respuesta o fallo.
    bool Actualizar();
    void Cancelar();
    bool Ocupada()const;
    bool Disponible()const;

    FString Estado=TEXT("inactiva");
    FString Aviso,Error,PreguntaActual;
    double Milisegundos=0.;
    TArray<FAstraResultadoCardio> Resultados;
private:
    TSharedPtr<FAstraTrabajoConsultaCardio> Trabajo;
    void Fallo(const FString& Mensaje);
};

