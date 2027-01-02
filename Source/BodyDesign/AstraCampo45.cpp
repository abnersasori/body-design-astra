// Identidad compartida entre la pared, el injerto y las preparaciones publicadas.
#include "AstraCampo45.h"
#include "Serialization/MemoryReader.h"
#include "Misc/FileHelper.h"
#include "AstraOperacionTinta.h"
#include "AstraInjerto.h"
#include "AstraAccesoTorax.h"
#include "AstraParedVascular.h"
#include "AstraLibroFocal.h"
#include "AstraRed.h"
#include "Circulacion.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformProcess.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "Misc/Compression.h"
#include "AstraQuirofano.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Camera/CameraComponent.h"

namespace A45 {
using V=FVector;
using U=FVector2D;
using O=FAstraOperacion;
using A=FAstraAtlas;
using P=FAstraPintor;
using C=FAstraCampo45;
using M=FAstraPiel;
using E=FAstraDibujo;
using J=AstraDatos::FObjeto;
using namespace TintaPuente;
inline FString S(const J& d,const TCHAR* key){return AstraDatos::Cadena(d,key);}
inline FString BuscarPor(const FString& t){return AstraNormaliza(t).TrimStartAndEnd();}
struct FDetalle4D {
    FString Id,Boton,Pista,Relacion;
    V Minimo=V::ZeroVector,Maximo=V(1.),Marca=V::ZeroVector;
};
struct Foto {
    int Orden4D=0;
    TArray<FDetalle4D> Partes;
    FString Id,Archivo,Region,Titulo,Tipo,Pista,Relacion,Limite,Autor,Anio,Figura,Url,Licencia,DOI,Estructura,Normal,Obra;
    int32 Pieza=-1,Estacion=-1;
    V Centro=V::ZeroVector,Tam=V(1.),Marca=V::ZeroVector;
    double Giro=-90.,Elev=4.;
    TArray<int32> Entorno;
    TArray<FString> Relacionadas;
};
static bool AdmiteTC(const Foto& f){
    // Las mismas asociaciones que en la arista de evidencia del índice.
    return f.Id==TEXT("to14")||f.Id==TEXT("to15")||f.Id==TEXT("to16")||f.Id==TEXT("to18")||(f.Orden4D>0&&f.Pieza==1081);
}
struct Catalogo {
    TArray<Foto> Actas;
    TMap<int,int> Lecturas;
    TArray<FString> Regiones;
    TMap<FString,int> PorNombre;
    TMap<int32,FString> Rotulo;
    TMap<int32,FVector> Centro,Superficie;
    TMap<int32,TArray<int>> PorPieza;
    bool Correcto=false;
    static V Punto(const J& j,const TCHAR* key){
        const TArray<TSharedPtr<FJsonValue>>* serie=nullptr;
        if(!j->TryGetArrayField(key,serie)||serie->Num()!=3)return V::ZeroVector;
        return V((*serie)[0]->AsNumber(),(*serie)[1]->AsNumber(),(*serie)[2]->AsNumber());
    }
    static bool Nombre(const FString& s){
        for(TCHAR c:s)if(!FChar::IsAlnum(c)&&c!=TEXT('_')&&c!=TEXT('.')&&c!=TEXT('-'))return false;
        return !s.Contains(TEXT(".."))&&s.Len()<=60&&(s.EndsWith(TEXT(".png"))||s.EndsWith(TEXT(".jpg")));
    }
    bool Leer(){
        const J d=AstraDatos::Leer(TEXT("operacion/laminas/atlas45.json"));
        if(!d||!d->HasField(TEXT("laminas"))||!d->HasField(TEXT("piezas")))return false;
        TMap<int,V> tam;
        for(auto& w:d->GetArrayField(TEXT("piezas"))){
            const auto& j=w->AsObject();if(!j)return false;
            const int id=int(j->GetNumberField(TEXT("id")));
            Rotulo.Add(id,S(j,TEXT("titulo")));Centro.Add(id,Punto(j,TEXT("centro")));tam.Add(id,Punto(j,TEXT("tam")));
        }
        if(const J puntos=AstraDatos::Leer(TEXT("operacion/laminas/anclas45.json"))){
            if(puntos->HasField(TEXT("anclas")))for(auto& item:puntos->GetArrayField(TEXT("anclas"))){
                const auto& j=item->AsObject();if(!j)continue;
                Superficie.Add(int(j->GetNumberField(TEXT("id"))),Punto(j,TEXT("punto")));
            }
        }
        for(auto& w:d->GetArrayField(TEXT("laminas"))){
            const auto& j=w->AsObject();if(!j)return false;
            Foto f;
            f.Id=S(j,TEXT("id"));f.Archivo=S(j,TEXT("archivo"));
            f.Region=S(j,TEXT("region"));f.Titulo=S(j,TEXT("titulo"));f.Tipo=S(j,TEXT("tipo"));
            f.Estructura=S(j,TEXT("estructura"));f.Pista=S(j,TEXT("pista"));
            f.Relacion=S(j,TEXT("relacion"));f.Limite=S(j,TEXT("limite"));
            f.Autor=S(j,TEXT("autor"));f.Anio=S(j,TEXT("anio"));f.Figura=S(j,TEXT("figura"));
            f.Obra=S(j,TEXT("obra"));f.DOI=S(j,TEXT("doi"));f.Licencia=S(j,TEXT("licencia"));f.Url=S(j,TEXT("url"));
            f.Marca=Punto(j,TEXT("marca"));f.Pieza=int(j->GetNumberField(TEXT("pieza")));
            if(f.Id.IsEmpty()||PorNombre.Contains(f.Id)||!Nombre(f.Archivo)||!Centro.Contains(f.Pieza)||
               !f.Url.StartsWith(TEXT("https://"))||f.Pista.IsEmpty())return false;
            if(!f.Archivo.StartsWith(TEXT("Pared43_Fig")))f.Archivo=TEXT("laminas/")+f.Archivo;
            f.Centro=Centro.FindRef(f.Pieza);f.Tam=tam.FindRef(f.Pieza);
            f.Giro=j->GetNumberField(TEXT("giro"));f.Elev=j->GetNumberField(TEXT("elevacion"));
            f.Estacion=int(j->GetNumberField(TEXT("estacion")));
            if(j->HasField(TEXT("lectura4d"))){
                f.Orden4D=int(j->GetNumberField(TEXT("lectura4d")));
                if(f.Orden4D<=0||Lecturas.Contains(f.Orden4D)||!j->HasField(TEXT("recuadros")))return false;
                for(const auto& elem:j->GetArrayField(TEXT("recuadros"))){
                    auto obj=elem->AsObject();
                    if(!obj)return false;
                    FDetalle4D rec;
                    rec.Id=S(obj,TEXT("id"));rec.Boton=S(obj,TEXT("boton"));rec.Pista=S(obj,TEXT("pista"));rec.Relacion=S(obj,TEXT("relacion"));
                    rec.Minimo=Punto(obj,TEXT("desde"));rec.Maximo=Punto(obj,TEXT("hasta"));rec.Marca=Punto(obj,TEXT("marca"));
                    if(rec.Id.IsEmpty()||rec.Boton.IsEmpty()||rec.Pista.IsEmpty()||rec.Relacion.IsEmpty()||
                        rec.Minimo.X<0.||rec.Minimo.Y<0.||rec.Maximo.X>1.||rec.Maximo.Y>1.||
                        rec.Minimo.X>=rec.Maximo.X||rec.Minimo.Y>=rec.Maximo.Y||
                        rec.Marca.X<rec.Minimo.X||rec.Marca.Y<rec.Minimo.Y||rec.Marca.X>rec.Maximo.X||rec.Marca.Y>rec.Maximo.Y)return false;
                    f.Partes.Add(MoveTemp(rec));
                }
                if(f.Partes.IsEmpty()||f.Partes.Num()>9||f.Estacion<0||f.Estacion>3)return false;
                Lecturas.Add(f.Orden4D,Actas.Num());
            }
            for(const auto& e:j->GetArrayField(TEXT("vecinos"))){
                const int id=int(e->AsNumber());
                if(Centro.Contains(id)&&id!=f.Pieza)f.Entorno.AddUnique(id);
            }
            for(const auto& e:j->GetArrayField(TEXT("pares")))f.Relacionadas.Add(e->AsString());
            f.Normal=BuscarPor(f.Titulo+TEXT(" ")+f.Region+TEXT(" ")+f.Estructura+TEXT(" ")+f.Tipo+TEXT(" ")+f.Id+TEXT(" ")+Rotulo.FindRef(f.Pieza)+TEXT(" ")+FString::FromInt(f.Pieza));
            PorNombre.Add(f.Id,Actas.Num());PorPieza.FindOrAdd(f.Pieza).Add(Actas.Num());
            Regiones.AddUnique(f.Region);Actas.Add(MoveTemp(f));
        }
        for(int k=1;k<=Lecturas.Num();++k)if(!Lecturas.Contains(k))return false;
        return !Actas.IsEmpty();
    }
};
}
struct FAstraCampo45Datos : A45::Catalogo {
    FAstraCampo45Datos(){Correcto=Leer();}
};
#include "AstraCampoBusqueda45.inl"
#include "AstraAngio45.inl"
#include "AstraCampoMalla45.inl"
#include "AstraVisita45.inl"
#include "AstraCampoAccion45.inl"
#include "AstraCampoPantalla45.inl"
#include "AstraAngioPanel45.inl"
