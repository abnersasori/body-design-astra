#include "AstraConsultaCardio.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

// Puente para el lector de la aplicación. Todas las rutas se determinan a
// partir de ProjectDir, Saved y un GUID local. Las palabras del usuario solo
// se escriben en la solicitud UTF-8. No hay consola, navegador ni red.
namespace AstraPuenteCardio {
using FDoc=TSharedPtr<FJsonObject>;
using FLista=TArray<TSharedPtr<FJsonValue>>;
constexpr double TiempoMaximo=120.;
constexpr int64 BytesMaximos=8*1024*1024;
static FString Raiz() {
    return FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(),TEXT("Coordinacion")));
}
static bool Seguro(const FString& ruta) {
    return !ruta.IsEmpty()&&!ruta.Contains(TEXT("\""))&&!ruta.Contains(TEXT("\r"))&&!ruta.Contains(TEXT("\n"));
}
static bool Instalado(const FString& base) {
    auto& fs=IFileManager::Get();
    const TCHAR* fijos[]={TEXT("motor/python.exe"),TEXT("atlas.sqlite3"),
        TEXT("CardioGrafo/consultar.py"),TEXT("CardioGrafo/buscar.py"),TEXT("CardioGrafo/fondo.py"),
        TEXT("CardioGrafo/cardio.sqlite3")};
    for(const TCHAR* f:fijos)if(!fs.FileExists(*FPaths::Combine(base,f)))return false;
    const TCHAR* modelos[]={TEXT("busqueda"),TEXT("cruce")};
    const TCHAR* archivos[]={TEXT("modelo.json"),TEXT("tokenizer.json"),TEXT("pesos.onnx")};
    for(const TCHAR* modelo:modelos){
        FString carpeta=FPaths::Combine(base,modelo);
        if(!fs.FileExists(*FPaths::Combine(carpeta,TEXT("modelo.json"))))
            carpeta=FPaths::Combine(base,TEXT("opciones"),modelo);
        for(const TCHAR* nombre:archivos)if(!fs.FileExists(*FPaths::Combine(carpeta,nombre)))return false;
    }
    return true;
}
static bool Cadena(const FDoc& j,const TCHAR* campo,FString& valor,int32 maximo,bool permiteVacio=false){
    if(!j||!j->HasTypedField<EJson::String>(campo)||!j->TryGetStringField(campo,valor)
       ||valor.Len()>maximo||(!permiteVacio&&valor.IsEmpty()))return false;
    for(int32 i=0;i<valor.Len();++i)if(valor[i]<32&&valor[i]!=TEXT('\n')&&valor[i]!=TEXT('\t'))return false;
    return true;
}
static bool Entero(const FDoc& j,const TCHAR* campo,int32& n){
    double valor=0.;
    if(!j||!j->HasTypedField<EJson::Number>(campo)||!j->TryGetNumberField(campo,valor)
       ||!FMath::IsFinite(valor)||valor<-2147483648.||valor>2147483647.)return false;
    n=static_cast<int32>(valor);
    return double(n)==valor;
}
static bool Objeto(const TSharedPtr<FJsonValue>& campo,FDoc& j){
    const FDoc* v=nullptr;
    if(!campo||campo->Type!=EJson::Object||!campo->TryGetObject(v)||!v||!(*v))return false;
    j=*v;
    return true;
}
static bool IdValido(const FString& id,bool cardio){
    if(id.IsEmpty()||id.Len()>128)return false;
    bool guion=false;
    for(int32 i=0;i<id.Len();++i){
        const TCHAR a=id[i];
        if(a==TEXT('_')){
            if(cardio&&(i==0||guion||i==id.Len()-1))return false;
            guion=true;continue;
        }
        guion=false;
        const bool minuscula=a>=TEXT('a')&&a<=TEXT('z');
        const bool numero=a>=TEXT('0')&&a<=TEXT('9');
        const bool otro=!cardio&&((a>=TEXT('A')&&a<=TEXT('Z'))||a==TEXT(':'));
        if(!minuscula&&!numero&&!otro)return false;
    }
    return true;
}
template<typename Registro>
static bool Punto(const FDoc& j,Registro& r){
    if(!Cadena(j,TEXT("id"),r.Id,128)||!Cadena(j,TEXT("titulo"),r.Titulo,500)
       ||!Cadena(j,TEXT("comando"),r.Comando,160)||!Cadena(j,TEXT("origen"),r.Origen,16)
       ||!Entero(j,TEXT("orden"),r.Orden))return false;
    const bool cardio=r.Origen==TEXT("cardio");
    const bool bypass=r.Origen==TEXT("bypass");
    if(!IdValido(r.Id,cardio||bypass))return false;
    FString destino;
    if(bypass&&r.Orden>=0&&r.Orden<=9999)destino=TEXT("bypass ")+r.Id;
    else if(cardio)destino=TEXT("corazon ")+r.Id;
    else if(r.Origen==TEXT("atlas")&&r.Orden>=0&&r.Orden<=999999){
        destino=TEXT("red ")+r.Id;
        if(r.Orden>0)destino+=FString::Printf(TEXT("@%d"),r.Orden);
    }else return false;
    // No interpretar comandos ajenos, prefijos parciales o instrucciones
    // que hayan sido incluidas en otros campos del documento.
    return r.Comando.Equals(destino,ESearchCase::CaseSensitive);
}
static bool LeerResultado(const FDoc& j,FAstraResultadoCardio& r){
    if(!Punto(j,r)||!Cadena(j,TEXT("pregunta"),r.Pregunta,1600,true)
       ||!Cadena(j,TEXT("texto"),r.Texto,16000,true)||!Cadena(j,TEXT("detalle"),r.Detalle,16000,true)
       ||!Cadena(j,TEXT("limite"),r.Limite,3000,true)||!Cadena(j,TEXT("fuente"),r.Fuente,4096,true)
       ||!Cadena(j,TEXT("familia"),r.Familia,300,true)||!Cadena(j,TEXT("nivel"),r.Nivel,16)
       ||!j->HasTypedField<EJson::Boolean>(TEXT("exacto"))||!j->TryGetBoolField(TEXT("exacto"),r.Exacto)
       ||!j->HasTypedField<EJson::Number>(TEXT("puntaje"))||!j->TryGetNumberField(TEXT("puntaje"),r.Puntaje)
       ||!FMath::IsFinite(r.Puntaje)||r.Puntaje<0.||r.Puntaje>1.)return false;
    if(j->HasField(TEXT("frase_operacion"))){
        if(r.Origen!=TEXT("bypass")||!Entero(j,TEXT("frase_operacion"),r.FraseOperacion)||r.FraseOperacion<0
          ||r.FraseOperacion>=1024||!Cadena(j,TEXT("texto_operacion"),r.TextoRelato,1600))return false;
        // La cita adicional no reemplaza la locución. El atlas coteja el documento local antes de ofrecer el acceso.
        FString pie,accion;
        if(Cadena(j,TEXT("leyenda_operacion"),pie,1500)&&Cadena(j,TEXT("acceso_operacion"),accion,16)){
            r.LeyendaOperacion=MoveTemp(pie);r.AccesoOperacion=MoveTemp(accion);
        }
    }
    if(j->HasField(TEXT("frase_local"))){
        if(r.Origen!=TEXT("cardio")||!Entero(j,TEXT("plano"),r.Plano)||r.Plano!=1000+r.Orden||
          !Entero(j,TEXT("frase_local"),r.FraseLocal)||r.FraseLocal<0||
          !Entero(j,TEXT("frase_global"),r.FraseGlobal)||r.FraseGlobal<0||
          !Cadena(j,TEXT("texto_relato"),r.TextoRelato,1600))return false;
    }
    if(r.Nivel!=TEXT("exacto")&&r.Nivel!=TEXT("relacionado")&&r.Nivel!=TEXT("revisar"))return false;
    if(r.Exacto!=(r.Nivel==TEXT("exacto"))||r.Exacto!=(r.Puntaje==1.))return false;
    const FLista* fuentes=nullptr;
    if(!j->TryGetArrayField(TEXT("fuentes"),fuentes)||!fuentes||fuentes->Num()>256)return false;
    for(const auto& valor:*fuentes){
        FString url;
        if(!valor||valor->Type!=EJson::String||!valor->TryGetString(url)||url.Len()>4096
           ||(!url.StartsWith(TEXT("https://"))&&!url.StartsWith(TEXT("http://"))))return false;
        for(int32 i=0;i<url.Len();++i)if(url[i]<33)return false;
        r.Fuentes.Add(MoveTemp(url));
    }
    if(r.Fuentes.Num()?r.Fuente!=r.Fuentes[0]:!r.Fuente.IsEmpty())return false;
    const FLista* vecinos=nullptr;
    if(!j->TryGetArrayField(TEXT("relaciones"),vecinos)||!vecinos||vecinos->Num()>9)return false;
    TSet<FString> usados;
    usados.Add(r.Comando);
    for(const auto& valor:*vecinos){
        FDoc v;
        FAstraRelacionCardio z;
        if(!Objeto(valor,v)||!Punto(v,z)||!Cadena(v,TEXT("tipo"),z.Tipo,96)
           ||!Cadena(v,TEXT("sentido"),z.Sentido,16)||!Cadena(v,TEXT("detalle"),z.Detalle,4096,true)
           ||usados.Contains(z.Comando))return false;
        if(z.Sentido!=TEXT("entrada")&&z.Sentido!=TEXT("salida")&&z.Sentido!=TEXT("enlace"))return false;
        usados.Add(z.Comando);
        r.Relaciones.Add(MoveTemp(z));
    }
    return true;
}
static bool EstadoValido(const FString& s){
    return s==TEXT("destino_exacto")||s==TEXT("id_ambiguo")||s==TEXT("material_relacionado")
        ||s==TEXT("sin_coincidencia_firme")||s==TEXT("revisar_posible_duplicado")||s==TEXT("sin_duplicado_concluyente");
}
} // namespace AstraPuenteCardio

