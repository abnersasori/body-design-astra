#include "AstraCampo45.h"
#include "AstraOperacion.h"
#include "AstraPreguntas.h"
#include "AstraClaseVinculo.h"
#include "AstraRelojPelicula.inl"
#include "AstraSensorACT.h"
#include "AstraPantalla.h"
#include "AstraEstudioCorazon.h"
#include "AstraRed.h"
#include "AstraPerspectiva.h"
#include "Circulacion.h"
#include "AudioDevice.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Framework/Application/SlateApplication.h"

using OP=FAstraOperacion;
namespace OperacionAstra {
static const TCHAR* Ruta=TEXT("operacion/recorrido.json");
static double Rampa(double a,double b,double x){return FMath::SmoothStep(a,b,x);}
static double Onda(double a,double b,double c,double d,double x){return Rampa(a,b,x)*(1.-Rampa(c,d,x));}
static constexpr double T=AstraCircuitoPuente::Periodo;
static int CasoDe(const FString& k){
    if(k==TEXT("origen"))return 1;
    if(k==TEXT("competencia"))return 2;
    if(k==TEXT("resistencia"))return 3;
    return 0;
}
}
bool OP::Cargar(A& a){
    if(a.Operacion.IsValid())return true;
    auto j=AstraDatos::Leer(OperacionAstra::Ruta);
    if(!j||!j->HasTypedField<EJson::Array>(TEXT("nodos")))return false;
    const auto& lista=j->GetArrayField(TEXT("nodos"));
    if(!lista.Num())return false;
    TSharedPtr<OP> nueva=MakeShared<OP>();OP& o=*nueva;
    TArray<FAstraTexto> capitulos;
    auto& puerta=o.Pasos.AddDefaulted_GetRef();
    puerta.Id=TEXT("inicio");puerta.Nombre=TEXT("Anatomy Astra");puerta.Indice=a.Capitulos.Num();
    o.PorID.Add(puerta.Id,0);
    auto& t0=capitulos.AddDefaulted_GetRef();t0.Id=TEXT("by_inicio");t0.Titulo=puerta.Nombre;
    t0.Inicio.Add(0.);t0.Frases.Add(TEXT("Elegí un recorrido."));t0.Duracion=600.;t0.Seccion=TEXT("bypass");t0.Grupo=TEXT("Operación");
    for(const auto& v:lista){
        const auto d=v->AsObject();if(!d)return false;
        auto leer=[&](const TCHAR* n){return AstraDatos::Cadena(d,n);};
        auto entero=[&](const TCHAR* n){return d->GetIntegerField(n);};
        auto& q=o.Pasos.AddDefaulted_GetRef();
        q.Id=leer(TEXT("id"));q.Nombre=leer(TEXT("titulo"));q.Modelo=leer(TEXT("modelo"));q.Grupo=leer(TEXT("etapa"));q.Panel=leer(TEXT("panel"));
        q.Pregunta=leer(TEXT("pregunta"));q.Entrada=leer(TEXT("entrada"));q.Instrumento=leer(TEXT("instrumento"));
        q.Resultado=leer(TEXT("resultado"));q.Limite=leer(TEXT("limite"));q.Consulta=leer(TEXT("vinculo"));
        // La ficha histórica se refiere al dibujo sin ramos. Este modelo ya los muestra.
        if(q.Id==TEXT("incision")&&q.Modelo==TEXT("torax")&&q.Limite.Contains(TEXT("omite sangre")))
            q.Limite=TEXT("El detalle ilustra el sangrado de la piel. El tamaño de la gota y el tiempo de apertura son didácticos. La incisión del hueso corresponde a otro paso.");
        if(q.Id==TEXT("mamaria")&&q.Modelo==TEXT("torax")&&q.Limite.Contains(TEXT("omitiendo las ramas")))
            q.Limite=TEXT("Las ramas laterales y los cierres son ejemplos de la reconstrucción. El número y el trayecto de las ramas varían de una persona a otra.");
        q.Padre=leer(TEXT("origen"));q.Antes=leer(TEXT("anterior"));q.Despues=leer(TEXT("siguiente"));q.Caso=leer(TEXT("caso"));q.Rama=leer(TEXT("rama"));
        q.Seccion=entero(TEXT("grupo"));q.Orden=entero(TEXT("orden"));q.Fase=entero(TEXT("fase"));q.Local=entero(TEXT("local"));q.Total=entero(TEXT("total"));
        if(q.Id.IsEmpty()||q.Orden!=o.Pasos.Num()-2||o.PorID.Contains(q.Id))return false;
        for(auto c:q.Id)if((c<'a'||c>'z')&&(c<'0'||c>'9')&&c!='_')return false;
        for(const auto& t:d->GetArrayField(TEXT("marcas")))q.Marcas.Add(t->AsNumber());
        for(const auto& t:d->GetArrayField(TEXT("ramas")))q.Ramas.Add(t->AsString());
        TArray<FString> anclas;leer(TEXT("ancla")).ParseIntoArrayWS(anclas);
        for(const FString& z:anclas)q.Piezas.Add(FCString::Atoi(*z));
        if(d->HasTypedField<EJson::Array>(TEXT("nombres_piezas"))){
            for(const auto& nom:d->GetArrayField(TEXT("nombres_piezas")))q.Organos.Add(nom->AsString());
            if(q.Organos.Num()!=q.Piezas.Num())return false;
        }
        q.Indice=a.Capitulos.Num()+capitulos.Num();
        FAstraTexto& t=capitulos.AddDefaulted_GetRef();
        t.Id=TEXT("by_")+q.Id;t.Titulo=q.Nombre;t.Bajada=q.Pregunta;t.Grupo=TEXT("Operación");t.Seccion=TEXT("bypass");t.Duracion=d->GetNumberField(TEXT("duracion"));
        for(const auto& z:d->GetArrayField(TEXT("frases")))t.Frases.Add(z->AsString());
        for(const auto& z:d->GetArrayField(TEXT("inicio")))t.Inicio.Add(z->AsNumber());
        for(const auto& z:d->GetArrayField(TEXT("fuentes"))){
            const auto& r=z->AsArray();if(r.Num()==2){t.Fuentes.Add(r[0]->AsString());t.Urls.Add(r[1]->AsString());}
        }
        if(q.Id==TEXT("heparina")){
            const auto fuentes=AstraDatos::Leer(TEXT("operacion/anticoagulacion.json"));
            if(fuentes&&fuentes->HasTypedField<EJson::Array>(TEXT("fuentes")))
                for(const auto& z:fuentes->GetArrayField(TEXT("fuentes"))){
                    const auto& r=z->AsArray();
                    if(r.Num()==2&&!t.Urls.Contains(r[1]->AsString())){t.Fuentes.Add(r[0]->AsString());t.Urls.Add(r[1]->AsString());}
                }
        }
        if(!t.Inicio.Num()||t.Frases.Num()!=t.Inicio.Num()||t.Duracion<=t.Inicio.Last()||(!q.Marcas.IsEmpty()&&q.Marcas.Num()!=t.Frases.Num()+1))return false;
        const int32 n=o.Pasos.Num()-1;o.PorID.Add(q.Id,n);if(q.Principal())o.Principal.Add(n);else if(q.Local==0)o.Ramas.Add(n);
    }
    if(o.Principal.IsEmpty())return false;
    for(const auto& q:o.Pasos){
        for(const FString& id:{q.Antes,q.Despues,q.Padre})if(!id.IsEmpty()&&!o.PorID.Contains(id))return false;
        for(const FString& id:q.Ramas)if(!o.PorID.Contains(id))return false;
    }
    if(auto leccion=AstraDatos::Leer(TEXT("operacion/laboratorio.json"))){
        FAstraTexto t;
        t.Id=TEXT("by_laboratorio");t.Titulo=TEXT("El mapa de las conexiones");t.Bajada=TEXT("Experimento guiado");
        t.Grupo=TEXT("Operación");t.Seccion=TEXT("bypass");t.Duracion=leccion->GetNumberField(TEXT("duracion"));
        for(const auto& v:leccion->GetArrayField(TEXT("frases")))t.Frases.Add(v->AsString());
        for(const auto& v:leccion->GetArrayField(TEXT("inicio")))t.Inicio.Add(v->AsNumber());
        for(const auto& v:leccion->GetArrayField(TEXT("fichas"))){
            const auto& datos=v->AsArray();
            if(datos.Num()!=2)return false;
            o.PistaTitulo.Add(datos[0]->AsString());o.PistaTexto.Add(datos[1]->AsString());
        }
        if(t.Frases.Num()!=33||t.Frases.Num()!=t.Inicio.Num()||t.Frases.Num()!=o.PistaTexto.Num()||t.Duracion<=t.Inicio.Last())return false;
        capitulos.Add(MoveTemp(t));
    }
    if(auto segunda=AstraDatos::Leer(TEXT("operacion/vinculo.json"))){
        FAstraTexto t;
        t.Id=TEXT("by_vinculo");t.Titulo=segunda->GetStringField(TEXT("titulo"));t.Bajada=TEXT("Circulación vinculada");
        t.Grupo=TEXT("Operación");t.Seccion=TEXT("bypass");t.Duracion=segunda->GetNumberField(TEXT("duracion"));
        for(const auto& v:segunda->GetArrayField(TEXT("frases")))t.Frases.Add(v->AsString());
        for(const auto& v:segunda->GetArrayField(TEXT("inicio"))){
            const double q=v->AsNumber();
            if(q<0.||(!t.Inicio.IsEmpty()&&q<=t.Inicio.Last()))return false;
            t.Inicio.Add(q);
        }
        for(const auto& v:segunda->GetArrayField(TEXT("fichas"))){
            const auto& datos=v->AsArray();
            if(datos.Num()!=2)return false;
            o.TituloLatido.Add(datos[0]->AsString());o.TextoLatido.Add(datos[1]->AsString());
        }
        for(const auto& v:segunda->GetArrayField(TEXT("focos"))){
            const int32 foco=int32(v->AsNumber());if(foco<0||foco>6)return false;
            o.FocosLatido.Add(foco);
        }
        const int32 num=t.Frases.Num();
        if(num!=AstraClaseVinculo::Total||num!=t.Inicio.Num()||num!=o.FocosLatido.Num()||
           num!=o.TextoLatido.Num()||t.Duracion<=t.Inicio.Last()||t.Inicio[0]!=0.)return false;
        capitulos.Add(MoveTemp(t));
    }
    if(auto segundaSala=AstraDatos::Leer(TEXT("operacion/abdomen.json"))){
        FAstraTexto t;
        t.Id=TEXT("by_abdomen");t.Titulo=segundaSala->GetStringField(TEXT("titulo"));t.Bajada=TEXT("Respuesta respiratoria en laparoscopia");
        t.Grupo=TEXT("Operación");t.Seccion=TEXT("bypass");t.Duracion=segundaSala->GetNumberField(TEXT("duracion"));
        for(const auto& v:segundaSala->GetArrayField(TEXT("frases")))t.Frases.Add(v->AsString());
        for(const auto& v:segundaSala->GetArrayField(TEXT("inicio"))){
            const double q=v->AsNumber();
            if(q<0.||(!t.Inicio.IsEmpty()&&q<=t.Inicio.Last()))return false;
            t.Inicio.Add(q);
        }
        for(const auto& v:segundaSala->GetArrayField(TEXT("fichas"))){
            const auto& datos=v->AsArray();
            if(datos.Num()!=2)return false;
            o.TituloAbdominal.Add(datos[0]->AsString());o.TextoAbdominal.Add(datos[1]->AsString());
        }
        for(const auto& v:segundaSala->GetArrayField(TEXT("focos"))){
            const int32 foco=int32(v->AsNumber());if(foco<0||foco>4)return false;
            o.PlanosAbdomen.Add(foco);
        }
        const int32 num=t.Frases.Num();
        if(num!=AstraPresionAbdominal::Total||num!=t.Inicio.Num()||num!=o.PlanosAbdomen.Num()||
           num!=o.TextoAbdominal.Num()||t.Duracion<=t.Inicio.Last()||t.Inicio[0]!=0.)return false;
        capitulos.Add(MoveTemp(t));
    }
    if(auto lectura=AstraDatos::Leer(TEXT("operacion/ecoguia.json"))){
        // El curso orienta la mirada sobre las mismas imágenes de ETE y conserva el lugar de regreso.
        FAstraTexto t;
        t.Id=TEXT("by_ecoguia");t.Titulo=lectura->GetStringField(TEXT("titulo"));t.Bajada=TEXT("Del esófago al movimiento de la mitral");
        t.Grupo=TEXT("Operación");t.Seccion=TEXT("bypass");t.Duracion=lectura->GetNumberField(TEXT("duracion"));
        for(const auto& v:lectura->GetArrayField(TEXT("frases")))t.Frases.Add(v->AsString());
        for(const auto& v:lectura->GetArrayField(TEXT("inicio"))){
            const double q=v->AsNumber();
            if(!FMath::IsFinite(q)||q<0.||(!t.Inicio.IsEmpty()&&q<=t.Inicio.Last()))return false;
            t.Inicio.Add(q);
        }
        for(const auto& v:lectura->GetArrayField(TEXT("fichas"))){
            const auto& datos=v->AsArray();
            if(datos.Num()!=2)return false;
            o.TitulosEco.Add(datos[0]->AsString());o.NotasEco.Add(datos[1]->AsString());
        }
        const auto& planos=lectura->GetArrayField(TEXT("focos"));
        const int32 num=t.Frases.Num();
        if(num!=AstraGuiaEco::Total||num!=t.Inicio.Num()||num!=o.TitulosEco.Num()||num!=planos.Num()||
           t.Inicio[0]!=0.||!FMath::IsFinite(t.Duracion)||t.Duracion<=t.Inicio.Last())return false;
        for(int32 i=0;i<num;++i)if(planos[i]->AsNumber()!=AstraGuiaEco::Plano(i))return false;
        capitulos.Add(MoveTemp(t));
    }
    if(!o.CargarTrayecto(capitulos))UE_LOG(LogTemp,Warning,TEXT("No se pudo abrir la ampliación del injerto."));
    if(!o.CargarQuirofano(capitulos))UE_LOG(LogTemp,Warning,TEXT("Faltan la guía de quirófano o sus enlaces."));
    if(!o.CargarPiel(capitulos))UE_LOG(LogTemp,Warning,TEXT("Falta la lección de piel y hemostasia."));
    if(!o.CargarPared(capitulos))UE_LOG(LogTemp,Warning,TEXT("Sin lección de pared anterior."));
    if(!o.CargarBorde(capitulos))UE_LOG(LogTemp,Warning,TEXT("No se pudo cargar el enlace de la incisión."));
    for(auto& t:capitulos){a.Indice.Add(t.Id,a.Capitulos.Num());a.Capitulos.Add(MoveTemp(t));}
    o.CargarFiguras(a);
    if(!o.CargarEfectos(a))UE_LOG(LogTemp,Warning,TEXT("El índice local de efectos no coincide con el recorrido. Se conserva la ficha básica."));
    a.Operacion=MoveTemp(nueva);
    return true;
}
bool OP::Activa(const A& a){
    return a.Operacion.IsValid()&&a.Operacion->Pasos.IsValidIndex(a.Operacion->Actual)&&!a.Operacion->Visitando&&!a.Vista&&!a.Proteinas&&!a.Cruce&&
        a.Capitulos.IsValidIndex(a.Actual)&&a.Cap().Seccion==TEXT("bypass");
}
bool OP::Abrir(A& a,const FString& orden){
    FString k=AstraNormaliza(orden);
    if(FAstraCampo45::Comando(k)){
        if(!Cargar(a))return false;
        if(!Activa(a))a.Operacion->Cambiar(a,TEXT("inicio"));
        return Activa(a)&&FAstraCampo45::Entrar(a,k);
    }
    if(k==TEXT("inicio")||k==TEXT("portada"))k=TEXT("inicio");
    else if(k==TEXT("bypass")||k==TEXT("operacion")||k==TEXT("cirugia coronaria"))k=TEXT("cuerpo");
    else if(k==TEXT("manga gastrica")||k==TEXT("gastrectomia")||k==TEXT("obesidad")||k==TEXT("cirugia gastrica"))k=TEXT("quirofano");
    else if(k==TEXT("mamaria interna")||k==TEXT("origen del puente")||k==TEXT("puente coronario"))k=TEXT("trayecto");
    else if(k==TEXT("piel toracica")||k==TEXT("piel y hemostasia")||k==TEXT("sangrado del esternon"))k=TEXT("piel");
    else if(k==TEXT("trayecto")||k.StartsWith(TEXT("trayecto "))){}
    else if(k==TEXT("quirofano")||k.StartsWith(TEXT("quirofano "))){}
    else if(k.StartsWith(TEXT("bypass ")))k=k.Mid(7).TrimStartAndEnd();
    else if(k.StartsWith(TEXT("operacion ")))k=k.Mid(10).TrimStartAndEnd();
    else return false;
    if(!Cargar(a))return false;
    if(AstraPeliculaCoronaria::PareceMarca(k)){
        const auto* entrada=AstraPeliculaCoronaria::Leer(k);
        if(!entrada)return false;
        const FString idPelicula(entrada->Escena);
        if(idPelicula==TEXT("trayecto"))return a.Operacion->IniciarTrayecto(a,entrada->Frase);
        const int32* ix=a.Operacion->PorID.Find(idPelicula);
        if(!ix||!a.Operacion->Pasos.IsValidIndex(*ix))return false;
        const int32 numCap=a.Operacion->Pasos[*ix].Indice;
        if(!a.Capitulos.IsValidIndex(numCap)||!a.Capitulos[numCap].Inicio.IsValidIndex(entrada->Frase))return false;
        a.Operacion->Cambiar(a,idPelicula,a.Capitulos[numCap].Inicio[entrada->Frase]);
        return true;
    }
    if(k==TEXT("pared"))return a.Operacion->IniciarPared(a);
    if(k.StartsWith(TEXT("pared "))){
        const FString n=k.Mid(6).TrimStartAndEnd();
        if(n.IsEmpty()||n.Len()>2||!n.IsNumeric())return false;
        const int32 i=FCString::Atoi(*n);
        return i>0&&FString::FromInt(i)==n&&a.Operacion->IniciarPared(a,i-1);
    }
    if(k==TEXT("borde"))return a.Operacion->IniciarPiel(a,0,true);
    if(k.StartsWith(TEXT("borde "))){
        const FString num=k.Mid(6).TrimStartAndEnd();
        if(num.IsEmpty()||num.Len()>2||!num.IsNumeric())return false;
        const int32 v=FCString::Atoi(*num);
        return v>0&&FString::FromInt(v)==num&&a.Operacion->IniciarPiel(a,v-1,true);
    }
    if(k==TEXT("piel"))return a.Operacion->IniciarPiel(a);
    if(k.StartsWith(TEXT("piel "))){
        const FString num=k.Mid(5).TrimStartAndEnd();
        if(num.IsEmpty()||num.Len()>2||!num.IsNumeric())return false;
        const int32 v=FCString::Atoi(*num);
        return v>0&&FString::FromInt(v)==num&&a.Operacion->IniciarPiel(a,v-1);
    }
    if(k==TEXT("trayecto"))return a.Operacion->IniciarTrayecto(a);
    if(k.StartsWith(TEXT("trayecto "))){
        const FString num=k.Mid(9).TrimStartAndEnd();
        if(num.IsEmpty()||num.Len()>2||!num.IsNumeric())return false;
        const int32 v=FCString::Atoi(*num);
        return v>0&&FString::FromInt(v)==num&&a.Operacion->IniciarTrayecto(a,v-1);
    }
    if(k==TEXT("quirofano"))return a.Operacion->IniciarQuirofano(a);
    if(k.StartsWith(TEXT("quirofano "))){
        const FString num=k.Mid(10).TrimStartAndEnd();
        if(num.IsEmpty()||num.Len()>2)return false;
        for(const auto d:num)if(!FChar::IsDigit(d))return false;
        const int32 v=FCString::Atoi(*num);
        return v>0&&a.Operacion->IniciarQuirofano(a,v-1);
    }
    if(k==TEXT("ecoguia"))return a.Operacion->IniciarGuiaEco(a);
    if(k.StartsWith(TEXT("ecoguia "))){
        // Las frases son 1 a 27 para el lector y 0 a 26 dentro del contrato.
        const FString s=k.Mid(8).TrimStartAndEnd();
        if(s.IsEmpty()||s.Len()>2)return false;
        for(const auto c:s)if(!FChar::IsDigit(c))return false;
        const int32 numero=FCString::Atoi(*s);
        return numero>=1&&numero<=AstraGuiaEco::Total&&a.Operacion->IniciarGuiaEco(a,numero-1);
    }
    if(k==TEXT("practica")||k.StartsWith(TEXT("practica "))){
        const FString digito=k==TEXT("practica")?FString(TEXT("1")):k.Mid(9).TrimStartAndEnd();
        if(digito.Len()!=1||!digito.IsNumeric())return false;
        return a.Operacion->AbrirPractica(a,FCString::Atoi(*digito));
    }
    if((k==TEXT("laboratorio")||k==TEXT("vinculo")||k==TEXT("abdomen"))&&a.Indice.Contains(TEXT("by_")+k)){
        a.Operacion->Derivar(a,TEXT("bypass ")+k);return true;
    }
    if(!a.Operacion->PorID.Contains(k))return false;
    a.Operacion->Cambiar(a,k);
    return true;
}
// Recorre la misma tabla que usa la aplicación. Ninguna apertura ni sonido durante la comprobación.
bool AstraEnsayoIndicePelicula(const FAstraAtlas& atlas){
    if(!atlas.Operacion)return false;
    const auto& prueba=*atlas.Operacion;
    int32 n=0;
    for(const auto& fila:AstraPeliculaCoronaria::Indice){
        const int32 ms=fila.Milisegundos;
        const int32 parte=(ms+500)/1000;
        const FString tiempoExacto=FString::Printf(TEXT("%02d:%02d.%03d"),ms/60000,(ms/1000)%60,ms%1000);
        const FString segundos=FString::Printf(TEXT("%02d:%02d"),parte/60,parte%60);
        if(AstraPeliculaCoronaria::Leer(tiempoExacto)!=&fila||AstraPeliculaCoronaria::Leer(segundos)!=&fila)return false;
        const FString id(fila.Escena);
        const int32* ind=atlas.Indice.Find(TEXT("by_")+id);
        if(!ind||!atlas.Capitulos.IsValidIndex(*ind)||!atlas.Capitulos[*ind].Inicio.IsValidIndex(fila.Frase))return false;
        if(id==TEXT("trayecto")){if(!prueba.OrigenVaso.IsValidIndex(fila.Frase))return false;}
        else{
            const int32* paso=prueba.PorID.Find(id);
            if(!paso||!prueba.Pasos.IsValidIndex(*paso)||prueba.Pasos[*paso].Indice!=*ind)return false;
        }
        ++n;
    }
    return n==332;
}
void OP::MaterialNormal(A& a){
    if(a.Malla.IsValid()&&Previo.IsValid()){
        a.Malla->SetMaterial(0,Previo.Get());Previo.Reset();
        a.Malla->ClearAllMeshSections();for(auto& s:a.E.Piel)s.Anterior=0;
        a.UltimaCapa={-15};
    }
}
void OP::Preparar(A& a){
    if(Campo45){auto previo=Campo45;previo->Salir(a);}
    Enlace=-1;NotasRed=false;VueltaRed=-1.;CifraFija=CifraBajoCursor=-1;
    Prediccion={};DesdePrediccion={};Meseta={};Lector.Paso=-1;Lector.Foto=false;
    Visitando=false;PruebaManual=false;MantenerEncuadre=false;CorteRed=false;
    RetornoEco=MemoriaEco{};
    SeguimosIncision=false;DetalleYaVisto=false;
    ClaseBorde=a.Cap().Id==TEXT("by_borde");VuelveAPiel=false;DesdePiel=Registro{};
    ClasePared=a.Cap().Id==TEXT("by_pared");MarcasPared=true;
    ClasePiel=ClasePared||ClaseBorde||a.Cap().Id==TEXT("by_piel");PruebaPiel=false;CorrePiel=false;VueltaPiel=Registro{};
    ClaseT=a.Cap().Id==TEXT("by_trayecto");
    if(!ClaseT)VueltaT=Registro{};
    ClaseQ=a.Cap().Id==TEXT("by_quirofano");
    if(a.Cap().Id!=TEXT("by_abdomen"))Q.Inicia();
    ClaseEco=a.Cap().Id==TEXT("by_ecoguia");
    ClaseAbdomen=a.Cap().Id==TEXT("by_abdomen");
    if(ClaseAbdomen)Abdomen=AstraPresionAbdominal::Mesa{};
    else DesdeSala=RegresoExperimento{};
    ClaseLatido=a.Cap().Id==TEXT("by_vinculo");Demostracion=ClaseAbdomen||ClaseLatido||a.Cap().Id==TEXT("by_laboratorio");
    Actual=ClaseEco?PorID.FindRef(TEXT("latido")):(Demostracion||ClaseQ||ClaseT||ClasePiel)?PorID.FindRef(TEXT("lectura")):PorID.FindRef(a.Cap().Id.Mid(3));
    Pieza=Parte=-1;Foco=0.;Acercar=1.;Anterior=U=Local=Reloj=Pulso=Evaluacion=0.;PausaMenu=false;EnRetorno=false;
    ConsultaExterna=false;TiempoVideo=-1.;
    Panel.Reset();Estado.Reset();Texto.Reset();MomentoVuelta=-1.;Visible=0;Trayecto.Reset();Oculto=false;
    Viaje=FVector::ZeroVector;AntesDeVolver=FVector::ZeroVector;
    NombreParte.Reset();FaltaRegistro=false;
    Manual=Fijo=Comparar=Rastro=Explorar=false;LibreSistema=-1.;EstadoOrgano=0.;
    Caso=OperacionAstra::CasoDe(N().Panel);
    Ajuste=AstraCircuitoPuente::Casos[0];Guardada=Ajuste;
    Base=AstraCircuitoPuente::Resolver(Ajuste);Serie=Base;Traza=AstraCircuitoPuente::Resolver(AstraCircuitoPuente::Casos[Caso]);
    a.Arrastre=false;a.Pausa=Portada();a.UltimaCapa={-61};a.E.Frase=0;
    a.E.Id=a.Cap().Id;a.E.U=0.;a.E.T=a.Tiempo;a.E.Fase=0.;a.Alfa=0.;
    if(a.Malla.IsValid()){
        auto* m=a.Malla.Get();
        if(!Previo.IsValid())Previo.Reset(m->GetMaterial(0));
        // La clase 181-192 viaja en el vértice y sólo tiene significado en esta familia de vistas.
        const FString& seccion=a.Cap().Id;
        const bool paredMaterial=seccion==TEXT("by_pared")||seccion==TEXT("by_esternon")||seccion==TEXT("by_separador")||
            seccion==TEXT("by_trayecto")||seccion==TEXT("by_mamaria")||seccion==TEXT("by_conducto")||
            seccion==TEXT("by_piel")||seccion==TEXT("by_borde");
        const FName deseado=paredMaterial?FName(TEXT("M_AstraPared")):FName(TEXT("M_AstraFoco"));
        if(!Material.IsValid()||Material.Get()->GetFName()!=deseado){
            UMaterialInterface* perfilPared=paredMaterial?LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_AstraPared.M_AstraPared")):nullptr;
            if(!perfilPared)perfilPared=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Astra/M_AstraFoco.M_AstraFoco"));
            Material.Reset(perfilPared);
        }
        if(Material.IsValid())m->SetMaterial(0,Material.Get());
        m->SetWorldTransform(FTransform::Identity);m->SetVisibility(true);
    }
    if(Demostracion){
        Alternativa=EstadoRed{};RedPausa=false;NotaRed.Reset();RedGuardada=false;SenalAntes=false;
        Variables inicial;inicial.Acoplar=ClaseLatido;Recalcular(inicial);Comparacion=Alterado=Vivo;
        RelojRed=0.;Seleccionar(a,ClaseLatido?2:0);
    }
    if(ClasePiel){Frase=INDEX_NONE;ActualizarPiel(a,0.);}
    if(ClaseQ||ClaseT){Frase=INDEX_NONE;ActualizarQuirofano(a,0.);}
    if(ClaseEco){Lector.Empezar(false,0);ActualizarGuiaEco(a);}
    if(Portada()){Auto=true;Pila.Reset();Regreso=Registro{};Visitando=false;}
}
void OP::Cambiar(A& a,const FString& k,double instante){
    const int32* i=PorID.Find(k);if(!i)return;
    Visitando=false;Busca.Cancelar();a.Salir=false;
    if(FAstraCaminos::Activo(a))a.Caminos.Reset();
    const int32 ind=Pasos[*i].Indice;
    a.Ver(ind,FMath::Clamp(instante,0.,a.Capitulos[ind].Duracion-.05));
}
OP::Registro OP::Guardar(A& a)const{
    Registro r;
    r.Id=N().Id;r.Tiempo=a.Tiempo;r.Pausa=Panel.IsEmpty()?a.Pausa:PausaMenu;r.Giro=a.Giro;r.Elev=a.Elevacion;r.Zoom=a.Zoom;
    r.Reloj=Reloj;r.U=U;r.TiempoVideo=TiempoVideo;r.Manual=Manual;r.Fijo=Fijo;r.Mandos=Ajuste;r.Viaje=Viaje;r.Parte=Parte;
    r.NombrePieza=NombreParte;r.FaltaRegistro=FaltaRegistro;
    r.VerEfectos=EfectosActivos();r.Organo=LibreSistema;r.Pieza=Pieza;r.Posicion=FocoCM;r.Comparar=Comparar;r.Traza=Guardada;
    return r;
}
void OP::Restaurar(A& a,const Registro& r){
    if(!PorID.Contains(r.Id))return;
    Cambiar(a,r.Id,r.Tiempo);
    if(Es(TEXT("heparina"))){
        Local=0.;const auto& cap=a.Cap();
        while(cap.Inicio.IsValidIndex(int32(Local)+1)&&a.Tiempo>=cap.Inicio[int32(Local)+1])Local+=1.;
    }
    a.Pausa=r.Pausa;a.Giro=r.Giro;a.Elevacion=r.Elev;a.Zoom=r.Zoom;
    Reloj=r.Reloj;U=r.U;TiempoVideo=r.TiempoVideo;Manual=r.Manual;Fijo=r.Fijo;Ajuste=r.Mandos;Viaje=r.Viaje;Parte=r.Parte;
    FaltaRegistro=r.FaltaRegistro;NombreParte=r.NombrePieza;Acercar=a.Zoom;
    LibreSistema=r.Organo;Pieza=r.Pieza;FocoCM=r.Posicion;Foco=Pieza>=0?1.:0.;Comparar=r.Comparar;
    if(Manual){Rastro=true;Serie=AstraCircuitoPuente::Resolver(Ajuste);Guardada=r.Traza;Traza=AstraCircuitoPuente::Resolver(Guardada);}
    if(r.VerEfectos&&Efectos.Contains(r.Id)){
        Panel=TEXT("efectos");PausaMenu=r.Pausa;a.Pausa=true;
    }
    a.IniciarVoz();
}
void OP::Derivar(A& a,const FString& cmd,int32 frase){
    if(cmd.StartsWith(TEXT("bypass "))){
        const FString destino=cmd.Mid(7);
        if(destino==TEXT("pared")){IniciarPared(a,FMath::Max(0,frase));return;}
        if(destino==TEXT("borde")||destino==TEXT("piel")){IniciarPiel(a,FMath::Max(0,frase),destino==TEXT("borde"));return;}
        if(destino==TEXT("trayecto")){IniciarTrayecto(a,FMath::Max(0,frase));return;}
        if(destino==TEXT("quirofano")){IniciarQuirofano(a,FMath::Max(0,frase));return;}
        if(destino==TEXT("ecoguia")){IniciarGuiaEco(a,frase);return;}
        if(destino==TEXT("laboratorio")||destino==TEXT("vinculo")||destino==TEXT("abdomen")){
            const int32* guia=a.Indice.Find(TEXT("by_")+destino);if(!guia)return;
            const auto& leccion=a.Capitulos[*guia];
            const double posicion=leccion.Inicio.IsValidIndex(frase)?leccion.Inicio[frase]:0.;
            if(!Activa(a)){Pila.Reset();Regreso=Registro{};}
            else if(Enlace<0)Regreso=Guardar(a);
            Busca.Cancelar();Visitando=false;a.Salir=false;
            if(FAstraCaminos::Activo(a))a.Caminos.Reset();
            a.Ver(*guia,posicion);return;
        }
        const int32* idx=PorID.Find(destino);if(!idx)return;
        const auto& c=a.Capitulos[Pasos[*idx].Indice];
        const double t=c.Inicio.IsValidIndex(frase)?c.Inicio[frase]:0.;
        if(!Activa(a)){Pila.Reset();Cambiar(a,destino,t);return;}
        if(!N().Principal()||!Pasos[*idx].Principal()){Pila.Add(Guardar(a));if(Pila.Num()>18)Pila.RemoveAt(0);}
        else Pila.Reset();
        Cambiar(a,destino,t);
        return;
    }
    if(!cmd.StartsWith(TEXT("corazon "))&&!cmd.StartsWith(TEXT("red ")))return;
    Contexto=Guardar(a);Visitando=true;Visita=cmd;
    a.PararVoz();a.Pausa=true;Panel.Reset();MaterialNormal(a);
    a.Ir(cmd);
    if(!a.Vista&&!FAstraCaminos::Activo(a)&&a.Cap().Seccion==TEXT("bypass")){
        Visitando=false;Restaurar(a,Contexto);Estado=TEXT("Referencia no disponible en esta edición");
    }
}
void OP::Regresar(A& a){
    if(Visitando){const auto r=Contexto;Visitando=false;Restaurar(a,r);return;}
    if(!Panel.IsEmpty()){Menu(a,TEXT(""));return;}
    if(!Pila.IsEmpty()){const Registro r=Pila.Pop();Restaurar(a,r);return;}
    if(!N().Principal()){Cambiar(a,N().Padre);return;}
    if(!Portada()){Cambiar(a,TEXT("inicio"));return;}
    a.Salir=true;
}
void OP::Menu(A& a,const FString& panel){
    const bool abrir=!panel.IsEmpty()&&Panel!=panel;
    if(Panel.IsEmpty()&&abrir){PausaMenu=a.Pausa;if(!a.Pausa)a.CambiarPausa();}
    Panel=abrir?panel:FString();
    if(Panel.IsEmpty()&&a.Pausa&&!PausaMenu&&!Portada())a.CambiarPausa();
    Estado.Reset();
    if(Panel==TEXT("buscar")){Visible=0;Propuesta=false;FAstraPreguntas::Abrir(*this,a);}
}
bool OP::Grafica()const{return Caso>0||Es(TEXT("lectura"))||Es(TEXT("registro"))||Es(TEXT("dos_vias"));}
bool OP::EsSistema()const{return Es(TEXT("aporte"))||Es(TEXT("pulmon"))||Es(TEXT("rinon"));}


