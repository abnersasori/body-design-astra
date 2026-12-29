#pragma once

#include "CoreMinimal.h"

// Consulta local en lectura. No abre el visor, archivos externos de usuario ni URL.
// Los punteros devueltos pertenecen a la instancia. Son válidos hasta su destrucción.
struct FAstraRedLocal
{
    struct FFuente
    {
        FString Titulo, Url;
    };
    struct FPaso
    {
        int32 N=0;                         // Desde 1. Cero se reserva para la ficha.
        double Inicio=0., Fin=0.;           // Segundos dentro de la narración local.
        FString Nombre, Texto, Comando;    // Comando solo para un salto exacto a este paso.
        TArray<int32> Fuentes;             // Vacío si solo existe bibliografía general.
    };
    struct FVertice
    {
        FString Zona, Pieza, Rotulo, Archivo, SHA256;
        int32 Vertice=INDEX_NONE;
        FVector PosicionCm=FVector::ZeroVector; // Espacio de la superficie del atlas. No es IJK.
    };
    struct FNodo
    {
        FString Id, Tipo, Titulo, Grupo, Resumen, Limite, Origen;
        FString Comando, Instruccion, Base, Panel, Zona, Patologia;
        FString Bloque;
        int32 Pieza=INDEX_NONE;            // ID de pieza, incluido 0. INDEX_NONE para otras fichas.
        int32 N=0;                         // Para ejercicio, número de paso de Base (guía).
        double Inicio=-1., Duracion=-1.;    // Inicio en el bloque de vídeo, o -1 si no procede.
        bool Aproximado=false;             // El documental principal da comienzos enteros.
        TArray<int32> Fuentes, Sale, Entra;
        TArray<FPaso> Pasos;
        TArray<FVertice> Vertices;
    };
    struct FRelacion
    {
        FString Id, Desde, Hasta, Clase, Vinculo, Alcance, Origen;
        int32 PasoDesde=0, PasoHasta=0;
        TArray<int32> Fuentes;
        TArray<FString> Roles;             // Un rol por referencia. Puede ser contexto editorial.
        FString Otro(const FString& Clave) const
        {
            return Clave==Desde ? Hasta : Clave==Hasta ? Desde : FString();
        }
    };
    struct FResultado
    {
        FString Id;
        int32 N=0;
        double Puntos=0.;                  // Orden de búsqueda, sin interpretación clínica.
    };

    bool Cargar();
    bool Lista() const;
    bool ConVectores() const;
    int32 Cantidad() const;
    int32 Enlaces() const;
    int32 Referencias() const;
    const FNodo* Nodo(const FString& Id) const;
    const FPaso* Paso(const FString& Id, int32 N) const;
    const FRelacion* Relacion(int32 Indice) const;
    const FFuente* Fuente(int32 Indice) const;
    FString Resolver(const FString& Clave, int32* Numero=nullptr) const;
    TArray<FResultado> Buscar(const FString& Texto, int32 CantidadMax=12, const FString& Tipo=TEXT("")) const;
    TArray<int32> Vecinos(const FString& Id, const FString& Clase=TEXT("")) const;
    // Devuelve índices de relaciones. Un camino sirve para navegar y no establece causalidad.
    TArray<int32> Ruta(const FString& Inicio, const FString& Fin, int32 MaxEnlaces=8, bool SoloAnatomia=false, bool Dirigida=false) const;

    static FString IdPieza(int32 Numero);
    static FString IdTC(const FString& Mascara);
    static FString IdEstudio(const FString& Patologia);
    static FString IdPregunta(const FString& Guia, int32 Numero);
private:
    TSharedPtr<struct FAstraRedInterna> Datos;
};