struct FAstraTrabajoConsultaCardio {
    FProcHandle Proceso;
    FString Id,Entrada,Salida;
    double Inicio=0.;
    int32 Cantidad=6;
    bool Preflight=false;
    void Cerrar(){
        if(!Proceso.IsValid())return;
        if(FPlatformProcess::IsProcRunning(Proceso))FPlatformProcess::TerminateProc(Proceso,false);
        FPlatformProcess::CloseProc(Proceso);
        Proceso=FProcHandle();
    }
    void Limpiar(){
        auto& fs=IFileManager::Get();
        if(!Entrada.IsEmpty())fs.Delete(*Entrada,false,false,true);
        if(!Salida.IsEmpty()){
            fs.Delete(*Salida,false,false,true);
            fs.Delete(*(Salida+TEXT(".tmp")),false,false,true);
        }
    }
    ~FAstraTrabajoConsultaCardio(){Cerrar();Limpiar();}
};

bool FAstraConsultaCardio::Disponible()const {
    return AstraPuenteCardio::Instalado(AstraPuenteCardio::Raiz());
}
bool FAstraConsultaCardio::Ocupada()const{return Trabajo.IsValid();}
void FAstraConsultaCardio::Fallo(const FString& Mensaje){
    Trabajo.Reset();
    Resultados.Reset();Estado=TEXT("error");Aviso.Reset();Error=Mensaje;
}
void FAstraConsultaCardio::Cancelar(){
    if(!Trabajo)return;
    Trabajo->Cerrar();
    Trabajo.Reset();Resultados.Reset();Aviso.Reset();Error.Reset();PreguntaActual.Reset();
    Estado=TEXT("cancelada");Milisegundos=0.;
}
bool FAstraConsultaCardio::Enviar(const FString& Pregunta,const FString& Contexto,int32 Limite,bool Preflight){
    using namespace AstraPuenteCardio;
    if(Ocupada())return false;
    Resultados.Reset();Error.Reset();Aviso.Reset();Milisegundos=0.;
    PreguntaActual=Pregunta.TrimStartAndEnd();
    if(PreguntaActual.IsEmpty()||PreguntaActual.Len()>4000||Contexto.Len()>200||Limite<1||Limite>12){
        Fallo(TEXT("Revisá la pregunta y el límite de resultados."));return false;
    }
    const FString base=Raiz();
    if(!Instalado(base)){
        Fallo(TEXT("Falta el catálogo local de cardiología o uno de sus modelos."));return false;
    }
    auto& fs=IFileManager::Get();
    const FString guardado=FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("ConsultaCardio")));
    if(!fs.DirectoryExists(*guardado)&&!fs.MakeDirectory(*guardado,true)){
        Fallo(TEXT("No se pudo preparar la carpeta local de consultas."));return false;
    }
    Trabajo=MakeShared<FAstraTrabajoConsultaCardio>();
    auto& t=*Trabajo;
    t.Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
    t.Cantidad=Limite;t.Preflight=Preflight;
    const FString entrada=FPaths::Combine(guardado,t.Id+TEXT(".pregunta.json"));
    const FString salida=FPaths::Combine(guardado,t.Id+TEXT(".respuesta.json"));
    if(fs.FileExists(*entrada)||fs.FileExists(*salida)||fs.FileExists(*(salida+TEXT(".tmp")))){
        Fallo(TEXT("Ese archivo de consulta ya existe. Probá nuevamente."));return false;
    }
    t.Entrada=entrada;t.Salida=salida;
    TSharedRef<FJsonObject> j=MakeShared<FJsonObject>();
    // Los nombres exactos de los mandos también se pueden escribir desde F4.
    // Las preguntas libres y las propuestas llegan intactas al índice.
    const FString orden=PreguntaActual.ToLower();
    const bool mapa=!Preflight&&(orden==TEXT("conexiones")||orden==TEXT("laboratorio")||orden==TEXT("laboratorio de conexiones"));
    j->SetStringField(TEXT("pregunta"),mapa?FString(TEXT("bypass laboratorio")):PreguntaActual);
    j->SetStringField(TEXT("contexto"),Contexto);
    j->SetStringField(TEXT("modo"),Preflight?TEXT("preflight"):TEXT("consulta"));
    j->SetNumberField(TEXT("limite"),Limite);
    j->SetStringField(TEXT("peticion"),t.Id);
    FString solicitud;
    const auto escritor=TJsonWriterFactory<>::Create(&solicitud);
    if(!FJsonSerializer::Serialize(j,escritor)
       ||!FFileHelper::SaveStringToFile(solicitud,*t.Entrada,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
        Fallo(TEXT("No se pudo guardar la pregunta temporal."));return false;
    }
    const FString motor=fs.ConvertToAbsolutePathForExternalAppForRead(*FPaths::Combine(base,TEXT("motor/python.exe")));
    const FString lector=fs.ConvertToAbsolutePathForExternalAppForRead(*FPaths::Combine(base,TEXT("CardioGrafo/consultar.py")));
    const FString origen=fs.ConvertToAbsolutePathForExternalAppForRead(*t.Entrada);
    const FString destino=fs.ConvertToAbsolutePathForExternalAppForWrite(*t.Salida);
    if(!Seguro(motor)||!Seguro(lector)||!Seguro(origen)||!Seguro(destino)||!Seguro(base)){
        Fallo(TEXT("No se pudieron resolver las rutas de la aplicación."));return false;
    }
    const FString argumentos=FString::Printf(TEXT("-I -B -X utf8 \"%s\" --entrada \"%s\" --salida \"%s\""),*lector,*origen,*destino);
    t.Inicio=FPlatformTime::Seconds();
    // Es una consulta interactiva. El lector local limita ONNX a un hilo.
    // La prioridad normal evita que otras tareas de fondo bloqueen una pregunta.
    t.Proceso=FPlatformProcess::CreateProc(*motor,*argumentos,false,true,true,nullptr,0,*base,nullptr,nullptr);
    if(!t.Proceso.IsValid()){
        Fallo(TEXT("No se pudo iniciar el lector de la aplicación."));return false;
    }
    Estado=TEXT("buscando");
    return true;
}
bool FAstraConsultaCardio::Actualizar(){
    using namespace AstraPuenteCardio;
    if(!Trabajo)return false;
    auto& t=*Trabajo;
    const double transcurrido=FPlatformTime::Seconds()-t.Inicio;
    if(!t.Proceso.IsValid()){Fallo(TEXT("Se perdió el proceso de consulta."));return true;}
    if(FPlatformProcess::IsProcRunning(t.Proceso)){
        if(transcurrido<TiempoMaximo)return false;
        t.Cerrar();
        Fallo(TEXT("La búsqueda superó dos minutos. Podés volver a intentarlo."));return true;
    }
    int32 retorno=-1;
    const bool conocido=FPlatformProcess::GetProcReturnCode(t.Proceso,&retorno);
    t.Cerrar();
    Milisegundos=1000.*transcurrido;
    if(!conocido||(retorno!=0&&retorno!=2)){
        Fallo(TEXT("El lector local terminó sin publicar un resultado válido."));return true;
    }
    const int64 bytes=IFileManager::Get().FileSize(*t.Salida);
    FString documento;
    FDoc j;
    if(bytes<=0||bytes>BytesMaximos||!FFileHelper::LoadFileToString(documento,*t.Salida)
       ||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(documento),j)||!j){
        Fallo(TEXT("La respuesta del lector está incompleta."));return true;
    }
    FString lector,id,estado,aviso,mensaje,modo;
    int32 version=0;
    bool ok=false;
    if(!Cadena(j,TEXT("lector"),lector,32)||lector!=TEXT("CardioGrafo")
       ||!Entero(j,TEXT("version"),version)||version!=1
       ||!Cadena(j,TEXT("peticion"),id,32)||id!=t.Id
       ||!j->HasTypedField<EJson::Boolean>(TEXT("ok"))||!j->TryGetBoolField(TEXT("ok"),ok)
       ||!Cadena(j,TEXT("estado"),estado,64)||!Cadena(j,TEXT("aviso"),aviso,1024,true)
       ||!Cadena(j,TEXT("error"),mensaje,1024,true)){
        Fallo(TEXT("La respuesta no corresponde a esta consulta."));return true;
    }
    if(!ok||retorno!=0||!mensaje.IsEmpty()){
        if(!ok&&retorno==2&&!mensaje.IsEmpty())Fallo(mensaje);
        else Fallo(TEXT("El lector devolvió un estado incompatible."));
        return true;
    }
    const FLista* filas=nullptr;
    if(!EstadoValido(estado)||!Cadena(j,TEXT("modo"),modo,16)
       ||modo!=(t.Preflight?TEXT("preflight"):TEXT("consulta"))
       ||!j->TryGetArrayField(TEXT("resultados"),filas)||!filas||filas->Num()>t.Cantidad
       ||(estado==TEXT("destino_exacto")&&filas->Num()!=1)){
        Fallo(TEXT("No se reconoció la lista de resultados."));return true;
    }
    TArray<FAstraResultadoCardio> aceptados;
    TSet<FString> destinos;
    for(const auto& valor:*filas){
        FDoc f;
        FAstraResultadoCardio r;
        if(!Objeto(valor,f)||!LeerResultado(f,r)||r.Exacto!=(estado==TEXT("destino_exacto"))||destinos.Contains(r.Comando)){
            Fallo(TEXT("El catálogo devolvió una vista o relación no válida."));return true;
        }
        destinos.Add(r.Comando);
        aceptados.Add(MoveTemp(r));
    }
    Resultados=MoveTemp(aceptados);
    Estado=MoveTemp(estado);Aviso=MoveTemp(aviso);Error.Reset();
    Trabajo.Reset();
    return true;
}

