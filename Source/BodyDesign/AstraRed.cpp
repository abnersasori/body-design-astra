#include "AstraRed.h"
#include "AstraIndiceNativo.h"
#include "AstraRetornoCardio.h"
#include "AstraParalelos.h"
#include "AstraRelojCine.h"
#include "AstraEnlaceRed.h"
#include "AstraPantalla.h"
#include "AstraReto.h"
#include "AstraProteinas.h"
#include "AstraPerspectiva.h"
#include "AstraTriplano.h"
#include "HAL/PlatformApplicationMisc.h"

namespace AstraConsultaRed {
using C=FAstraCaminos;
// Estas consultas piden una decisión sobre una persona. Una coincidencia
// temática de las fichas del atlas no constituye una respuesta a esa decisión.
static bool DecisionPersonal(FString pregunta){
    pregunta=pregunta.ToLower().Replace(TEXT("é"),TEXT("e")).Replace(TEXT("í"),TEXT("i"))
        .Replace(TEXT("á"),TEXT("a")).Replace(TEXT("ó"),TEXT("o")).Replace(TEXT("ú"),TEXT("u"));
    for(const TCHAR* frase:{TEXT("puedo dejar de tomar"),TEXT("debo dejar de tomar"),TEXT("dejo de tomar"),
        TEXT("debo suspender"),TEXT("puedo suspender"),TEXT("puedo dejar mi"),TEXT("que dosis tomo"),
        TEXT("que dosis debo"),TEXT("que dosis me"),TEXT("cuanto debo tomar"),TEXT("puedo tomar"),
        TEXT("debo tomar"),TEXT("aumento mi dosis"),TEXT("bajo mi dosis"),TEXT("dejo mi tratamiento"),
        TEXT("puedo aumentar la dosis"),TEXT("puedo bajar la dosis"),TEXT("puedo cambiar la dosis")})
        if(pregunta.Contains(frase))return true;
    return false;
}

static void Guardar(TArray<C::FPos>& R,const C::FPos& Pos){
    if(!Pos.Id.Len())return;
    if(R.Num()>=64)R.RemoveAt(0);
    R.Add(Pos);
}
static FAstraRelato* Locucion(FAstraAtlas& a){
    if(a.Proteinas)return a.Proteinas.Get();
    if(a.Vista)return a.Vista->Relato.Get();
    if(a.Cruce)return AstraVozDeCorte(a);
    return nullptr;
}
static void LlevarAlFrente(TArray<FString>& Serie,const FString& Valor){
    Serie.Remove(Valor);
    Serie.Insert(Valor,0);
    while(Serie.Num()>24)Serie.Pop();
}
static int32 Num(const FString& s,const TCHAR* Prefijo){
    if(!s.StartsWith(Prefijo))return INDEX_NONE;
    auto v=s.Mid(FCString::Strlen(Prefijo));
    return v.IsNumeric()?FCString::Atoi(*v):INDEX_NONE;
}
static FString TextoSeguro(const FString& Entrada){
    FString s;
    for(TCHAR c:Entrada){if(s.Len()>=256)break;if(c>=32&&c!=127)s.AppendChar(c);else if(c==10||c==9)s.AppendChar(' ');}
    return s;
}
}
bool FAstraCaminos::Activo(const FAstraAtlas& a){return a.Caminos&&a.Caminos->Abierta;}
bool FAstraCaminos::Abrir(FAstraAtlas& a,const FString& q){
    using namespace AstraConsultaRed;
    if(a.Grabador)return false;
    if(!a.Caminos)a.Caminos=MakeShared<FAstraCaminos>();
    auto& c=*a.Caminos;
    if(c.Abierta)return true;
    if(!c.Red.Lista()&&!c.Red.Cargar()){
        a.Estado=TEXT("Faltan los datos de la red del atlas.");
        return false;
    }
    c.Reanudar=false;c.Voz.Reset();
    auto* l=Locucion(a);
    UAudioComponent* fuente=l&&l->Audio.IsValid()?l->Audio.Get():(a.Sonido.IsValid()?a.Sonido.Get():nullptr);
    // Al cerrar F4, el mezclador puede tardar un cuadro en comunicar la reanudación.
    const bool libro=AstraRetornoCardio::Origen(a)&&l&&l->Audio.IsValid();
    if(fuente&&(libro?(l->Voz&&!l->Pausa&&!l->Fin):fuente->GetPlayState()==EAudioComponentPlayState::Playing)){
        c.Voz=fuente;c.Reanudar=true;fuente->SetPaused(true);
    }
    a.Arrastre=false;
    c.Inicio=AstraIndiceNativo::Aqui(a,c.Red,c.FraseInicial,true);
    if(c.Inicio.IsEmpty())c.Inicio=AstraParalelos::Contexto(a,c.FraseInicial);
    if(c.Inicio.IsEmpty())c.Inicio=AstraEnlaceRed::Aqui(a,c.Red,c.FraseInicial);
    if(!c.Red.Nodo(c.Inicio)){c.Inicio=a.Cap().Id;c.FraseInicial=0;}
    if(!c.Red.Nodo(c.Inicio)){c.Inicio=TEXT("p_aire");c.FraseInicial=0;}
    c.Abierta=true;c.Aviso.Reset();c.Teclado=false;
    c.Atras.Reset();c.Adelante.Reset();
    c.Consulta.Reset();c.Ultima.Reset();c.Tipo.Reset();c.Lista.Reset();c.VerConsulta=false;c.PagBus=0;c.Marca=0;
    c.Ver(c.Inicio,c.FraseInicial,0,false);
    if(!q.TrimStartAndEnd().IsEmpty())c.ConsultaNueva(q);
    return true;
}
void FAstraCaminos::Restaurar(FAstraAtlas& a){
    Abierta=false;Teclado=false;
    if(Reanudar&&Voz.IsValid())Voz->SetPaused(false);
    Voz.Reset();Reanudar=false;
    a.Areas.Reset();
}
void FAstraCaminos::HallarCamino(){
    Camino.Reset();Trayecto.Reset();PagRutas=0;
    if(!Fijado.Len()||!Red.Nodo(Fijado))return;
    Trayecto.Add(Fijado);
    if(Pos.Id==Fijado)return;
    Camino=Red.Ruta(Fijado,Pos.Id,8,SoloEstructuras,Ordenada);
    for(int32 i:Camino){
        auto r=Red.Relacion(i);if(!r)break;
        auto u=r->Otro(Trayecto.Last());
        if(u.IsEmpty())break;
        Trayecto.Add(u);
    }
    if(Trayecto.Last()!=Pos.Id){Camino.Reset();Trayecto.Reset();}
}
int FAstraCaminos::CantFuentes() const{
    if(Pos.CitasDelVinculo)if(const auto* v=Red.Relacion(Pos.Resalte))return v->Fuentes.Num();
    return Referencias.Num();
}
void FAstraCaminos::Actualizar(){
    Referencias.Reset();Vinculos.Reset();FrasesConFuente.Reset();
    const auto* nodo=Red.Nodo(Pos.Id);if(!nodo)return;
    if(!Red.Paso(Pos.Id,Pos.Paso))Pos.Paso=0;
    if(const auto* fr=Red.Paso(Pos.Id,Pos.Paso))
        for(int32 i:fr->Fuentes)if(Red.Fuente(i))Referencias.AddUnique(i);
    for(int32 i:nodo->Fuentes)if(Red.Fuente(i))Referencias.AddUnique(i);
    for(const auto& p:nodo->Pasos)if(p.Fuentes.Num())FrasesConFuente.Add(p.N);
    // Cada relación conserva su dirección real. Adelantamos un vínculo por destino
    // para mantener visibles las distintas disciplinas al explorar una sola célula.
    TSet<FString> Visitados;
    TArray<int32> luego,otras;
    auto Ordenados=Red.Vecinos(Pos.Id);
    if(Pos.Paso>0){
        // Primero, las relaciones de la frase elegida. Luego, el capítulo.
        TArray<int32> dePaso,deClase;
        for(int32 k:Ordenados){
            const auto* re=Red.Relacion(k);
            if(!re)continue;
            const int nr=re->Desde==Pos.Id?re->PasoDesde:re->PasoHasta;
            if(nr==Pos.Paso)dePaso.Add(k);else deClase.Add(k);
        }
        dePaso.Append(deClase);
        Ordenados=MoveTemp(dePaso);
    }
    for(int32 k:Ordenados){
        const auto* r=Red.Relacion(k);
        if(!r)continue;
        const FString otra=r->Otro(Pos.Id);
        if(otra.IsEmpty()||!Red.Nodo(otra))continue;
        const int n=r->Desde==Pos.Id?r->PasoDesde:r->PasoHasta;
        if(n>0&&Pos.Paso>0&&n!=Pos.Paso){otras.Add(k);continue;}
        if(!Visitados.Contains(otra)){Visitados.Add(otra);Vinculos.Add(k);}
        else luego.Add(k);
    }
    Vinculos.Append(luego);Vinculos.Append(otras);
    if(!Vinculos.Contains(Pos.Resalte))Pos.Resalte=Vinculos.Num()?Vinculos[0]:INDEX_NONE;
    HallarCamino();
}
void FAstraCaminos::Ver(const FString& key,int32 paso,int32 hoja,bool anotar){
    using namespace AstraConsultaRed;
    if(!Red.Nodo(key))return;
    if(anotar&&(Pos.Id!=key||Pos.Paso!=paso||Pos.Hoja!=hoja)){
        Guardar(Atras,Pos);Adelante.Reset();
    }
    Pos=FPos{key,paso,FMath::Clamp(hoja,0,3),0,INDEX_NONE};
    if(hoja==1&&paso>0)Pos.Pag=(paso-1)/5;
    LlevarAlFrente(Historia,key);
    Teclado=false;Aviso.Reset();
    Actualizar();
}
void FAstraCaminos::ConsultaNueva(const FString& q){
    using namespace AstraConsultaRed;
    Consulta=TextoSeguro(q).TrimStartAndEnd();
    if(Consulta.StartsWith(TEXT("red "))&&Consulta.Len()>4)Consulta=Consulta.Mid(4).TrimStartAndEnd();
    Ultima=Consulta;Teclado=false;
    Aviso.Reset();PagBus=Marca=0;VerConsulta=!Consulta.IsEmpty();
    Lista.Reset();if(!VerConsulta)return;
    if(DecisionPersonal(Consulta)){
        Aviso=TEXT("Material educativo. Para decidir si cambiás o suspendés un tratamiento, consultá al profesional que te atiende.");
        Teclado=true;
        return;
    }
    LlevarAlFrente(Busquedas,Consulta);
    int paso=0;
    FString clave,nota;
    if(AstraRelojCine::Resolver(Red,Consulta,clave,paso,nota)){
        Tipo.Reset();
        if(clave.Len()&&paso>0){
            Lista.Add({clave,paso,1000.});
            Ver(clave,paso,1);
        }
        Aviso=nota;
        if(clave.IsEmpty())Teclado=true;
        return;
    }
    FString id=Red.Resolver(Consulta,&paso);
    FString otraConexion;
    if(id.IsEmpty())id=AstraIndiceNativo::Peticion(Red,Consulta,paso,otraConexion);
    if(!otraConexion.IsEmpty()&&(Tipo.IsEmpty()||Tipo==TEXT("conexion"))){
        Lista.Add({id,0,1000.});
        Lista.Add({otraConexion,0,1000.});
        Ver(id,0);
        Aviso=TEXT("Hay dos conexiones. Compará el sentido de la flecha y el instante de la entrada.");
        return;
    }
    if(auto f=Red.Nodo(id);f&&(Tipo.IsEmpty()||f->Tipo==Tipo))Lista.Add({id,paso,1000.});
    for(auto h:Red.Buscar(Consulta,30,Tipo)){
        if(!Red.Nodo(h.Id))continue;
        if(Lista.ContainsByPredicate([&](const FResultado& y){return h.Id==y.Id&&y.N==h.N;}))continue;
        Lista.Add(h);if(Lista.Num()>=24)break;
    }
    if(Lista.Num())Ver(Lista[0].Id,Lista[0].N,Lista[0].N>0?1:0);
    else Aviso=TEXT("Probá con una estructura, una función o un medicamento.");
}