void OP::ModoManual(A& a){
    if(!a.Pausa){a.Pausa=true;a.PararVoz();}
    if(!Manual){FaltaRegistro=Oculto;Guardada=Ajuste;Traza=Serie;Comparar=true;Manual=true;Fijo=false;}
    if(EsSistema()&&LibreSistema<0.)LibreSistema=EstadoOrgano;
    if(Es(TEXT("segmento"))&&LibreSistema<0.)LibreSistema=Evaluacion;
    MomentoVuelta=-1.;
}
void OP::Ajustar(A& a,const FString& variable,double valor){
    ModoManual(a);
    double z=FMath::Clamp(valor,0.,1.);
    if(variable==TEXT("presion"))Ajuste.Presion=50.+75.*z;
    if(variable==TEXT("nativa"))Ajuste.Nativa=z;
    if(variable==TEXT("puente"))Ajuste.Puente=z;
    if(variable==TEXT("sistema"))LibreSistema=z;
    if(variable==TEXT("normal"))LibreSistema=0.;
    if(variable==TEXT("menor"))LibreSistema=1.;
    if(variable==TEXT("fase")){Fijo=true;Reloj=FMath::Lerp(0.,.799999,z);}
    if(variable==TEXT("video")){
        // Mover la secuencia publicada nunca debe asignar una fase al ventrículo 3D.
        Fijo=true;TiempoVideo=FMath::RoundToInt(z*(AstraEcoDocente::N-1))/AstraEcoDocente::Hz;
    }
    Serie=AstraCircuitoPuente::Resolver(Ajuste);
}
void OP::Retroceder(A& a){
    if(Portada())return;
    a.PararVoz();a.Pausa=true;
    Desde=a.Tiempo;MomentoVuelta=0.;TiempoVuelta=Manual?Reloj:0.;
    FaseVuelta=LibreSistema;AntesDeVolver=Viaje;
    Guardada=Ajuste;Traza=Serie;Fijo=true;
    Estado.Reset();Comparar=Grafica()||EsSistema();
}
bool OP::Orden(A& a,const FString& c,double f){
    if(!a.Operacion)return false;
    auto& o=*a.Operacion;
    if(o.Visitando&&c==TEXT("op.retorno")){o.Regresar(a);return true;}
    if(!Activa(a))return false;
    if(o.Campo45){auto activo=o.Campo45;return activo->Orden(a,c,f);}
    if(c.StartsWith(TEXT("op.45.")))return FAstraCampo45::Entrar(a,c.Mid(6));
    if(c==TEXT("op.buscar")){o.Menu(a,TEXT("buscar"));return true;}
    if(c==TEXT("op.cerrar")&&o.Panel==TEXT("buscar")){o.Menu(a,TEXT(""));return true;}
    if(FAstraPreguntas::Mandar(o,a,c))return true;
    if(c==TEXT("op.quirofano"))return o.IniciarQuirofano(a);
    if(c==TEXT("op.trayecto"))return o.IniciarTrayecto(a);
    if(c==TEXT("op.pared"))return o.IniciarPared(a);
    if(c==TEXT("op.borde"))return o.IniciarPiel(a,0,true);
    if(c==TEXT("op.piel"))return o.IniciarPiel(a);
    if(o.ClasePiel&&o.MandarPiel(a,c,f))return true;
    if(o.ClaseT&&o.MandarTrayecto(a,c,f))return true;
    if(o.ClaseQ&&o.MandarQuirofano(a,c,f))return true;
    if(o.ClaseEco&&o.Panel!=TEXT("buscar")&&o.Panel!=TEXT("figuras")&&c!=TEXT("op.inicio")&&c!=TEXT("op.centrar")&&c!=TEXT("op.rotulos")&&c!=TEXT("op.rotar")&&c!=TEXT("zoom+")&&c!=TEXT("zoom-"))
        return o.MandarGuiaEco(a,c,f);
    if(o.EcoAbierta()&&!o.ClaseEco&&c==TEXT("op.eco.guia"))return o.IniciarGuiaEco(a);
    if(o.Panel!=TEXT("buscar")&&o.Panel!=TEXT("figuras")&&(o.Lector.Activa()||c.StartsWith(TEXT("op.estudio.")))&&o.MandoDeCaso(a,c,f))return true;
    if((o.Panel==TEXT("figuras")||c.StartsWith(TEXT("op.fig.")))&&o.MandarFigura(a,c))return true;
    if(c==TEXT("op.red")&&!o.Portada()){o.IniciarRed(a);return true;}
    // Inicio sale de cualquier experimento. Esc conserva el retorno anidado.
    if(c==TEXT("op.inicio")){o.Cambiar(a,TEXT("inicio"));return true;}
    if(o.Panel!=TEXT("buscar")&&o.Enlace>=0&&o.ClaseAbdomen&&o.PreguntarEnAbdomen(a,c))return true;
    if(o.Panel!=TEXT("buscar")&&o.Enlace>=0&&!o.Demostracion&&!o.ClaseAbdomen&&o.MandarPrediccion(a,c,f))return true;
    if(o.Panel!=TEXT("buscar")&&o.Enlace>=0&&OrdenRed(a,c,f))return true;
    if((o.EfectosActivos()||c==TEXT("op.efectos"))&&o.OrdenEfectos(a,c))return true;
    if(c==TEXT("atras")||c==TEXT("op.volver")||c==TEXT("op.retorno")){o.Regresar(a);return true;}
    if(c==TEXT("op.iniciar")){o.Cambiar(a,TEXT("cuerpo"));return true;}
    if(c==TEXT("op.cuerpo")){a.Salir=true;return true;}
    if(c==TEXT("op.cerrar")){o.Menu(a,TEXT(""));return true;}
    if(c==TEXT("op.mapa")){o.GrupoMapa=-1;o.Menu(a,TEXT("mapa"));return true;}
    if(c.StartsWith(TEXT("op.grupo."))){o.GrupoMapa=FMath::Clamp(FCString::Atoi(*c.Mid(9)),0,5);return true;}
    if(c==TEXT("op.fuentes")){o.Menu(a,TEXT("fuentes"));return true;}
    if(c==TEXT("op.detalle")){o.Menu(a,TEXT("detalle"));return true;}
    if(c==TEXT("op.desvios")){
        if(o.Es(TEXT("dos_vias")))o.Derivar(a,TEXT("bypass lectura"));
        else o.Menu(a,TEXT("ramas"));
        return true;
    }
    if(c==TEXT("op.anatomia")){o.Menu(a,TEXT("anatomia"));return true;}
    if(c.StartsWith(TEXT("op.atlas."))){
        const int32 pos=FCString::Atoi(*c.Mid(9));
        if(!o.N().Piezas.IsValidIndex(pos))return true;
        const FString id=FString::FromInt(o.N().Piezas[pos]);
        o.Contexto=o.Guardar(a);o.Visitando=true;o.Visita=TEXT("pieza ")+id;
        a.PararVoz();a.Pausa=true;o.Panel.Reset();o.MaterialNormal(a);
        const bool sil=a.Silenciar;a.Silenciar=true;a.Ver(0);a.Pausa=true;a.Silenciar=sil;
        a.AbrirPiezas(id);
        return true;
    }
    if(c==TEXT("op.fisio")){o.Derivar(a,o.N().Consulta);return true;}
    if(c.StartsWith(TEXT("op.ir."))){o.Derivar(a,TEXT("bypass ")+c.Mid(6));return true;}
    if(c.StartsWith(TEXT("op.fuente."))){
        const int32 i=FCString::Atoi(*c.Mid(10));if(a.Cap().Urls.IsValidIndex(i)){
            FPlatformApplicationMisc::ClipboardCopy(*a.Cap().Urls[i]);o.Estado=TEXT("Enlace copiado al portapapeles");}
        return true;
    }
    if(c==TEXT("op.enviar")||c==TEXT("op.propuesta")){
        o.Propuesta=c==TEXT("op.propuesta");o.Visible=0;
        if(!o.Propuesta){
            const FString consulta=AstraNormaliza(o.Texto);
            if(FAstraCampo45::Comando(consulta)&&FAstraCampo45::Entrar(a,consulta)){o.Texto.Reset();return true;}
            const bool prefijo=consulta.StartsWith(TEXT("bypass "));
            const FString marca=prefijo?consulta.Mid(7).TrimStartAndEnd():consulta;
            if(AstraPeliculaCoronaria::PareceMarca(marca)){
                if(Abrir(a,TEXT("bypass ")+marca))o.Texto.Reset();
                else o.Estado=TEXT("Usá un minuto y un segundo del bypass, entre 00:00 y 41:52. Por ejemplo, 11:47.");
                return true;
            }
            // Las rutas exactas del índice se abren como tales. Una pregunta
            // libre y la consulta de duplicados continúan usando el motor E5.
            if(prefijo&&!marca.StartsWith(TEXT("ecoguia "))&&Abrir(a,consulta)){o.Texto.Reset();return true;}
        }
        if(!o.Propuesta&&o.Texto.TrimStartAndEnd().StartsWith(TEXT("bypass ecoguia "))){
            const FString ruta=o.Texto.TrimStartAndEnd();
            if(!Abrir(a,ruta))o.Estado=TEXT("Para esta guía, elegí una frase del 1 al 27.");
            return true;
        }
        if(!o.Busca.Ocupada()){
            if(o.Texto.TrimStartAndEnd().IsEmpty())o.Estado=TEXT("Escribí una pregunta o la idea que querés incorporar.");
            else{
                const FString vista=!o.Propuesta&&!o.Portada()&&a.Cap().Id.StartsWith(TEXT("by_")) ? TEXT("bypass ")+a.Cap().Id.Mid(3)+TEXT("#")+FString::FromInt(o.FraseObservable()) : FString();
                const bool bien=o.Busca.Enviar(o.Texto.TrimStartAndEnd(),vista,6,o.Propuesta);
                o.Estado=bien?TEXT("Buscando en el índice local..."):o.Busca.Error;}
        }return true;
    }
    if(c.StartsWith(TEXT("op.practicar."))){
        const FString indice=c.Mid(13);
        if(o.Panel==TEXT("buscar")&&indice.Len()==1&&indice.IsNumeric()){
            const int i=FCString::Atoi(*indice);
            if(o.Busca.Resultados.IsValidIndex(i)){
                const int practica=PracticaDe(o.Busca.Resultados[i]);
                if(practica>0)o.AbrirPractica(a,practica);
            }
        }
        return true;
    }
    if(c.StartsWith(TEXT("op.hallado."))){
        const int32 i=FCString::Atoi(*c.Mid(11));
        if(o.Busca.Resultados.IsValidIndex(i)){const auto r=o.Busca.Resultados[i];o.Derivar(a,r.Comando,r.FraseOperacion);}return true;
    }
    if(!o.Panel.IsEmpty()&&!(o.EfectosActivos()&&(c==TEXT("op.centrar")||c==TEXT("op.rotulos")||c.StartsWith(TEXT("op.pieza."))||c==TEXT("zoom+")||c==TEXT("zoom-"))))return true;
    if(o.Portada())return true;
    if(c==TEXT("op.sig")){
        const FString prox=o.N().Despues;if(!prox.IsEmpty())o.Cambiar(a,prox);
        else if(!o.N().Principal())o.Regresar(a);
        else{o.GrupoMapa=5;o.Menu(a,TEXT("mapa"));}
    }else if(c==TEXT("op.ant")){
        const FString antes=o.N().Antes;if(!antes.IsEmpty())o.Cambiar(a,antes);else o.Regresar(a);
    }else if(c==TEXT("op.pausa")){
        o.Parte=-1;
        if(o.Manual){o.Fijo=!o.Fijo;}
        else if(a.Pausa&&a.Tiempo>=a.Cap().Duracion-.09)o.Cambiar(a,o.N().Id);
        else a.CambiarPausa();
    }else if(c==TEXT("op.repetir")){o.Cambiar(a,o.N().Id);}
    else if(c==TEXT("op.voz")){a.Voz=!a.Voz;a.IniciarVoz();}
    else if(c==TEXT("op.auto"))o.Auto=!o.Auto;
    else if(c==TEXT("op.rebobinar"))o.Retroceder(a);
    else if(c==TEXT("op.senal")){o.ModoManual(a);o.FaltaRegistro=!o.FaltaRegistro;}
    else if(c==TEXT("op.mando"))o.ModoManual(a);
    else if(c==TEXT("op.reanudar")){o.Manual=false;o.Fijo=false;o.TiempoVideo=-1.;o.LibreSistema=-1.;o.Comparar=false;a.Pausa=false;a.IniciarVoz();}
    else if(c==TEXT("op.pausaModelo")){o.ModoManual(a);o.Fijo=!o.Fijo;}
    else if(c==TEXT("op.comparar")){o.Comparar=!o.Comparar;}
    else if(c==TEXT("op.memoria")){o.ModoManual(a);o.Guardada=o.Ajuste;o.Traza=o.Serie;o.Comparar=true;o.Estado=TEXT("Comparación guardada para esta vista");}
    else if(c==TEXT("op.rotulos"))o.Etiquetas=!o.Etiquetas;
    else if(c==TEXT("op.centrar")){a.Zoom=1.;a.Giro=0.;a.Elevacion=0.;o.Pieza=-1;o.Parte=-1;}
    else if(c==TEXT("zoom+")||c==TEXT("zoom-"))a.Zoom=FMath::Clamp(a.Zoom*(c==TEXT("zoom+")?1.15:1./1.15),.68,3.25);
    else if(c.StartsWith(TEXT("op.pieza."))){
        const int32 indx=FCString::Atoi(*c.Mid(9));
        if(a.E.Rotulos.IsValidIndex(indx)){
            o.Pieza=o.Pieza==indx?-1:indx;
            o.FocoCM=a.E.Rotulos[indx].Ancla;o.NombreParte=a.E.Rotulos[indx].Texto;
        }
    }else if(c.StartsWith(TEXT("op.parte."))){
        const int32 indx=FCString::Atoi(*c.Mid(9));
        if(indx<0||indx>3||!o.Es(TEXT("plano")))return true;
        o.Parte=indx==o.Parte?-1:indx;
        if(o.Parte>=0){
            const int32 marca=indx==0?2:3+indx;
            if(a.Cap().Inicio.IsValidIndex(marca+1)){
                if(!a.Pausa)a.CambiarPausa();
                a.MoverTiempo(FMath::Lerp(a.Cap().Inicio[marca],a.Cap().Inicio[marca+1],.48));
            }
        }
    }else if(c==TEXT("op.tiempo")){
        o.Manual=o.Fijo=o.Comparar=false;o.TiempoVideo=-1.;o.LibreSistema=-1.;o.MomentoVuelta=-1.;o.Pieza=o.Parte=-1;
        a.MoverTiempo(FMath::Clamp(f,0.,1.)*a.Cap().Duracion);
    }else if(c.StartsWith(TEXT("op.var."))){o.Ajustar(a,c.Mid(7),f);}
    else if(c.StartsWith(TEXT("op.caso."))){
        int32 nuevo=FMath::Clamp(FCString::Atoi(*c.Mid(8)),0,3);
        o.ModoManual(a);o.Ajuste=AstraCircuitoPuente::Casos[nuevo];o.Serie=AstraCircuitoPuente::Resolver(o.Ajuste);
    }
    return true;
}
void OP::Retomar(P& p){
    if(p.A.Operacion&&p.A.Operacion->Visitando){
        for(int i=p.A.Areas.Num()-1;i>=0;i--){
            const auto& zona=p.A.Areas[i];
            if((zona.Codigo==TEXT("ver.cerrar")||(zona.Codigo==TEXT("indice")&&zona.Caja.Left>280.&&zona.Caja.Left<400.))&&zona.Caja.Top<90.){
                const auto r=zona.Caja;
                p.Boton(r.Left,r.Top,r.Right-r.Left,r.Bottom-r.Top,TEXT("Operación   F2"),TEXT("op.retorno"),true,11.75);
                return;
            }
        }
        const double x=p.W-237.;
        p.Caja(x-5.,1.,229.,45.,0x09131F);
        p.Boton(x,5.,219.,37.,TEXT("‹   Volver a Operación   F2"),TEXT("op.retorno"),true,12.);
    }
}
bool OP::Tecla(A& a,FKey k,bool ctrl){
    if(!a.Operacion)return false;
    auto& o=*a.Operacion;
    if(o.Visitando&&(k==EKeys::F2||k==EKeys::Escape)){o.Regresar(a);return true;}
    if(!Activa(a))return false;
    auto c=[&](const TCHAR* nombre){return Orden(a,nombre,.5);};
    if(o.Campo45){auto activo=o.Campo45;return activo->Tecla(a,k,ctrl);}
    if(o.Panel.IsEmpty()&&(o.Portada()||o.ClasePared)&&k==EKeys::J)return c(TEXT("op.45.campo"));
    if(o.Panel.IsEmpty()&&(o.Portada()||o.ClasePared)&&k==EKeys::I)return c(TEXT("op.45.disecciones"));
    if(FAstraPreguntas::Tecla(o,a,k,ctrl))return true;
    if(k==EKeys::F4&&o.Panel.IsEmpty()&&(o.ClaseEco||o.Demostracion))return c(TEXT("op.buscar"));
    if(k==EKeys::V&&o.Panel.IsEmpty()&&o.PanelPared())
        return c(o.ClasePared?TEXT("op.p.volver"):TEXT("op.pared"));
    if(k==EKeys::B&&o.Panel.IsEmpty()&&!o.FichasBorde.IsEmpty()&&(o.TienePiel()||o.Portada()||(o.ClasePiel&&!o.PruebaPiel&&!o.ClasePared))){
        return c(o.ClaseBorde?TEXT("op.p.volver"):TEXT("op.borde"));
    }
    if(o.ClasePiel&&o.TeclaPiel(a,k))return true;
    if(k==EKeys::H&&o.Panel.IsEmpty()&&(o.TienePiel()||o.Portada()))return c(TEXT("op.piel"));
    if(o.ClaseT&&o.TeclaTrayecto(a,k))return true;
    if(k==EKeys::T&&o.Panel.IsEmpty()&&o.TieneTrayecto())return c(TEXT("op.trayecto"));
    if(o.ClaseQ&&o.TeclaQuirofano(a,k))return true;
    if(k==EKeys::Q&&(o.Portada()||o.ClaseAbdomen)&&o.Panel.IsEmpty()&&!o.Abdomen.Fuentes&&!o.Meseta.Activa())return c(TEXT("op.quirofano"));
    if(o.ClaseEco){
        if(k==EKeys::Home)return c(TEXT("op.inicio"));
        if(k==EKeys::Escape||k==EKeys::C)return c(TEXT("op.guia.salir"));
        if(k==EKeys::SpaceBar)return c(TEXT("op.guia.pausa"));
        if(k==EKeys::Left)return c(TEXT("op.guia.atras"));
        if(k==EKeys::Right)return c(TEXT("op.guia.siguiente"));
        if(k==EKeys::R)return c(TEXT("op.guia.repetir"));
        if(k==EKeys::G)return c(TEXT("op.guia.explorar"));
        if(k==EKeys::N)return c(TEXT("op.rotulos"));
        return true;
    }
    if(o.Lector.Activa()){
        if(o.EsEco()){
            if(k==EKeys::G)return c(TEXT("op.eco.guia"));
            if(k==EKeys::One||k==EKeys::NumPadOne)return c(TEXT("op.eco.0"));
            if(k==EKeys::Two||k==EKeys::NumPadTwo)return c(TEXT("op.eco.1"));
            if(k==EKeys::Three||k==EKeys::NumPadThree)return c(TEXT("op.eco.2"));
            if(k==EKeys::A)return c(TEXT("op.eco.a"));
            if(k==EKeys::B)return c(TEXT("op.eco.b"));
            if(k==EKeys::D)return c(TEXT("op.estudio.detalle"));
            if(k==EKeys::Up)return c(TEXT("op.eco.mas"));
            if(k==EKeys::Down)return c(TEXT("op.eco.menos"));
        }
        if(o.GrupoEstudio()){
            if(k==EKeys::One||k==EKeys::NumPadOne)return c(TEXT("op.estudio.variante.0"));
            if(k==EKeys::Two||k==EKeys::NumPadTwo)return c(TEXT("op.estudio.variante.1"));
            if(k==EKeys::Three||k==EKeys::NumPadThree)return c(TEXT("op.estudio.variante.2"));
            if(k==EKeys::D)return c(TEXT("op.estudio.detalle"));
        }
        if(k==EKeys::D&&o.Lector.HayDetalle())return c(TEXT("op.estudio.detalle"));
        if(k==EKeys::C||k==EKeys::Escape)return c(TEXT("op.estudio.salir"));
        if(k==EKeys::Home)return c(TEXT("op.inicio"));
        if(k==EKeys::Right)return c(TEXT("op.estudio.siguiente"));
        if(k==EKeys::Left)return c(TEXT("op.estudio.anterior"));
        if(k==EKeys::R)return c(TEXT("op.estudio.volver"));
        if(k==EKeys::SpaceBar)return c(TEXT("op.estudio.pausa"));
        if(k==EKeys::N)return c(TEXT("op.rotulos"));
        if(k==EKeys::F5)return c(TEXT("op.estudio.red"));
        return true;
    }
    if(o.Panel==TEXT("figuras")){
        if(k==EKeys::Escape||k==EKeys::F4)return c(TEXT("op.fig.atras"));
        if(k==EKeys::Left)return c(TEXT("op.fig.anterior"));
        if(k==EKeys::Right)return c(TEXT("op.fig.siguiente"));
        if(k==EKeys::Up)return c(TEXT("op.fig.arriba"));
        if(k==EKeys::Down)return c(TEXT("op.fig.abajo"));
        if(k==EKeys::C)return c(TEXT("op.fig.estudiar"));
        if(k==EKeys::Enter)return c(TEXT("op.fig.voz"));
        return true;
    }
    if(k==EKeys::C&&o.HabilitaCaso())return c(TEXT("op.estudio.abrir"));
    if(o.Enlace>=0&&o.ClaseAbdomen&&!o.Abdomen.Fuentes){
        if(k==EKeys::F8)return c(TEXT("op.meseta"));
        if(o.Meseta.Activa()){
            if(k==EKeys::Escape)return c(TEXT("op.meseta"));
            if(k==EKeys::One||k==EKeys::NumPadOne)return c(TEXT("op.meseta.0"));
            if(k==EKeys::Two||k==EKeys::NumPadTwo)return c(TEXT("op.meseta.1"));
            if(k==EKeys::PageUp||k==EKeys::PageDown)return c(TEXT("op.meseta.otra"));
        }
    }
    if(o.Enlace>=0&&!o.ClaseAbdomen&&!o.Demostracion&&!o.NotasRed){
        if(k==EKeys::F8)return c(TEXT("op.experimento"));
        if(o.Prediccion.Activa()){
            if(k==EKeys::Escape)return c(TEXT("op.experimento"));
            if(k==EKeys::One||k==EKeys::NumPadOne)return c(TEXT("op.probar.0"));
            if(k==EKeys::Two||k==EKeys::NumPadTwo)return c(TEXT("op.probar.1"));
            if(k==EKeys::Three||k==EKeys::NumPadThree)return c(TEXT("op.probar.2"));
            if(k==EKeys::PageUp)return c(TEXT("op.probar.anterior"));
            if(k==EKeys::PageDown)return c(TEXT("op.probar.siguiente"));
        }
        if(o.TeclaCifra(a,k))return true;
    }
    if(k==EKeys::Escape){if(a.IgnorarEsc){a.IgnorarEsc=false;return true;}return c(TEXT("op.volver"));}
    if(o.Enlace>=0){
        if(k==EKeys::Home)return c(TEXT("op.inicio"));
        if(k==EKeys::F7)return c(o.ClaseAbdomen?TEXT("op.volver"):TEXT("op.red.abdomen"));
        if(k==EKeys::F6)return c(TEXT("op.red.modo"));
        if(k==EKeys::N)return c(TEXT("op.rotulos"));
        if(o.Demostracion&&k==EKeys::Left)return c(TEXT("op.red.anterior"));
        if(o.Demostracion&&k==EKeys::Right)return c(TEXT("op.red.siguiente"));
        if(k==EKeys::R)return c(TEXT("op.red.volver"));
        if(k==EKeys::SpaceBar)return c(TEXT("op.red.pausa"));
        if(k==EKeys::F5)return c(TEXT("op.volver"));
        return true;
    }
    if(k==EKeys::F4)return c(TEXT("op.buscar"));
    if(o.Panel==TEXT("buscar")){
        if(k==EKeys::BackSpace&&!o.Texto.IsEmpty())o.Texto.LeftChopInline(1);
        if(k==EKeys::Enter)return c(o.Propuesta?TEXT("op.propuesta"):TEXT("op.enviar"));
        if(k==EKeys::V&&ctrl){FString v;FPlatformApplicationMisc::ClipboardPaste(v);o.Texto=v.TrimStartAndEnd().Left(195);}
        return true;
    }
    if(k==EKeys::E&&o.Panel.IsEmpty()&&!o.Portada())return c(TEXT("op.efectos"));
    if(o.EfectosActivos()){
        if(k==EKeys::E)return c(TEXT("op.efectos"));
        if(k==EKeys::Enter)return c(TEXT("op.relacion"));
        if(k==EKeys::F5)return c(TEXT("op.red"));
        if(k==EKeys::F8)return c(TEXT("op.probarEfecto"));
        if(k==EKeys::N)return c(TEXT("op.rotulos"));
        if(k==EKeys::F3)return c(TEXT("op.anatomia"));
        if(k==EKeys::F2)return c(TEXT("op.fisio"));
    }
    if(k==EKeys::Tab)return c(TEXT("op.mapa"));
    if(!o.Panel.IsEmpty())return true;
    if(o.Portada()){
        if(k==EKeys::One)return c(TEXT("op.cuerpo"));
        if(k==EKeys::Two||k==EKeys::Enter)return c(TEXT("op.iniciar"));
        return true;
    }
    if(k==EKeys::F5)return c(TEXT("op.red"));
    if(k==EKeys::SpaceBar)return c(TEXT("op.pausa"));
    if(k==EKeys::Right)return c(TEXT("op.sig"));
    if(k==EKeys::Left)return c(TEXT("op.ant"));
    if(k==EKeys::R)return c(TEXT("op.rebobinar"));
    if(k==EKeys::F2)return c(TEXT("op.fisio"));
    if(k==EKeys::Home)return c(TEXT("op.inicio"));
    if(k==EKeys::N)return c(TEXT("op.rotulos"));
    if(k==EKeys::F3)return c(TEXT("op.anatomia"));
    return true;
}
bool OP::Letra(A& a,TCHAR c){
    if(!Activa(a))return false;
    auto& o=*a.Operacion;
    if(o.Campo45)return o.Campo45->Letra(c);
    if(o.Panel==TEXT("buscar")&&FAstraPreguntas::Editando(o)&&c>=32&&o.Texto.Len()<195)o.Texto.AppendChar(c);
    return true;
}
bool OP::Rueda(A& a,double paso,FVector2D cursor){
    if(!Activa(a))return false;
    if(a.Operacion->Campo45)return a.Operacion->Campo45->Rueda(a,paso,cursor);
    if(a.Operacion->Panel==TEXT("figuras")&&paso!=0.)return Orden(a,paso>0.?TEXT("op.fig.anterior"):TEXT("op.fig.siguiente"),.5);
    if((a.Operacion->Panel.IsEmpty()||a.Operacion->EfectosActivos())&&cursor.X<a.Operacion->PW)Orden(a,paso>0.?TEXT("zoom+"):TEXT("zoom-"),.5);
    return true;
}
void OP::Arrastrar(A& a,const FString& uso,double f,FVector2D d){
    if(!Activa(a))return;
    auto& o=*a.Operacion;
    if(o.Campo45){o.Campo45->Arrastre(a,uso,f,d);return;}
    if(uso==TEXT("op.tiempo")||uso==TEXT("op.q.t")||uso==TEXT("op.t.t")||uso==TEXT("op.p.t")||uso==TEXT("op.p.nivel")||uso.StartsWith(TEXT("op.var.")))Orden(a,uso,f);
    else if(!o.NotasRed&&(o.Panel.IsEmpty()||o.EfectosActivos())&&uso==TEXT("op.rotar")&&!o.Portada()){
        a.Giro+=d.X*.19;a.Elevacion=FMath::Clamp(a.Elevacion-d.Y*.17,-70.,70.);
    }
}
namespace OperacionAstra {
static FVector Vector(const AstraCircuitoPuente::Muestra& m){
    // Adelanto visual normalizado. El número de trazadores no representa el hematocrito.
    return FVector(m.QPuente/35.48412,m.QNativa/22.,m.QLecho/48.79);
}
static FVector Recorrido(const OP::Medida& serie,double t){
    // Integra caudales con signo. Una pausa conserva el trazador. Un retroceso invierte su avance.
    constexpr double h=AstraCircuitoPuente::Paso;
    const double ciclos=FMath::FloorToDouble(t/T);
    const double resto=FMath::Clamp(t-T*ciclos,0.,T);
    FVector z=FVector(serie.Media/35.48412,serie.MediaNativa/22.,serie.MediaLecho/48.79)*T*ciclos;
    const int k=FMath::Min(AstraCircuitoPuente::N-1,int(resto/h));
    for(int i=0;i<k;i++)z+=(Vector(serie.P[i])+Vector(serie.P[i+1]))*(.5*h);
    z+=(Vector(serie.P[k])+Vector(serie.En(resto)))*(.5*(resto-k*h));
    return z;
}
FVector DesplazamientoBase(double t){
    // Un mismo reloj para la ampliación y para el panel cuantitativo del paso 19.
    static const auto serie=AstraCircuitoPuente::Resolver();
    return Recorrido(serie,t);
}
static OP::Control Interpolar(int32 caso,double u){
    const auto& v=AstraCircuitoPuente::Casos[caso];
    return {FMath::Lerp(95.,v.Presion,u),FMath::Lerp(.15,v.Nativa,u),FMath::Lerp(1.,v.Puente,u)};
}
static double Marca(const FAstraTexto& c,int i){return c.Inicio.IsValidIndex(i)?c.Inicio[i]:c.Duracion;}
}
void OP::Calcular(A& a,double dt){
    using namespace OperacionAstra;
    const auto& cap=a.Cap();
    Frase=0;while(cap.Inicio.IsValidIndex(Frase+1)&&a.Tiempo>=cap.Inicio[Frase+1])Frase++;
    const double u=FMath::Clamp((a.Tiempo-cap.Inicio[Frase])/FMath::Max(.01,Marca(cap,Frase+1)-cap.Inicio[Frase]),0.,1.);
    if(Enlace<0&&Es(TEXT("heparina"))&&AstraSensorACT::Grupo(Local)!=AstraSensorACT::Grupo(Frase+u)){
        // La posición de un rótulo vascular no se traslada al cristal ni al lector.
        Pieza=Parte=-1;Foco=0.;NombreParte.Reset();Acercar=a.Zoom=1.;a.Giro=a.Elevacion=0.;a.Arrastre=false;
    }
    Local=Frase+u;
    if(GrupoEstudio()&&Enlace<0)SincronizarEstudio(a.Tiempo);
    U=N().Marcas.Num()?FMath::Lerp(N().Marcas[Frase],N().Marcas[Frase+1],u):FMath::Clamp(a.Tiempo/cap.Duracion,0.,1.);
    if(Es(TEXT("pericardio")))U=Local/FMath::Max(1,cap.Frases.Num());
    // El cambio del modelo acompaña la comparación angiográfica. No es una medida del diámetro del paciente.
    if(Es(TEXT("nitrato")))U=Local<1.?.2*Local:Local<2.8?.2+.49*(Local-1.)/1.8:.69+.31*FMath::Clamp((Local-2.8)/3.2,0.,1.);
    EnRetorno=false;Evaluacion=0.;
    if(Manual||MomentoVuelta>=0.)Rastro=true;
    else if(Rastro){
        Traza=AstraCircuitoPuente::Resolver(AstraCircuitoPuente::Casos[Caso]);
        Rastro=false;
    }
    if(Manual){
        if(!Fijo&&Panel.IsEmpty()&&MomentoVuelta<0.){
            const double r0=Reloj;Reloj+=dt;
            if(TiempoVideo>=0.)TiempoVideo=AstraEcoDocente::Vuelta(TiempoVideo+dt,AstraEcoDocente::Duracion);
            Viaje+=Recorrido(Serie,Reloj)-Recorrido(Serie,r0);
        }
        if(EsSistema())EstadoOrgano=FMath::Clamp(LibreSistema,0.,1.);
    }else{
        TiempoBase=0.;
        Reloj=a.Tiempo;
        if(Portada())Reloj=Anterior+dt;
        const int32 rev=Caso==1?6:Caso>1||Es(TEXT("registro"))||Es(TEXT("segmento"))?5:Es(TEXT("ventana"))?4:Es(TEXT("aporte"))?6:-1;
        if(rev>0){
            const double pausa=Marca(cap,rev);
            const double final=FMath::Min(Marca(cap,rev+1)-.05,pausa+2.32);
            const double retorno=Rampa(pausa,final,a.Tiempo);
            const double partida=Marca(cap,1);
            const double guardado=.8*FMath::FloorToDouble(partida/.8)+.174;
            TiempoBase=guardado;
            if(a.Tiempo>=pausa){
                EnRetorno=a.Tiempo<final;
                Reloj=FMath::Lerp(pausa,guardado,retorno)+FMath::Max(0.,a.Tiempo-final);
            }
            Evaluacion=Rampa(2.,2.81,Local)*(1.-retorno);
            Comparar=a.Tiempo>=final;
            if(Caso>0){
                const double t0=Marca(cap,2),t1=FMath::Lerp(t0,Marca(cap,3),.81);
                const double tiempo=Reloj;
                // Durante la vuelta también se repone la curva que correspondía a esa fase.
                // En el segundo pase el pulso sigue pero no se repite la perturbación.
                Evaluacion=Comparar?0.:Rampa(t0,t1,tiempo);
                Ajuste=Interpolar(Caso,Evaluacion);
                Serie=Evaluacion<=0.?Base:Evaluacion>=1.?Traza:AstraCircuitoPuente::Resolver(Ajuste);
                if(Comparar||tiempo<=t0)Viaje=Recorrido(Base,tiempo);
                else{
                    // Integración determinista durante la perturbación. Se calcula una vez por etapa.
                    if(Trayecto.Num()==0){
                        FVector pos=Recorrido(Base,t0);Trayecto.Add(pos);
                        constexpr int pasos=64;
                        for(int j=0;j<pasos;j++){
                            const double b0=FMath::Lerp(t0,t1,double(j)/pasos),b1=FMath::Lerp(t0,t1,double(j+1)/pasos);
                            const Medida instantanea=AstraCircuitoPuente::Resolver(Interpolar(Caso,Rampa(t0,t1,.5*(b0+b1))));
                            pos+=Recorrido(instantanea,b1)-Recorrido(instantanea,b0);
                            Trayecto.Add(pos);
                        }
                    }
                    if(tiempo>=t1)Viaje=Trayecto.Last()+Recorrido(Traza,tiempo)-Recorrido(Traza,t1);
                    else{
                        const double punto=64.*FMath::Clamp((tiempo-t0)/(t1-t0),0.,1.);const int k=FMath::Min(63,int(punto));
                        Viaje=FMath::Lerp(Trayecto[k],Trayecto[k+1],punto-k);
                    }
                }
            }
            if(Es(TEXT("registro")))Oculto=Local>=2.&&a.Tiempo<final;
            if(Es(TEXT("segmento")))Evaluacion=Onda(2.,2.25,5.,5.58,Local);
            if(Es(TEXT("aporte")))EstadoOrgano=Rampa(4.,4.8,Local)*(1.-retorno);
        }
        if(Caso==0){Serie=Base;Ajuste=AstraCircuitoPuente::Casos[0];Viaje=Recorrido(Base,Reloj);}
        if(Es(TEXT("pulmon"))||Es(TEXT("rinon")))EstadoOrgano=Rampa(.69,.92,U);
    }
    if(MomentoVuelta>=0.){
        EnRetorno=true;
        const double k=Rampa(0.,1.,MomentoVuelta);
        if(Manual)Viaje=FMath::Lerp(AntesDeVolver,FVector::ZeroVector,k);
        if(Manual){
            Reloj=FMath::Lerp(TiempoVuelta,0.,k);
            Ajuste={FMath::Lerp(Guardada.Presion,95.,k),FMath::Lerp(Guardada.Nativa,.15,k),FMath::Lerp(Guardada.Puente,1.,k)};
            Serie=AstraCircuitoPuente::Resolver(Ajuste);
            LibreSistema=EstadoOrgano=FMath::Lerp(FMath::Max(0.,FaseVuelta),0.,k);
        }
    }
    if(EsSistema()&&Manual){
        if(Es(TEXT("rinon"))||Es(TEXT("pulmon")))U=.69+.23*(.5-FMath::Sin(FMath::Asin(1.-2.*EstadoOrgano)/3.));
    }
    if(Es(TEXT("segmento"))&&Manual)Evaluacion=FMath::Clamp(LibreSistema,0.,1.);
    Anterior=Reloj;Pulso=Reloj-.8*FMath::FloorToDouble(Reloj/.8);
    a.E.Id=cap.Id;a.E.T=Reloj;a.E.U=U;a.E.Frase=Frase;a.E.Fase=u;
}
// Al terminar la segunda frase el bisturí ha pasado por la marca y los
// bordes aún no se separaron. El plano 4 de la lección parte de ese estado.
// Solo el cruce en reproducción activa dispara la inserción. Un salto o una
// pausa no desplazan al alumno, ni se cambia el reloj de la edición anterior.
bool OP::EntrarDesdeLaGota(A& a,double anterior){
    if(!Auto||DetalleYaVisto||ClasePiel||!EsPasoBorde()||EnLecturaRelacionada()||
        !a.Cap().Inicio.IsValidIndex(2)||!FichasBorde.IsValidIndex(3))return false;
    const double enlace=a.Cap().Inicio[2];
    if(anterior>=enlace||a.Tiempo<enlace)return false;
    // Conservar el tiempo sin redondear al fotograma del vídeo. Si en el
    // futuro se editan las marcas de la locución, conservar su coordenada.
    const double inicio=N().Marcas.IsValidIndex(2)?N().Marcas[2]:enlace/a.Cap().Duracion;
    if(!IniciarPiel(a,3,true))return false;
    VueltaPiel.U=inicio;
    SeguimosIncision=true;
    VueltaPiel.Tiempo=enlace;
    return true;
}
bool OP::ContinuarTrasLaGota(A& a){
    if(!SeguimosIncision||!Auto||!ClaseBorde||PruebaPiel||VueltaPiel.Id!=TEXT("incision"))return false;
    const int32* desde=PorID.Find(VueltaPiel.Id);
    if(!desde||!Pasos.IsValidIndex(*desde))return false;
    const FString siguiente=Pasos[*desde].Despues;
    if(siguiente.IsEmpty()||!PorID.Contains(siguiente))return false;
    Cambiar(a,siguiente);
    return true;
}
void OP::Actualizar(A& a,double dt){
    a.Frame++;
    if(a.Frame>=2)a.IgnorarEsc=false;
    if(a.Frame==2&&a.Pantalla)FSlateApplication::Get().SetKeyboardFocus(a.Pantalla,EFocusCause::SetDirectly);
    if(Busca.Actualizar()){Visible=0;Estado=Busca.Error.IsEmpty()?Busca.Aviso:Busca.Error;}
    dt=FMath::Clamp(dt,0.,.18);
    const bool cine=a.Grabador.IsValid();
    if(Campo45){Campo45->Paso(a,dt);return;}
    if(Lector.Activa()&&!cine&&!ClaseEco){
        if(EsEco()){Eco.Tick(dt);Lector.Reloj=Eco.Vista.Atlas;}
        else if(GrupoEstudio()){Estudio.Tick(dt);Lector.Reloj=Estudio.Reloj();}
        else Lector.Tick(dt);
        a.E.Inicia();a.A->Rapidez=0.;
        a.E.Id=a.Cap().Id;a.E.T=Lector.Reloj;a.E.U=U;a.E.Frase=Frase;a.E.Fase=0.;
        const double ka=1.-FMath::Exp(-10.*dt);
        Foco+=((Pieza>=0?1.:0.)-Foco)*ka;Acercar+=(a.Zoom-Acercar)*ka;
        Geometria(a);return;
    }
    if(!cine&&MomentoVuelta>=0.&&Panel.IsEmpty()){
        MomentoVuelta=FMath::Min(1.,MomentoVuelta+dt/1.15);
        if(!Manual)a.Tiempo=Desde*(1.-FMath::SmoothStep(0.,1.,MomentoVuelta));
        if(MomentoVuelta>=1.){
            MomentoVuelta=-1.;FaltaRegistro=false;Fijo=false;TiempoVideo=-1.;Reloj=0.;Viaje=FVector::ZeroVector;Ajuste=AstraCircuitoPuente::Casos[0];Serie=Base;
            if(Manual){LibreSistema=0.;EstadoOrgano=0.;Comparar=true;Oculto=false;Estado=TEXT("Referencia restaurada");}
            else{a.Pausa=false;a.Tiempo=0.;a.IniciarVoz();}
        }
    }else if(!cine&&!a.Pausa&&!Portada()&&Panel.IsEmpty()&&!Manual){
        // Un único reloj para imagen, subtítulos y muestra de voz.
        double avance=dt;
        if(a.Sonido.IsValid()&&a.Sonido->IsPlaying()&&a.Onda.IsValid()){
            if(auto* dispositivo=a.A->GetWorld()->GetAudioDeviceRaw()){
                const double s=dispositivo->GetInterpolatedAudioClock();
                if(a.RelojSonoro>=0.&&s>=a.RelojSonoro)avance=FMath::Min(s-a.RelojSonoro,1.5);
                a.RelojSonoro=s;
                const double leido=double(a.Audio.Num()-a.Onda->GetAvailableAudioByteCount())/44100.;
                if(leido>a.Tiempo+avance+.55)avance=FMath::Max(avance,leido-.16-a.Tiempo);
                if(a.Tiempo+avance>leido+.38)avance=FMath::Max(0.,leido+.38-a.Tiempo);
            }
        }else a.RelojSonoro=-1.;
        const double antesDelAvance=a.Tiempo;
        a.Tiempo+=avance;
        // La grabación de capítulos y el control paso a paso conservan sus tiempos.
        if(!EntrarDesdeLaGota(a,antesDelAvance)&&a.Tiempo>=a.Cap().Duracion){
            if(ContinuarTrasLaGota(a)){ /* El nuevo capítulo ya tiene su propia voz. */ }
            else if(!Demostracion&&!ClaseEco&&!ClaseQ&&!ClaseT&&!ClasePiel&&Auto&&!EnLecturaRelacionada()&&!N().Despues.IsEmpty()){const FString prox=N().Despues;Cambiar(a,prox);}
            else{a.Tiempo=a.Cap().Duracion-.02;a.Pausa=true;a.PararVoz();}
        }
    }
    a.A->Rapidez=0.;
    a.E.Inicia();
    if(ClasePiel){ActualizarPiel(a,dt);Geometria(a);return;}
    if(ClaseQ||ClaseT){ActualizarQuirofano(a,dt);Geometria(a);return;}
    if(ClaseEco){
        ActualizarGuiaEco(a);
        const double ka=cine?1.:1.-FMath::Exp(-10.*dt);
        Acercar+=(a.Zoom-Acercar)*ka;
        Geometria(a);return;
    }
    if(Enlace>=0){
        if(ClaseAbdomen)ProcesarAbdomen(a,cine?0.:dt);
        else if(Demostracion)Practica(a);
        else if(Prediccion.Activa())AnimarPrediccion(cine?0.:dt);
        else AvanzarRed(cine?0.:dt);
        a.E.Id=a.Cap().Id;a.E.T=Reloj;a.E.U=U;a.E.Frase=Frase;a.E.Fase=0.;
    }else Calcular(a,dt);
    if(Enlace<0&&(Es(TEXT("sonda"))||Es(TEXT("ventana"))||Es(TEXT("latido"))||Es(TEXT("control")))&&Panel.IsEmpty()){
        // Cargar por adelantado una sola plancha por fotograma. Conservar el reloj propio de la ETE.
        for(int i=0;i<4;i++){
            const FString file=FString::Printf(TEXT("Eco%02d.jpg"),i);
            if(!Archivo.Contains(file)){Imagen(file);break;}
        }
    }
    const double al=cine?1.:1.-FMath::Exp(-10.*dt);
    Foco+=((Pieza>=0?1.:0.)-Foco)*al;Acercar+=(a.Zoom-Acercar)*al;
    Geometria(a);
}
