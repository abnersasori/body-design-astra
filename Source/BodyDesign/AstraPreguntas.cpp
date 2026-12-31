#include "AstraPreguntas.h"
#include "AstraOperacionTinta.h"
#include "AstraRed.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using D=FAstraPreguntas;
namespace ConsultasDeOperacion {
using Lugar=D::PuntoLectura;
static FString Normal(const FString& s){
    FString cadena=AstraNormaliza(s);
    for(auto& x:cadena)if(!FChar::IsAlnum(x))x=TEXT(' ');
    TArray<FString> palabras;cadena.ParseIntoArrayWS(palabras);
    return FString::Join(palabras,TEXT(" "));
}
static FString Ruta(const D::O& o,const D::A& a){
    const int32 pos=o.Portada()?0:o.FraseObservable();
    return a.Cap().Id.Mid(3)+TEXT("/")+FString::FromInt(pos);
}
static FString Grabar(const Lugar& r){
    auto z=MakeShared<FJsonObject>();
    z->SetNumberField(TEXT("formato"),1);
    z->SetStringField(TEXT("id"),r.Id);
    z->SetStringField(TEXT("fecha"),r.Fecha);
    z->SetStringField(TEXT("indice"),r.Version);
    z->SetStringField(TEXT("escena"),r.Escena);
    z->SetStringField(TEXT("titulo"),r.Titulo);
    z->SetStringField(TEXT("pregunta"),r.Consulta);
    z->SetStringField(TEXT("falta"),r.Clase);
    z->SetNumberField(TEXT("frase"),r.Frase);
    z->SetNumberField(TEXT("segundo"),r.Seg);
    z->SetNumberField(TEXT("zoom"),r.Zoom);
    z->SetNumberField(TEXT("giro"),r.Giro);
    z->SetNumberField(TEXT("elevacion"),r.Elev);
    z->SetBoolField(TEXT("ensayo"),r.Prueba);
    z->SetBoolField(TEXT("control"),r.Control);
    z->SetNumberField(TEXT("profundidad"),r.Herida);
    z->SetNumberField(TEXT("tiempo_relativo"),r.Instante);
    z->SetBoolField(TEXT("resuelta"),r.Resuelta);
    FString s;
    const auto w=TJsonWriterFactory<>::Create(&s);
    if(!FJsonSerializer::Serialize(z,w))return FString();
    return s;
}
static bool LeerPunto(const FString& b,const FString& archivo,Lugar& r){
    if(b.IsEmpty()||b.Len()>8192)return false;
    TSharedPtr<FJsonObject> z;
    if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(b),z)||!z)return false;
    auto num=[&](const TCHAR* k,double& d,double lo,double hi){
        return z->TryGetNumberField(k,d)&&FMath::IsFinite(d)&&d>=lo&&d<=hi;
    };
    double ver=0.,pos=0.;FGuid id;
    if(!num(TEXT("formato"),ver,1.,1.)||!num(TEXT("frase"),pos,0.,9999.)||int32(pos)!=pos||
       !z->TryGetStringField(TEXT("id"),r.Id)||!FGuid::ParseExact(r.Id,EGuidFormats::Digits,id)||archivo!=r.Id+TEXT(".json")||
       !z->TryGetStringField(TEXT("fecha"),r.Fecha)||r.Fecha.Len()>40||
       !z->TryGetStringField(TEXT("indice"),r.Version)||r.Version.Len()!=64||
       !z->TryGetStringField(TEXT("escena"),r.Escena)||r.Escena.IsEmpty()||r.Escena.Len()>80||
       !z->TryGetStringField(TEXT("titulo"),r.Titulo)||r.Titulo.Len()>250||
       !z->TryGetStringField(TEXT("pregunta"),r.Consulta)||r.Consulta.Len()>195||Normal(r.Consulta).IsEmpty()||
       !z->TryGetStringField(TEXT("falta"),r.Clase)||r.Clase.Len()>32||
       !num(TEXT("segundo"),r.Seg,0.,86400.)||!num(TEXT("zoom"),r.Zoom,.005,1.e4)||
       !num(TEXT("giro"),r.Giro,-1.e8,1.e8)||!num(TEXT("elevacion"),r.Elev,-3.e3,3.e3)||
       !num(TEXT("profundidad"),r.Herida,0.,1.)||!num(TEXT("tiempo_relativo"),r.Instante,0.,1.)||
       !z->TryGetBoolField(TEXT("ensayo"),r.Prueba)||!z->TryGetBoolField(TEXT("control"),r.Control)||
       !z->TryGetBoolField(TEXT("resuelta"),r.Resuelta))return false;
    r.Frase=int32(pos);return true;
}
static bool Coincidencia(const FString& q,const D::O& o){
    return !q.IsEmpty()&&q==o.Busca.PreguntaActual&&!o.Busca.Resultados.IsEmpty();
}
static bool Cerca(const FString& corta,const TCHAR* larga,int tam){
    // Tolera una tecla omitida, repetida, cambiada o dos contiguas invertidas
    // en el prefijo. La búsqueda de preguntas libres sigue usando E5.
    const int n=corta.Len();
    if(n<4||tam<n-1)return false;
    int i=0;while(i<FMath::Min(n,tam)&&corta[i]==larga[i])++i;
    if(i==n||i==tam)return true;
    auto resto=[&](int a,int b){
        if(n-a>tam-b)return false;
        while(a<n)if(corta[a++]!=larga[b++])return false;
        return true;
    };
    return resto(i+1,i+1)||resto(i+1,i)||resto(i,i+1)||
        (i+1<n&&i+1<tam&&corta[i]==larga[i+1]&&corta[i+1]==larga[i]&&resto(i+2,i+2));
}
static bool Aproxima(const FString& corta,const FString& larga){
    if(corta.Len()<4)return false;
    const TCHAR* b=*larga;
    while(*b){
        const TCHAR* e=b;while(*e&&*e!=TEXT(' '))++e;
        if(Cerca(corta,b,int(e-b)))return true;
        b=e+(*e?1:0);
    }
    return false;
}
static FString Etiqueta(const FString& t){
    if(t==TEXT("guia"))return TEXT("En esta ruta");
    if(t==TEXT("enlace"))return TEXT("En el grafo");
    if(t==TEXT("vecino"))return TEXT("Paso cercano");
    if(t==TEXT("actual"))return TEXT("Este paso");
    if(t==TEXT("texto"))return TEXT("Por tu texto");
    return TEXT("Tema afín");
}
}
FAstraPreguntas& D::De(O& o){
    if(!o.Dudas)o.Dudas=MakeShared<D>();
    return *o.Dudas;
}
void D::Leer(const A& a){
    if(Cargado)return;
    Cargado=true;
    Directorio=FPaths::ProjectSavedDir()/TEXT("Preguntas")/TEXT("Operacion");
    LeerDudas();
    const auto fuente=AstraDatos::Leer(a.Indice.Contains(TEXT("by_pared"))?TEXT("operacion/preguntas43.json"):a.Indice.Contains(TEXT("by_borde"))?
        TEXT("operacion/preguntas42.json"):TEXT("operacion/preguntas41.json"));
    if(!fuente||fuente->GetNumberField(TEXT("version"))!=1.)return;
    Huella=fuente->GetStringField(TEXT("banco"));
    TArray<Ficha> registro;
    for(const auto& v:fuente->GetArrayField(TEXT("preguntas"))){
        const auto z=v->AsObject();if(!z)return;
        auto& e=registro.AddDefaulted_GetRef();
        e.Escena=z->GetStringField(TEXT("escena"));e.Frase=int(z->GetNumberField(TEXT("frase")));
        e.Nombre=z->GetStringField(TEXT("nombre"));e.Sector=z->GetStringField(TEXT("seccion"));
        e.Texto=z->GetStringField(TEXT("pregunta"));e.Motivo=z->GetStringField(TEXT("porque"));
        const auto* origen=a.Indice.Find(TEXT("by_")+e.Escena);
        if(!origen||!a.Capitulos.IsValidIndex(*origen)||!a.Capitulos[*origen].Inicio.IsValidIndex(e.Frase)||
           e.Texto.IsEmpty()||e.Texto.Len()>195||e.Motivo.IsEmpty())return;
        e.Busca=ConsultasDeOperacion::Normal(e.Texto);
        e.Auxiliar=ConsultasDeOperacion::Normal(e.Sector+TEXT(" ")+e.Nombre+TEXT(" ")+e.Motivo);
    }
    TMap<FString,Orden> mapa;
    for(const auto& v:fuente->GetArrayField(TEXT("contextos"))){
        const auto z=v->AsObject();if(!z)return;
        const auto r=z->GetStringField(TEXT("ruta"));
        if(mapa.Contains(r))return;
        auto& c=mapa.Add(r);
        for(const auto& i:z->GetArrayField(TEXT("items"))){
            const int n=int(i->AsNumber());
            if(!registro.IsValidIndex(n)||c.Destinos.Contains(n))return;
            c.Destinos.Add(n);
        }
        for(const auto& i:z->GetArrayField(TEXT("tipos")))c.Tipo.Add(i->AsString());
        if(c.Destinos.Num()!=c.Tipo.Num()||c.Tipo.Num()<4)return;
    }
    Banco=MoveTemp(registro);Rutas=MoveTemp(mapa);
}
void D::LeerDudas(){
    using namespace ConsultasDeOperacion;
    Listado.Reset();
    auto cargar=[&](const FString& key,const FString& raw){
        PuntoLectura n;
        if(LeerPunto(raw,key,n))Listado.Add(MoveTemp(n));
    };
    if(Ensayo){for(const auto& kv:ArchivoEnsayo)cargar(kv.Key,kv.Value);}
    else{
        TArray<FString> nombres;
        auto& fs=IFileManager::Get();
        fs.FindFiles(nombres,*(Directorio/TEXT("*.json")),true,false);
        for(const auto& f:nombres){
            FGuid id;
            if(f.Len()!=37||!FGuid::ParseExact(f.Left(32),EGuidFormats::Digits,id))continue;
            const auto ruta=Directorio/f;
            if(fs.FileSize(*ruta)>12288)continue;
            FString raw;
            if(FFileHelper::LoadFileToString(raw,*ruta))cargar(f,raw);
        }
    }
    Listado.Sort([](const PuntoLectura& u,const PuntoLectura& v){
        if(u.Resuelta!=v.Resuelta)return !u.Resuelta;
        return u.Fecha>v.Fecha;
    });
}
int32 D::Pendientes()const{int32 n=0;for(const auto& d:Listado)n+=!d.Resuelta;return n;}
bool D::Escribir(const PuntoLectura& n){
    using namespace ConsultasDeOperacion;
    const FString nombre=n.Id+TEXT(".json"),contenido=Grabar(n);
    PuntoLectura cotejo;
    if(!LeerPunto(contenido,nombre,cotejo)||cotejo.Consulta!=n.Consulta||cotejo.Resuelta!=n.Resuelta)return false;
    if(Ensayo){ArchivoEnsayo.Add(nombre,contenido);return true;}
    auto& fs=IFileManager::Get();if(!fs.MakeDirectory(*Directorio,true))return false;
    const auto destino=Directorio/nombre;
    const auto intermedio=FPaths::CreateTempFilename(*Directorio,TEXT("Duda"),TEXT(".part"));
    if(!FFileHelper::SaveStringToFile(contenido,*intermedio,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)||
       !fs.Move(*destino,*intermedio,true,false,false,true)){
        fs.Delete(*intermedio,false,false,true);return false;
    }
    return true;
}