bool FAstraCaminos::Orden(FAstraAtlas& a,const FString& s){
    if(Activo(a))return a.Caminos->Ejecutar(a,s);
    if(s==TEXT("red.abrir"))return Abrir(a,a.Panel==TEXT("buscar")?a.Consulta:FString());
    return false;
}
bool FAstraCaminos::Pulsar(FAstraAtlas& a,FVector2D pt){
    const bool activa=Activo(a);
    if(!activa&&a.Panel!=TEXT("grafo")&&a.Panel!=TEXT("buscar"))return false;
    for(int j=a.Areas.Num()-1;j>=0;j--){
        const auto& z=a.Areas[j];auto r=z.Caja;
        if(!z.Codigo.StartsWith(TEXT("red.")))continue;
        if(pt.X>=r.Left&&pt.X<=r.Right&&pt.Y>=r.Top&&pt.Y<=r.Bottom){
            FString s=z.Codigo;return Orden(a,s);
        }
    }
    if(activa)a.Caminos->Teclado=false;
    return activa;
}
bool FAstraCaminos::Letra(FAstraAtlas& a,TCHAR c){
    if(!Activo(a))return false;
    auto& d=*a.Caminos;
    if(d.Teclado&&c>=32&&c!=127&&d.Consulta.Len()<256){
        d.Consulta.AppendChar(c);d.Aviso.Reset();
    }
    return true;
}
bool FAstraCaminos::Rueda(FAstraAtlas& a,FVector2D pt,double v){
    if(!Activo(a))return false;
    if(pt.X<400.)return Orden(a,v>0?TEXT("red.subir"):TEXT("red.bajar"));
    return Orden(a,v>0?TEXT("red.menos"):TEXT("red.mas"));
}
bool FAstraCaminos::Tecla(FAstraAtlas& a,FKey k,bool ctrl){
    if(!Activo(a)){
        if(k==EKeys::F2)return Abrir(a,a.Panel==TEXT("buscar")?a.Consulta:FString());
        return false;
    }
    auto& d=*a.Caminos;
    if(k==EKeys::F2||k==EKeys::Escape)return Orden(a,TEXT("atras"));
    if(k==EKeys::F3||(ctrl&&k==EKeys::F))return Orden(a,TEXT("red.editar"));
    if(ctrl&&k==EKeys::V){
        FString s;FPlatformApplicationMisc::ClipboardPaste(s);
        d.Consulta=AstraConsultaRed::TextoSeguro(s.Left(256));d.Teclado=true;return true;
    }
    if(ctrl&&k==EKeys::A){d.Consulta.Reset();d.Teclado=true;return true;}
    if(k==EKeys::Up||k==EKeys::Down){
        if(d.VerConsulta&&d.Lista.Num()){
            d.Marca=FMath::Clamp(d.Marca+(k==EKeys::Up?-1:1),0,d.Lista.Num()-1);
            d.PagBus=d.Marca/6;
            auto h=d.Lista[d.Marca];
            d.Ver(h.Id,h.N,h.N>0?1:0);
        }
        return true;
    }
    if(k==EKeys::Enter)return Orden(a,d.Teclado?TEXT("red.enviar"):TEXT("red.ir"));
    if(k==EKeys::BackSpace){
        if(d.Teclado){if(!d.Consulta.IsEmpty())d.Consulta.LeftChopInline(1);return true;}
        return Orden(a,TEXT("red.atras"));
    }
    if(d.Teclado)return true;
    if(k==EKeys::Left||k==EKeys::PageUp)return Orden(a,TEXT("red.menos"));
    if(k==EKeys::Right||k==EKeys::PageDown)return Orden(a,TEXT("red.mas"));
    if(k==EKeys::Home)return Orden(a,TEXT("red.origen"));
    if(k==EKeys::F&&d.Pos.CitasDelVinculo){auto* r=d.Red.Relacion(d.Pos.Resalte);if(r&&r->Fuentes.Num())return Orden(a,TEXT("red.copiar.")+FString::FromInt(r->Fuentes[0]));return true;}
    if(k==EKeys::F&&d.Referencias.Num())return Orden(a,TEXT("red.copiar.")+FString::FromInt(d.Referencias[0]));
    if(k==EKeys::Tab)return Orden(a,TEXT("red.seccion.")+FString::FromInt((d.Pos.Hoja+1)%4));
    if(k==EKeys::One||k==EKeys::Two||k==EKeys::Three||k==EKeys::Four)
        return Orden(a,TEXT("red.seccion.")+FString::FromInt(k==EKeys::One?0:k==EKeys::Two?1:k==EKeys::Three?2:3));
    return true;
}
bool FAstraCaminos::Ejecutar(FAstraAtlas& a,const FString& s){
    using namespace AstraConsultaRed;
    if(s==TEXT("atras")||s==TEXT("red.cerrar")){Restaurar(a);return true;}
    if(s.StartsWith(TEXT("red.ejemplo."))){Tipo.Reset();ConsultaNueva(s.Mid(12));return true;}
    if(s==TEXT("red.citas")){Pos.CitasDelVinculo=true;Pos.Hoja=2;Pos.Pag=0;return true;}
    if(s==TEXT("red.editar")){Teclado=true;return true;}
    Teclado=false;Aviso.Reset();
    if(s==TEXT("red.borrar")){Consulta.Reset();Tipo.Reset();VerConsulta=false;PagBus=Marca=0;Teclado=true;return true;}
    if(s==TEXT("red.enviar")){ConsultaNueva(Consulta);return true;}
    if(s==TEXT("red.origen")){Ver(Inicio,FraseInicial);return true;}
    if(s==TEXT("red.escena")){
        int32 nro=0;
        const FString id=AstraIndiceNativo::Aqui(a,Red,nro,false);
        if(!id.IsEmpty())Ver(id,nro,1);
        return true;
    }
    if(s==TEXT("red.clave")){
        if(const auto* ficha=Red.Nodo(Pos.Id);ficha&&AstraIndiceNativo::Es(*ficha)){
            const FString clave=AstraIndiceNativo::Clave(*ficha,Pos.Paso);
            FPlatformApplicationMisc::ClipboardCopy(*clave);
            Aviso=TEXT("Comando copiado  ·  ")+clave;
        }
        return true;
    }
    if(s==TEXT("red.historia")){VerConsulta=false;PagBus=0;return true;}
    if(s==TEXT("red.lista")){if(!Lista.Num())ConsultaNueva(Consulta);else{VerConsulta=true;PagBus=Marca/6;}return true;}
    if(s.StartsWith(TEXT("red.filtro."))){
        Tipo=s.Mid(11);ConsultaNueva(Consulta);return true;
    }
    if(s==TEXT("red.atras")||s==TEXT("red.adelante")){
        bool Ant=s==TEXT("red.atras");
        auto& Antes=Ant?Atras:Adelante;
        if(Antes.Num()){
            Guardar(Ant?Adelante:Atras,Pos);
            Pos=Antes.Pop();Actualizar();
        }
        return true;
    }
    if(s==TEXT("red.ir")){
        if(AstraEnlaceRed::Admite(Red,Pos.Id,Pos.Paso)){
            const FPos Elegida=Pos;
            // Al abrir, la voz debe quedar detenida hasta volver al mismo instante.
            // El cierre simple de la red sigue reanudando el relato como antes.
            const bool diferir=Reanudar&&AstraRetornoCardio::Origen(a);
            const auto fuente=Voz;
            if(diferir)Reanudar=false;
            Restaurar(a);
            if(!AstraEnlaceRed::Abrir(a,Red,Elegida.Id,Elegida.Paso)){
                // Una apertura fallida después de Ver ya reconstruyó su propia fuente.
                if(diferir&&fuente.IsValid()&&a.Vista&&a.Vista->Relato&&a.Vista->Relato->Audio.Get()==fuente.Get())
                    fuente->SetPaused(false);
                a.Estado=TEXT("No se pudo abrir esta vista del atlas.");
            }
        }else Aviso=TEXT("Seguí los vínculos para encontrar una vista del modelo.");
        return true;
    }
    if(s==TEXT("red.fijar")||s==TEXT("red.soltar")||s==TEXT("red.direccion")||s==TEXT("red.anatomia")){
        if(s==TEXT("red.fijar")){Fijado=Pos.Id;Aviso=TEXT("Elegí otra ficha para trazar el camino desde esta.");}
        if(s==TEXT("red.soltar"))Fijado.Reset();
        if(s==TEXT("red.direccion"))Ordenada=!Ordenada;
        if(s==TEXT("red.anatomia"))SoloEstructuras=!SoloEstructuras;
        HallarCamino();Pos.Pag=0;return true;
    }
    if(s==TEXT("red.desde")){if(Fijado.Len())Ver(Fijado);return true;}
    if(s==TEXT("red.bajar")||s==TEXT("red.subir")){
        int total=VerConsulta?Lista.Num():Historia.Num();
        PagBus=FMath::Clamp(PagBus+(s==TEXT("red.bajar")?1:-1),0,FMath::Max(0,(total-1)/6));return true;
    }
    if(s==TEXT("red.mas")||s==TEXT("red.menos")){
        const auto* n=Red.Nodo(Pos.Id);if(!n)return true;
        int cant=Pos.Hoja==0?Vinculos.Num():Pos.Hoja==1?n->Pasos.Num():Pos.Hoja==2?CantFuentes():Camino.Num();
        const int por=Pos.Hoja==0?6:Pos.Hoja==1?5:Pos.Hoja==2?5:4;
        Pos.Pag=FMath::Clamp(Pos.Pag+(s==TEXT("red.mas")?1:-1),0,FMath::Max(0,(cant-1)/por));
        if(!Pos.Hoja&&Vinculos.IsValidIndex(Pos.Pag*por))Pos.Resalte=Vinculos[Pos.Pag*por];
        return true;
    }
    int j=Num(s,TEXT("red.seccion."));
    if(j>=0&&j<4){
        if(j==3&&!Fijado.Len()){Fijado=Inicio;HallarCamino();}
        Pos.Hoja=j;Pos.CitasDelVinculo=false;Pos.Pag=j==1&&Pos.Paso?(Pos.Paso-1)/5:0;
        if(!j&&Vinculos.Num())Pos.Resalte=Vinculos[0];
        return true;
    }
    j=Num(s,TEXT("red.buscar."));
    if(Lista.IsValidIndex(j)){Marca=j;auto h=Lista[j];Ver(h.Id,h.N,h.N?1:0);return true;}
    j=Num(s,TEXT("red.prev."));
    if(Historia.IsValidIndex(j)){auto h=Historia[j];Ver(h);PagBus=0;return true;}
    j=Num(s,TEXT("red.paso."));
    if(Red.Paso(Pos.Id,j)){auto h=Pos.Id;Ver(h,j,1);return true;}
    j=Num(s,TEXT("red.ruta."));
    if(Trayecto.IsValidIndex(j)){auto h=Trayecto[j];Ver(h);return true;}
    j=Num(s,TEXT("red.resaltar."));
    if(Vinculos.Contains(j)){Pos.Resalte=j;return true;}
    j=Num(s,TEXT("red.saltar."));
    if(Vinculos.Contains(j)){
        const auto* r=Red.Relacion(j);
        if(r)Ver(r->Otro(Pos.Id),Pos.Id==r->Desde?r->PasoHasta:r->PasoDesde);
        return true;
    }
    j=Num(s,TEXT("red.copiar."));
    if(auto f=Red.Fuente(j);f&&f->Url.StartsWith(TEXT("https://"))){
        FPlatformApplicationMisc::ClipboardCopy(*f->Url);
        Aviso=TEXT("Enlace copiado.  ")+f->Titulo;
    }
    return true;
}
