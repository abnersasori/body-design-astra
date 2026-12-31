#pragma once
#include "CoreMinimal.h"
#include "InputCoreTypes.h"

struct FAstraOperacion;
struct FAstraAtlas;
struct FAstraPintor;

// El banco y los vecinos se derivan del grafo y de embeddings E5 de la misma
// edición. La duda de una persona permanece aparte del contenido revisado.
struct FAstraPreguntas {
    using O=FAstraOperacion;
    using A=FAstraAtlas;
    struct Ficha{
        FString Escena,Nombre,Sector,Texto,Motivo,Busca,Auxiliar;
        int32 Frase=0;
    };
    struct Orden{
        TArray<int32> Destinos;
        TArray<FString> Tipo;
    };
    struct PuntoLectura{
        FString Escena,Titulo,Consulta,Clase,Id,Fecha,Version;
        int32 Frase=0;
        double Seg=0.,Zoom=1.,Giro=0.,Elev=0.,Herida=1.,Instante=0.;
        bool Prueba=false,Control=false,Resuelta=false;
    };
    TArray<Ficha> Banco;
    TMap<FString,Orden> Rutas;
    TArray<PuntoLectura> Listado;
    TArray<int32> Filas;
    TArray<FString> Razones;
    PuntoLectura Vuelta;
    FString Anterior,Posicion,Aviso,Huella,Directorio;
    int32 Modo=0,Cursor=0,Pagina=0,Elegida=-1;
    // La página de dudas guardadas es independiente de la navegación didáctica.
    int32 BloqueLectura=0,BloquesLectura=1;
    bool Cargado=false,Ensayo=false;
    TMap<FString,FString> ArchivoEnsayo;
    static FAstraPreguntas& De(O& o);
    static void Abrir(O& o,A& a);
    static bool Mandar(O& o,A& a,const FString& c);
    static bool Tecla(O& o,A& a,const FKey& k,bool control);
    static bool Pintar(O& o,FAstraPintor& p,double x,double y,double w);
    static bool Editando(const O& o);
    void Leer(const A& a);
    void LeerDudas();
    void Ordenar(O& o,const A& a,int32 Bloque=INDEX_NONE);
    void Guardar(O& o,A& a,const FString& clase);
    bool Escribir(const PuntoLectura& n);
    bool Regresar(O& o,A& a,const PuntoLectura& n,bool buscar);
    bool Mostrar(O& o,A& a,int32 i);
    PuntoLectura Tomar(const O& o,const A& a)const;
    int32 Pendientes()const;
};