D::PuntoLectura D::Tomar(const O& o,const A& a)const{
    PuntoLectura v;
    v.Escena=a.Cap().Id.Mid(3);
    v.Titulo=a.Cap().Titulo;v.Frase=FMath::Max(0,o.Frase);v.Seg=a.Tiempo;v.Zoom=a.Zoom;v.Giro=a.Giro;v.Elev=a.Elevacion;
    v.Consulta=o.Texto.TrimStartAndEnd().Left(195);
    v.Prueba=o.PruebaPiel;v.Control=o.ControlPiel;v.Instante=o.RelojPiel;v.Herida=o.NivelPiel;
    if(o.ClasePiel&&o.LeccionesPiel().IsValidIndex(v.Frase))v.Titulo=o.PruebaPiel?TEXT("Laboratorio de piel"):o.LeccionesPiel()[v.Frase].Titulo;
    if(o.Portada()){v.Titulo=TEXT("Inicio de Operación");v.Frase=0;v.Seg=0.;}
    v.Version=Huella;
    return v;
}
void D::Guardar(O& o,A& a,const FString& clase){
    using namespace ConsultasDeOperacion;
    auto n=Tomar(o,a);n.Clase=clase;
    if(Normal(n.Consulta).IsEmpty()){Modo=0;Aviso=TEXT("Escribí primero la pregunta que querés guardar.");return;}
    LeerDudas();
    for(int i=0;i<Listado.Num();++i){
        const auto& z=Listado[i];
        if(!z.Resuelta&&z.Escena==n.Escena&&z.Frase==n.Frase&&z.Clase==clase&&z.Prueba==n.Prueba&&
           (!n.Prueba||(z.Control==n.Control&&FMath::Abs(z.Herida-n.Herida)<.001&&FMath::Abs(z.Instante-n.Instante)<.001))&&
           Normal(z.Consulta)==Normal(n.Consulta)){
            Modo=2;Pagina=i/3;Aviso=TEXT("Ya está guardada en este punto. Conservamos la primera anotación.");return;
        }
    }
    n.Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);n.Fecha=FDateTime::UtcNow().ToIso8601();
    if(!Escribir(n)){Aviso=TEXT("No se pudo guardar en este equipo. La pregunta sigue arriba.");return;}
    LeerDudas();Modo=2;Pagina=0;Aviso=TEXT("Duda guardada en este equipo. Cuando encuentres la respuesta, podés marcarla como resuelta.");
}
bool D::Regresar(O& o,A& a,const PuntoLectura& n,bool buscar){
    const FString cap=TEXT("by_")+n.Escena;
    const auto* ix=a.Indice.Find(cap);
    if(!ix||!a.Capitulos.IsValidIndex(*ix)||a.Capitulos[*ix].Seccion!=TEXT("bypass"))return false;
    const auto& c=a.Capitulos[*ix];
    if(n.Escena!=TEXT("inicio")&&!c.Inicio.IsValidIndex(n.Frase))return false;
    if(n.Escena==TEXT("inicio"))o.Cambiar(a,TEXT("inicio"));
    else o.Derivar(a,TEXT("bypass ")+n.Escena,n.Frase);
    if(a.Cap().Id!=cap)return false;
    if(!a.Pausa)a.CambiarPausa();
    if(c.Inicio.IsValidIndex(n.Frase)){
        const double t=c.Inicio[n.Frase],fin=c.Inicio.IsValidIndex(n.Frase+1)?c.Inicio[n.Frase+1]:c.Duracion;
        a.MoverTiempo(n.Seg>=t&&n.Seg<fin?n.Seg:t);
    }
    if(o.ClasePiel){
        o.PruebaPiel=n.Prueba;o.ControlPiel=n.Control;o.NivelPiel=n.Herida;o.RelojPiel=n.Instante;
        o.CorrePiel=false;o.VeniaPausada=true;o.ActualizarPiel(a,0.);
    }
    a.Giro=n.Giro;a.Elevacion=n.Elev;a.Zoom=o.Acercar=n.Zoom;
    o.Texto=n.Consulta;o.Busca.Resultados.Reset();o.Busca.PreguntaActual.Reset();o.Propuesta=false;
    if(buscar){
        o.Menu(a,TEXT("buscar"));
        Aviso=TEXT("Recuperamos el punto y tu pregunta. Presioná Intro para consultar el índice actual.");
    }
    return true;
}
bool D::Mostrar(O& o,A& a,int32 i){
    if(!Filas.IsValidIndex(i)||!Banco.IsValidIndex(Filas[i])||o.Busca.Ocupada())return false;
    const auto r=Banco[Filas[i]];auto punto=Tomar(o,a);
    if(punto.Consulta.IsEmpty())punto.Consulta=r.Texto;
    // Una solicitud F4 se resuelve por ID estable de escena y ordinal de frase.
    // Nunca se ejecuta texto escrito por la persona como una ruta de archivo.
    o.Derivar(a,TEXT("bypass ")+r.Escena,r.Frase);
    if(a.Cap().Id!=TEXT("by_")+r.Escena){Aviso=TEXT("La escena no está disponible.");return false;}
    Vuelta=MoveTemp(punto);o.Texto.Reset();o.Busca.Resultados.Reset();o.Busca.PreguntaActual.Reset();o.Propuesta=false;
    Modo=0;Elegida=INDEX_NONE;return true;
}
void D::Ordenar(O& o,const A& a,int32 Bloque){
    using namespace ConsultasDeOperacion;
    const FString pos=Ruta(o,a);
    if(Bloque==INDEX_NONE&&pos==Posicion&&o.Texto==Anterior)return;
    if(pos!=Posicion||o.Texto!=Anterior)Bloque=0;
    BloquesLectura=1;BloqueLectura=0;
    if(Anterior!=o.Texto){Elegida=INDEX_NONE;Aviso.Reset();if(!o.Busca.Ocupada())o.Estado.Reset();}
    Posicion=pos;Anterior=o.Texto;Filas.Reset();Razones.Reset();Cursor=0;
    const auto* ruta=Rutas.Find(pos);
    if(!ruta)ruta=Rutas.Find(TEXT("inicio/0"));
    if(!ruta)return;
    const FString q=Normal(o.Texto);
    TArray<FString> palabras;q.ParseIntoArrayWS(palabras);
    struct Candidato{int32 Valor,I;FString Clase;};
    TArray<Candidato> opciones;
    for(int i=0;i<Banco.Num();++i){
        const auto& r=Banco[i];
        int orden=ruta->Destinos.IndexOfByKey(i);
        if(orden==INDEX_NONE&&q.IsEmpty())continue;
        FString tipo=orden!=INDEX_NONE?ruta->Tipo[orden]:FString(TEXT("texto"));
        int pts=orden==INDEX_NONE?0:32-orden*2;
        if(!q.IsEmpty()){
            const bool empieza=r.Busca.StartsWith(q);
            if(empieza)pts+=q==r.Busca?400:61;
            if(!empieza&&r.Busca.Contains(q))pts+=45;
            int bien=0,fallan=0,significativas=0;
            for(int k=0;k<palabras.Num();++k){
                const auto& p=palabras[k];
                if(p.Len()<=2&&k<palabras.Num()-1)continue;
                const FString sufijo=TEXT(" ")+p;
                significativas++;
                if(r.Busca.StartsWith(p)||r.Busca.Contains(sufijo)){pts+=22;bien++;}
                else if(r.Auxiliar.StartsWith(p)||r.Auxiliar.Contains(sufijo)){pts+=13;bien++;}
                else if(Aproxima(p,r.Busca)||Aproxima(p,r.Auxiliar)){pts+=8;bien++;}
                else fallan++;
            }
            if(!empieza&&(!bien||fallan>(significativas-1)/3))continue;
            pts-=fallan*16;
        }
        opciones.Add(Candidato{pts,i,tipo});
    }
    opciones.Sort([](const Candidato& u,const Candidato& v){return u.Valor==v.Valor?u.I<v.I:u.Valor>v.Valor;});
    // Solo se paginan las preguntas certificadas para este lugar del modelo.
    // Una búsqueda escrita conserva la lista corta y la consulta semántica.
    if(q.IsEmpty())BloquesLectura=FMath::Max(1,(opciones.Num()+3)/4);
    BloqueLectura=FMath::Clamp(Bloque,0,BloquesLectura-1);
    const int32 primero=4*BloqueLectura;
    for(int i=primero;i<FMath::Min(primero+4,opciones.Num());i++){
        Filas.Add(opciones[i].I);Razones.Add(Etiqueta(opciones[i].Clase));
    }
}
void D::Abrir(O& o,A& a){
    auto& d=De(o);d.Leer(a);d.Modo=d.Pagina=0;d.Posicion.Reset();d.Elegida=-1;
    d.Anterior=o.Texto;d.Aviso.Reset();d.Ordenar(o,a);
}
bool D::Editando(const O& o){return !o.Dudas||o.Dudas->Modo==0;}
bool D::Mandar(O& o,A& a,const FString& c){
    if(o.Panel!=TEXT("buscar"))return false;
    auto& d=De(o);
    if(c==TEXT("op.enviar")||c==TEXT("op.propuesta")){
        d.Modo=0;d.Aviso.Reset();d.Elegida=-1;d.Anterior=o.Texto;
        return false;
    }
    if(!c.StartsWith(TEXT("op.d.")))return false;
    d.Ordenar(o,a);
    const auto cmd=c.Mid(5);d.Aviso.Reset();
    if(cmd==TEXT("masPreguntas")||cmd==TEXT("menosPreguntas")){
        if(d.Modo==0&&!o.Busca.Ocupada()&&o.Texto.TrimStartAndEnd().IsEmpty()&&d.BloquesLectura>1){
            const int n=d.BloquesLectura;
            const int i=(n+d.BloqueLectura+(cmd==TEXT("masPreguntas")?1:-1))%n;
            d.Elegida=INDEX_NONE;d.Ordenar(o,a,i);
        }
        return true;
    }
    if(cmd.StartsWith(TEXT("ver."))){d.Mostrar(o,a,FCString::Atoi(*cmd.Mid(4)));return true;}
    if(cmd.StartsWith(TEXT("usar."))){
        const int n=FCString::Atoi(*cmd.Mid(5));
        if(d.Filas.IsValidIndex(n)){
            const int dest=d.Filas[n];
            o.Texto=d.Banco[dest].Texto;
            d.Modo=0;d.Ordenar(o,a);d.Cursor=FMath::Max(0,d.Filas.IndexOfByKey(dest));
            d.Elegida=dest;o.Propuesta=false;o.Estado.Reset();
            d.Aviso=TEXT("Intro abre el modelo. Para buscar otras respuestas usá Buscar.");
        }
    }else if(cmd==TEXT("nuevo")){
        o.Texto.Reset();o.Estado.Reset();o.Propuesta=false;d.Modo=0;d.Elegida=INDEX_NONE;d.Ordenar(o,a,0);
    }else if(cmd==TEXT("anotar")){
        if(ConsultasDeOperacion::Normal(o.Texto).IsEmpty())d.Aviso=TEXT("Escribí arriba tu pregunta o elegí una de las sugeridas.");
        else{d.Modo=1;d.Aviso=TEXT("Evitá nombres, historias clínicas u otros datos personales.");}
    }else if(cmd==TEXT("cancelar"))d.Modo=0;
    else if(cmd==TEXT("lista")){d.LeerDudas();d.Modo=2;d.Pagina=0;}
    else if(cmd==TEXT("sigue"))d.Pagina=FMath::Min(d.Pagina+1,FMath::Max(0,(d.Listado.Num()-1)/3));
    else if(cmd==TEXT("antes"))d.Pagina=FMath::Max(d.Pagina-1,0);
    else if(cmd==TEXT("enlace")&&d.Modo==1)d.Guardar(o,a,TEXT("Conexión"));
    else if(cmd==TEXT("explicar")&&d.Modo==1)d.Guardar(o,a,TEXT("Explicación"));
    else if(cmd==TEXT("evidencia")&&d.Modo==1)d.Guardar(o,a,TEXT("Evidencia"));
    else if(cmd==TEXT("regreso")){
        const auto origen=d.Vuelta;
        if(d.Regresar(o,a,origen,false))d.Vuelta=PuntoLectura{};
        else d.Aviso=TEXT("El punto de origen ya no está disponible.");
    }else if(cmd.StartsWith(TEXT("leer."))||cmd.StartsWith(TEXT("marca."))){
        const bool abrir=cmd.StartsWith(TEXT("leer."));
        const int i=FCString::Atoi(*cmd.Mid(abrir?5:6));
        if(d.Modo!=2||!d.Listado.IsValidIndex(i))return true;
        auto r=d.Listado[i];
        if(abrir){
            if(!d.Regresar(o,a,r,true))d.Aviso=TEXT("Esta versión no contiene el punto guardado.");
        }else{
            r.Resuelta=!r.Resuelta;
            if(!d.Escribir(r)){d.Aviso=TEXT("No se pudo modificar la anotación.");return true;}
            d.LeerDudas();d.Pagina=0;d.Aviso=r.Resuelta?TEXT("Marcada como resuelta. Podés volver a abrirla."):TEXT("La duda vuelve a quedar pendiente.");
        }
    }
    return true;
}
bool D::Tecla(O& o,A& a,const FKey& k,bool control){
    if(o.Panel!=TEXT("buscar"))return false;
    auto& d=De(o);
    auto orden=[&](const FString& s){return O::Orden(a,s,.5);};
    if(k==EKeys::F4)return orden(TEXT("op.cerrar"));
    if(k==EKeys::Escape)return orden(d.Modo==0?TEXT("op.cerrar"):TEXT("op.d.cancelar"));
    if(d.Modo==2){
        if(k==EKeys::Left)return orden(TEXT("op.d.antes"));
        if(k==EKeys::Right)return orden(TEXT("op.d.sigue"));
    }
    if(d.Modo!=0)return true;
    d.Ordenar(o,a);
    const auto q=o.Texto.TrimStartAndEnd();
    const bool sugerir=!o.Busca.Ocupada()&&!ConsultasDeOperacion::Coincidencia(q,o)&&!d.Filas.IsEmpty();
    if(sugerir&&q.IsEmpty()&&d.BloquesLectura>1){
        if(k==EKeys::Left||k==EKeys::PageUp)return orden(TEXT("op.d.menosPreguntas"));
        if(k==EKeys::Right||k==EKeys::PageDown)return orden(TEXT("op.d.masPreguntas"));
    }
    if(sugerir&&(k==EKeys::Down||k==EKeys::Up)){
        d.Elegida=INDEX_NONE;
        d.Cursor=(d.Cursor+d.Filas.Num()+(k==EKeys::Down?1:-1))%d.Filas.Num();return true;
    }
    if(sugerir&&k==EKeys::Tab)return orden(TEXT("op.d.usar.")+FString::FromInt(d.Cursor));
    if(k==EKeys::BackSpace){
        if(!o.Texto.IsEmpty())o.Texto.LeftChopInline(1);
        d.Ordenar(o,a);return true;
    }
    if(k==EKeys::V&&control){
        FString v;FPlatformApplicationMisc::ClipboardPaste(v);
        o.Texto=v.TrimStartAndEnd().Left(195);d.Ordenar(o,a);return true;
    }
    if(k==EKeys::Enter){
        if(sugerir&&d.Elegida!=INDEX_NONE&&d.Filas.IsValidIndex(d.Cursor)&&d.Filas[d.Cursor]==d.Elegida&&q==d.Banco[d.Elegida].Texto)
            return d.Mostrar(o,a,d.Cursor);
        return orden(o.Propuesta?TEXT("op.propuesta"):TEXT("op.enviar"));
    }
    return true;
}


bool D::Pintar(O& o,FAstraPintor& p,double x,double y,double w){
    using namespace TintaPuente;
    using namespace ConsultasDeOperacion;
    auto& d=De(o);d.Leer(p.A);
    if(d.Banco.IsEmpty())return false;
    d.Ordenar(o,p.A);
    const auto q=o.Texto.TrimStartAndEnd();
    const bool resultados=Coincidencia(q,o);
    const auto info=d.Tomar(o,p.A);
    const auto pos=info.Titulo+TEXT("    /    ")+Tiempo(info.Seg);
    const FString texto=!d.Aviso.IsEmpty()?d.Aviso:
        !o.Estado.IsEmpty()?o.Estado:
        TEXT("Usá ↑ y ↓ para elegir, Tab para completar o escribí una pregunta libre y pulsá Intro. También podés buscar un minuto, como 10:41.");
    p.Txt(x,y+197.,texto,12.5,ambar,false,w);
    if(d.Modo==1){
        p.Txt(x,y+257.,TEXT("¿Qué faltó para entenderlo?"),20.,papel,true,w);
        p.Txt(x,y+303.,pos,13.4,agua,true,w);
        p.Parrafo(x,y+343.,w,q,16.7,papel,3);
        const TCHAR* rotulos[]={TEXT("Falta una conexión"),TEXT("Falta una explicación"),TEXT("Falta evidencia")};
        const TCHAR* mensajes[]={TEXT("Encuentro las dos partes, pero no entiendo cómo se relacionan."),TEXT("Falta mostrar dónde ocurre o qué cambia en este paso."),TEXT("Quiero saber cómo se observó o en qué fuente se apoya.")};
        const TCHAR* comandos[]={TEXT("op.d.enlace"),TEXT("op.d.explicar"),TEXT("op.d.evidencia")};
        const double cw=(w-28.)/3.;
        for(int i=0;i<3;i++){
            const double left=x+i*(cw+14.);
            p.Caja(left,y+449.,cw,166.,pizarra);
            p.Parrafo(left+18.,y+466.,cw-36.,mensajes[i],14.,gris,3);
            p.Boton(left+12.,y+552.,cw-24.,48.,rotulos[i],comandos[i],false,14.,agua);
        }
        p.Parrafo(x,y+647.,w,TEXT("Al elegir una opción se guardan la duda, esta frase y la posición en tu equipo. Queda separada de las fuentes del atlas."),13.6,gris,2);
        p.Boton(x,y+719.,202.,51.,TEXT("Cancelar    Esc"),TEXT("op.d.cancelar"),false,13.3);
        return true;
    }
    if(d.Modo==2){
        p.Txt(x,y+242.,TEXT("Mis dudas"),19.,papel,true,w*.37);
        const int total=FMath::Max(1,(d.Listado.Num()+2)/3);
        p.Txt(x+196.,y+251.,FString::FromInt(d.Pendientes())+TEXT(" pendientes   ·   Guardadas solo en este equipo"),12.5,gris,false,w-502.);
        if(total>1){
            p.Boton(x+w-259.,y+237.,76.,39.,TEXT("‹"),TEXT("op.d.antes"),false,16.5);
            p.Txt(x+w-182.,y+248.,FString::FromInt(d.Pagina+1)+TEXT("   /   ")+FString::FromInt(total),12.3,gris,true,103.,1);
            p.Boton(x+w-76.,y+237.,76.,39.,TEXT("›"),TEXT("op.d.sigue"),false,16.5);
        }
        if(!d.Listado.Num()){
            p.Parrafo(x,y+346.,w*.87,TEXT("Todavía no guardaste dudas. Cuando una respuesta te deje con una pregunta, escribila y elegí «Esto no responde mi duda»."),18.,papel,3);
            p.Parrafo(x,y+482.,w*.87,TEXT("Podrás recuperar la misma frase y consultar otra vez. Solo vos decidís cuándo la explicación te alcanza."),15.6,gris,3);
        }
        for(int i=0;i<3;++i){
            const int k=d.Pagina*3+i;if(!d.Listado.IsValidIndex(k))break;
            const auto& r=d.Listado[k];const double top=y+291.+i*136.;
            p.Caja(x,top,w,126.,pizarra);p.Caja(x,top,3.,126.,r.Resuelta?gris:agua);
            const FString estado=r.Resuelta?TEXT("RESUELTA"):r.Clase.ToUpper();
            p.Txt(x+18.,top+12.,estado+TEXT("   /   ")+r.Titulo+TEXT("   /   ")+Tiempo(r.Seg),12.5,r.Resuelta?gris:agua,true,w-282.);
            p.Parrafo(x+17.,top+43.,w-270.,r.Consulta,14.7,papel,3);
            p.Boton(x+w-231.,top+12.,216.,46.,TEXT("Retomar y consultar"),TEXT("op.d.leer.")+FString::FromInt(k),false,13.,agua);
            p.Boton(x+w-231.,top+68.,216.,45.,r.Resuelta?TEXT("Reabrir duda"):TEXT("Marcar resuelta"),TEXT("op.d.marca.")+FString::FromInt(k),false,12.9,gris);
        }
        p.Boton(x,y+719.,233.,49.,TEXT("Volver al buscador"),TEXT("op.d.cancelar"),true,13.3);
        return true;
    }
    if(o.Busca.Ocupada()){
        p.Txt(x,y+349.,TEXT("Consultando los textos y las relaciones del atlas…"),18.,gris,true,w);
        return true;
    }
    const double abajo=y+751.;
    p.Boton(x,abajo,143.,36.,TEXT("Limpiar"),TEXT("op.d.nuevo"),false,12.3,gris);
    p.Boton(x+153.,abajo,199.,36.,TEXT("Mis dudas    ")+FString::FromInt(d.Pendientes()),TEXT("op.d.lista"),false,12.4,azul);
    if(!d.Vuelta.Escena.IsEmpty())p.Boton(x+362.,abajo,249.,36.,TEXT("Volver al punto anterior"),TEXT("op.d.regreso"),false,12.4,agua);
    p.Boton(x+w-286.,abajo,286.,36.,TEXT("Esto no responde mi duda"),TEXT("op.d.anotar"),false,12.5,ambar);
    if(resultados)return false;
    p.Txt(x,y+246.,q.IsEmpty()?TEXT("Preguntas desde este punto"):TEXT("Preguntas relacionadas"),17.9,papel,true,w*.46);
    const bool hayPaginas=q.IsEmpty()&&d.BloquesLectura>1;
    p.Txt(x+w*.46,y+251.,pos,12.5,agua,true,w*.54-(hayPaginas?193.:0.),2);
    if(hayPaginas){
        const double bx=x+w-171.;
        p.Boton(bx,y+240.,44.,36.,TEXT("‹"),TEXT("op.d.menosPreguntas"),false,17.6,agua);
        p.Txt(bx+45.,y+251.,FString::Printf(TEXT("%d  /  %d"),d.BloqueLectura+1,d.BloquesLectura),13.1,papel,true,81.,1);
        p.Boton(bx+127.,y+240.,44.,36.,TEXT("›"),TEXT("op.d.masPreguntas"),false,17.6,agua);
    }
    for(int j=0;j<d.Filas.Num();++j){
        const auto& r=d.Banco[d.Filas[j]];
        const double arriba=y+292.+j*112.;
        const bool activa=j==d.Cursor||Dentro(p,x,arriba,w,104.);
        const uint32 tono=activa?agua:azul;
        const double entrar=156.,cab=197.;
        p.Caja(x,arriba,w,104.,activa?0x123140:0x0F2333);
        p.Caja(x,arriba,3.,104.,activa?agua:surco);
        p.Hit(x,arriba,w-entrar-10.,104.,TEXT("op.d.usar.")+FString::FromInt(j));
        p.Txt(x+16.,arriba+19.,r.Sector,13.1,tono,true,cab-24.);
        p.Txt(x+16.,arriba+50.,d.Razones[j],12.,gris,false,cab-23.);
        p.Caja(x+cab-9.,arriba+18.,1.,66.,surco);
        const double textoAncho=w-entrar-cab-38.;
        const double tam=p.Mide(r.Texto,15.1,true)>textoAncho?13.6:15.1;
        p.Parrafo(x+cab+8.,arriba+9.,textoAncho,r.Texto,tam,papel,2,false,true);
        p.Parrafo(x+cab+8.,arriba+(p.Mide(r.Texto,tam,true)>textoAncho?55.:45.),textoAncho,r.Motivo,12.6,gris,2);
        p.Boton(x+w-entrar-12.,arriba+27.,entrar,50.,TEXT("Ver en 3D   ›"),TEXT("op.d.ver.")+FString::FromInt(j),j==d.Cursor,13.1,tono);
    }
    if(d.Filas.IsEmpty()){
        p.Parrafo(x,y+329.,w*.90,TEXT("No hay una sugerencia que complete esa frase. Con Intro podés buscar por significado en todo el atlas."),17.2,papel,3);
        p.Parrafo(x,y+447.,w*.89,TEXT("Para ampliar una clase, usá «Comprobar propuesta». Así podés averiguar si la idea ya está representada o qué relación falta."),15.,gris,3);
    }
    return true;
}
