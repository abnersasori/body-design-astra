#include "AstraParalelos.h"
#include "AstraEscalas.h"
#include "AstraEnParalelo.h"
#include "AstraCineTorax.h"
#include "AstraDetalleO2.h"
#include "AstraViajeOxigeno.h"
#include "AstraEstudioOptico.h"
#include "AstraCalculoParalelo.h"
#include "AstraPlanoParalelo.h"
#include "AstraRed.h"
#include "AstraPaseos.h"
#include "HAL/PlatformApplicationMisc.h"
#include "AudioDevice.h"

// La selección anatómica, las curvas, los fragmentos de Unreal y la voz comparten
// un reloj. El segundo experimental se cuantiza aparte, al punto disponible más cercano.
namespace AstraRelojParalelo {
using A=FAstraAtlas;
static TSharedPtr<FAstraParalelo> Obtener(A& a){return a.Vista?a.Vista->Paralelos:TSharedPtr<FAstraParalelo>();}
static void Reanudar(A& a){
    auto& d=*a.Vista->Paralelos;
    if(d.Emergen()){d.CambiarPanel(a,0);return;}
    const auto r=a.Vista->Relato;
    if(r->Fin)d.Saltar(a,0.,true);else d.Pausar(a,!r->Pausa);
}
}
bool FAstraParalelo::Cargar(FAstraAtlas& a){
    using namespace AstraDatos;
    const auto j=Leer(TEXT("origenes/")+Paseo()+TEXT(".json"));
    if(!j||!a.Vista||!j->HasField(TEXT("frases"))||!j->HasField(TEXT("inicio"))||
       !j->HasField(TEXT("vistas"))||!j->HasField(TEXT("partes"))||!j->HasField(TEXT("duracion")))return false;
    if(!a.Orientacion)a.Orientacion=Leer(TEXT("origenes.json"));
    if(!a.Orientacion||!a.Orientacion->HasField(TEXT("zonas")))return false;
    const auto& zonas=a.Orientacion->GetObjectField(TEXT("zonas"));
    auto r=MakeShared<FAstraRelato>();
    r->Nombre=Paseo();
    for(auto& f:j->GetArrayField(TEXT("frases")))r->Frases.Add(f->AsString());
    for(auto& f:j->GetArrayField(TEXT("inicio")))r->Inicio.Add(f->AsNumber());
    r->Total=j->GetNumberField(TEXT("duracion"));
    if(r->Total<1.||r->Total>9000.||r->Inicio.Num()<1||r->Inicio.Last()>=r->Total||r->Inicio.Num()!=r->Frases.Num())return false;
    for(int i=1;i<r->Inicio.Num();i++)if(r->Inicio[i]<=r->Inicio[i-1])return false;
    for(auto& f:j->GetArrayField(TEXT("vistas"))){
        auto t=f->AsObject();
        if(!t||!t->HasField(TEXT("zona"))||!t->HasField(TEXT("modo"))||!t->HasField(TEXT("clave")))return false;
        TArray<FString> grupos;Cadena(t,TEXT("zona")).ParseIntoArray(grupos,TEXT("+"));
        if(grupos.IsEmpty())return false;
        for(auto& k:grupos)if(!zonas->HasField(k))return false;
        const auto vista=Cadena(t,TEXT("modo"));
        if(vista==TEXT("curvas")||vista==TEXT("comparar")){
            for(auto q:{TEXT("uno"),TEXT("dos"),TEXT("tres")})if(!Canal(Cadena(t,q)))return false;
        }
        for(auto q:{TEXT("orden"),TEXT("numero"),TEXT("caso"),TEXT("rama"),TEXT("t0"),TEXT("t1"),TEXT("foco")})
            if(!t->HasField(q))return false;
        Fichas.Add(t);
    }
    if(Fichas.Num()!=r->Inicio.Num())return false;
    for(auto& f:j->GetArrayField(TEXT("partes"))){
        auto t=f->AsObject();
        if(!t||!t->HasField(TEXT("desde"))||!Fichas.IsValidIndex(t->GetIntegerField(TEXT("desde"))))return false;
        Bloques.Add(t);
    }
    if(Bloques.IsEmpty())return false;
    if(j->HasField(TEXT("retos")))for(const auto& f:j->GetArrayField(TEXT("retos"))){
        auto t=f->AsObject();
        if(!t||!t->HasField(TEXT("indiceGlobal"))||!Fichas.IsValidIndex(t->GetIntegerField(TEXT("indiceGlobal")))||
            !t->HasField(TEXT("opciones"))||t->GetArrayField(TEXT("opciones")).Num()!=3||!t->HasField(TEXT("correcta")))return false;
        int c=t->GetIntegerField(TEXT("correcta"));
        if(c<0||c>=3)return false;
        Retos.Add(t);
    }
    if(!a.Grabador){
        if(!FFileHelper::LoadFileToArray(r->PCM,*Ruta(TEXT("origenes/")+Paseo()+TEXT(".pcm")))||
           r->PCM.Num()!=FMath::RoundToInt(r->Total*22050.)*2)return false;
    }
    Inserto=MakeShared<FAstraPlanoParalelo>();
    AstraPaseos::Cancelar(a);
    a.Vista->Relato=r;r->Voz=a.Voz;
    return true;
}
void FAstraParalelo::Aplicar(FAstraAtlas& a,double tiempo){
    auto& r=*a.Vista->Relato;
    r.T=FMath::Clamp(tiempo,0.,r.Total);
    int pos=r.Frase;
    if(!r.Inicio.IsValidIndex(pos)||r.T<r.Inicio[pos])pos=0;
    while(r.Inicio.IsValidIndex(pos+1)&&r.Inicio[pos+1]<=r.T)++pos;
    if(N!=pos){
        Tema.Reset();
        RamaLibre=SenalLibre=-1;TiempoManual=-1.;
        Giro=Eleva=0.;Zoom=1.;Aviso.Reset();
        N=r.Frase=pos;
        bool desea=Texto(TEXT("modo"))==TEXT("detalle");
        if(!desea&&EnPlano&&Inserto)Inserto->Soltar();
        EnPlano=desea;
    }
    const double t=r.Inicio[pos],sig=r.Inicio.IsValidIndex(pos+1)?r.Inicio[pos+1]:r.Total-.6;
    Fase=FMath::Clamp((r.T-t)/FMath::Max(.05,sig-t),0.,1.);
    if(EnPlano&&Inserto)Inserto->Preparar(N+1,Fase);
    const double v=FMath::Clamp((Fase-.025)/.845,0.,1.);
    const double seg=TiempoManual>=0.?TiempoManual:
        FMath::Lerp(Fichas[pos]->GetNumberField(TEXT("t0")),Fichas[pos]->GetNumberField(TEXT("t1")),v);
    UltimoCuadro=AstraContraste::PuntoEn(seg);Segundos=UltimoCuadro*AstraContraste::Intervalo;
    if(r.T>=r.Total){r.Fin=r.Pausa=true;r.Parar();}
}
void FAstraParalelo::Pausar(FAstraAtlas& a,bool si){
    auto& r=*a.Vista->Relato;
    if(r.Fin&&!si)return;
    r.Pausa=si;AnteriorVoz=-1.;
    if(!si&&Viaje&&(Viaje->Enfoque>=0||Viaje->MapaBomba>=0||Viaje->Manual>=0||Viaje->Ajuste>=0.||Viaje->Corte>=0.||Viaje->Comparar||Viaje->Evidencia))Viaje->Orden(a,*this,TEXT("ver.ox.auto"),.0);
    if(!si){TiempoManual=-1.;RamaLibre=SenalLibre=-1;Aviso.Reset();Aplicar(a,r.T);}
    if(r.Audio.IsValid())r.Audio->SetPaused(si);
}
void FAstraParalelo::Saltar(FAstraAtlas& a,double t,bool continuar){
    auto& r=*a.Vista->Relato;
    Escalas=Ejercicio=Indice=Detalle=Calculo=Retomar=false;r.Fin=false;r.Pausa=!continuar;AnteriorVoz=-1.;
    RamaLibre=SenalLibre=-1;TiempoManual=-1.;
    if(Viaje)Viaje->Orden(a,*this,TEXT("ver.ox.auto"),.0);
    Aviso.Reset();Aplicar(a,FMath::Clamp(t,.0,r.Total-.01));
    r.Sonar(a);
}
void FAstraParalelo::CambiarPanel(FAstraAtlas& a,int seleccion){
    if(!Emergen()){
        Retomar=!a.Vista->Relato->Pausa;
        if(Retomar)Pausar(a,true);
    }
    if(seleccion==3){
        if(!Grafo)Grafo=MakeShared<FAstraCalculoParalelo>();
        if(!Grafo->Abrir(Pin())){Aviso=TEXT("No se pudo leer el mapa de dependencias.");seleccion=0;}
        else if(!Texto(TEXT("conexion")).IsEmpty())Grafo->Orden(TEXT("ver.cal.enlace.")+Texto(TEXT("conexion")),.5);
    }
    Escalas=seleccion==4;Ejercicio=seleccion==5;
    Indice=seleccion==1;Detalle=seleccion==2;Calculo=seleccion==3;
    if(Indice)Hoja=(Valor(TEXT("orden"))-1)/10;
    if(!seleccion&&Retomar){Retomar=false;Pausar(a,false);}
}
void AstraParalelos::Actualizar(FAstraAtlas& a,double dt){
    auto p=AstraRelojParalelo::Obtener(a);
    if(!p||!a.Vista->Relato)return;
    auto& r=*a.Vista->Relato;
    if(!a.Grabador&&!r.Pausa&&!r.Fin&&!FAstraCaminos::Activo(a)&&dt>0.){
        double avance=FMath::Min(.32,dt);
        if(r.Audio.IsValid()&&r.Audio->IsPlaying()&&r.Onda.IsValid()){
            if(auto* disp=a.A->GetWorld()->GetAudioDeviceRaw()){
                const double reloj=disp->GetInterpolatedAudioClock();
                if(p->AnteriorVoz>=0.&&reloj>=p->AnteriorVoz)avance=FMath::Min(2.,reloj-p->AnteriorVoz);
                p->AnteriorVoz=reloj;
                const double leido=(r.PCM.Num()-r.Onda->GetAvailableAudioByteCount())/44100.;
                if(leido>r.T+avance+.58)avance=FMath::Max(avance,leido-.17-r.T);
                if(r.T+avance>leido+.35)avance=FMath::Max(0.,leido+.35-r.T);
            }
        }
        p->Aplicar(a,r.T+avance);
    }
    if(!p->Indice&&!p->Detalle&&!p->Calculo){p->Colocar(a,dt);AstraEscalas::Encuadrar(a,*p,dt);}
}
#if !UE_BUILD_SHIPPING
bool AstraParalelos::Filmar(FAstraAtlas& a,const FString& Nombre,double marca){
    if(!a.Grabador||!Nombre.StartsWith(TEXT("sintesis_")))return false;
    if(!a.Vista)a.Vista=MakeShared<FAstraPerspectiva>();
    // Auditoría del mismo corte y de los mismos átomos que maneja el usuario.
    const bool prueba=Nombre.StartsWith(TEXT("sintesis_detalle."));
    const FString& cual=prueba?FString(TEXT("sintesis_destinos")):Nombre;
    const FString nombre=cual==TEXT("sintesis_circuitos")?TEXT("circuitos"):cual==TEXT("sintesis_destinos")?TEXT("destinos"):
        Nombre==TEXT("sintesis_criomapa")?TEXT("criomapa"):Nombre==TEXT("sintesis_alveolar")?TEXT("alveolar"):Nombre==TEXT("sintesis_senales")?TEXT("senales"):Nombre==TEXT("sintesis_torax")?TEXT("torax"):Nombre==TEXT("sintesis_diagnostico")?TEXT("diagnostico"):TEXT("paralelos");
    if((!a.Vista->Paralelos||a.Vista->Paralelos->Paseo()!=cual)&&!Abrir(a,nombre))return false;
    auto& d=*a.Vista->Paralelos;
    d.Aplicar(a,marca);
    // En el montaje, la primera muestra de audio de cada capítulo va en silencio.
    // Mantener el plano de entrada durante estos cuadros evita mostrar el capítulo anterior.
    if(!prueba&&d.Fichas.IsValidIndex(d.N+1)){
        const auto& inicios=a.Vista->Relato->Inicio;
        if(inicios.IsValidIndex(d.N+1)&&inicios[d.N+1]-marca<=.11&&
            d.Fichas[d.N+1]->GetIntegerField(TEXT("orden"))!=d.Valor(TEXT("orden"))){
            d.Aplicar(a,inicios[d.N+1]+.000001);
        }
    }
    d.Colocar(a,0.);
    if(prueba){
        TArray<FString> args;
        if(Nombre.ParseIntoArray(args,TEXT("."),false)!=5||!d.Viaje)return false;
        const int32 nivel=FCString::Atoi(*args[1]);
        const double corte=FCString::Atoi(*args[2])*.01;
        if(nivel<0||nivel>4||corte<0.||corte>1.)return false;
        auto& v=*d.Viaje;
        v.Revision=true;
        if(v.Manual!=nivel)v.Orden(a,d,TEXT("ver.ox.nivel.")+args[1],.0);
        if(v.Comparar!=(args[3]==TEXT("1")))v.Orden(a,d,TEXT("ver.ox.comparar"),.0);
        if(v.Corte!=corte)v.Orden(a,d,TEXT("ver.ox.corte"),corte);
        const int modo=FMath::Clamp(FCString::Atoi(*args[4]),0,7);
        if(v.Evidencia!=(modo>0))v.Orden(a,d,TEXT("ver.ox.evidencia"),.0);
        v.Senal=modo==3?0:modo==2?2:modo>=6?modo-3:1;
        v.Umbral=(modo==4||modo==5)?modo-3:0;
        d.Colocar(a,0.);
    }
    return true;
}
#endif

namespace AstraParalelos {
FString Contexto(FAstraAtlas& a,int32& paso){
    auto d=AstraRelojParalelo::Obtener(a);
    if(!d)return {};
    if(d->Curso==7){
        int m=d->N;
        if(d->Ejercicio&&d->Retos.IsValidIndex(d->Pregunta))m=d->Retos[d->Pregunta]->GetIntegerField(TEXT("indiceGlobal"));
        if(!d->Fichas.IsValidIndex(m))return {};
        const auto& ficha=d->Fichas[m];
        paso=ficha->GetIntegerField(TEXT("pasoBase"));
        return FString::Printf(TEXT("vista_alveolar_%02d"),ficha->GetIntegerField(TEXT("bloqueBase")));
    }
    FString ficha=d->Calculo&&d->Grafo?d->Grafo->Ruta():d->Texto(TEXT("enlace"));
    FString id,n;
    if(ficha.Split(TEXT("@"),&id,&n)){paso=FCString::Atoi(*n);return id;}
    paso=0;return ficha;
}
void Pintar(FAstraPintor& p){
    if(auto d=AstraRelojParalelo::Obtener(p.A))d->Dibujar(p);
}
bool Doble(FAstraAtlas& a,FVector2D uv){
    auto d=AstraRelojParalelo::Obtener(a);
    if(!d)return false;
    if(d->Emergen())return true;
    if(d->Torax){
        auto id=d->Torax->Escoger(a,*d,uv);
        if(!id.IsEmpty())return AstraEscalas::Orden(a,*d,TEXT("ver.esc.tema.")+id);
        return true;
    }
    if(uv.X<d->XMax&&uv.Y>180.&&uv.Y<a.Alto-243.&&d->Curso>=2){
        if(AstraEscalas::BajoCursor(a,*d,uv))return true;
        return AstraEscalas::Orden(a,*d,TEXT("ver.esc.local"));
    }
    return false;
}
void MoverLente(FAstraAtlas& a,const FVector2D& delta){
    if(auto d=AstraRelojParalelo::Obtener(a)){
        if(d->Optica&&!d->Emergen())d->Optica->Arrastrar(a,*d,delta);
    }
}
void Girar(FAstraAtlas& a,const FVector2D& delta){
    if(auto d=AstraRelojParalelo::Obtener(a)){
        if(d->Emergen())return;
        if(d->Curso==7&&d->Viaje&&d->Viaje->MapaBomba>=0){d->Pausar(a,true);d->Viaje->Manual=7;}
        d->Giro=FMath::Fmod(d->Giro+delta.X*.26,360.);
        d->Eleva=FMath::Clamp(d->Eleva+delta.Y*.20,-65.,65.);
    }
}
bool Rueda(FAstraAtlas& a,double delta){
    auto d=AstraRelojParalelo::Obtener(a);if(!d)return false;
    if(d->Calculo&&d->Grafo)d->Grafo->Rueda(delta);
    else if(d->Indice)d->Hoja=FMath::Clamp(d->Hoja+(delta<0.?1:-1),0,int((d->Bloques.Num()-1)/10));
    else if(!d->Emergen()){
        if(d->Curso==7&&d->Viaje&&d->Viaje->MapaBomba>=0){d->Pausar(a,true);d->Viaje->Manual=7;}
        d->Zoom=FMath::Clamp(d->Zoom*FMath::Pow(1.115,delta),.63,3.75);
    }
    return true;
}
bool Orden(FAstraAtlas& a,const FString& o,double frac){
    auto d=AstraRelojParalelo::Obtener(a);
    if(a.Vista&&o.StartsWith(TEXT("ver.par."))){
        const TCHAR* codigo[]={TEXT("ver.par.abrir"),TEXT("ver.par.circuitos"),TEXT("ver.par.destinos"),TEXT("ver.par.diagnostico"),TEXT("ver.par.torax")};
        const TCHAR* id[]={TEXT("paralelos"),TEXT("circuitos"),TEXT("destinos"),TEXT("diagnostico"),TEXT("torax")};
        for(int k=0;k<5;k++)if(o==codigo[k]){
            if(d&&d->Curso==k)return true;
            if(!d)return Abrir(a,id[k]);
            auto pila=d->Regresos;
            if(pila.Num()>13)pila.RemoveAt(0);
            pila.Add(FAstraParalelo::FRegreso{d->OrdenCurso(),a.Vista->Relato->T,d->Giro,d->Eleva,d->Zoom,d->ConRotulos,d->RamaLibre,d->SenalLibre,d->TiempoManual});
            AstraEscalas::Guardar(*d,pila.Last());
            if(Abrir(a,id[k]))a.Vista->Paralelos->Regresos=MoveTemp(pila);
            return true;
        }
    }
    if(!d)return false;
    auto r=a.Vista->Relato;
    const bool overlay=d->Emergen();
    if(o==TEXT("ver.cerrar")||o==TEXT("atras")||o==TEXT("ver.par.cerrar")){
        if(overlay)d->CambiarPanel(a,0);
        else if(d->Curso==7&&d->Viaje&&d->Viaje->Manual>=0)d->Viaje->Orden(a,*d,TEXT("ver.ox.auto"),.0);
        else if(d->Viaje&&d->Viaje->MapaBomba>=0&&(d->Curso!=7||d->Viaje->Manual>=0))d->Viaje->Orden(a,*d,TEXT("ver.ox.bomba.salir"),.0);
        else if(d->Viaje&&d->Viaje->Evidencia)d->Viaje->Evidencia=false;
        else if(d->Viaje&&d->Viaje->Enfoque>=0){d->Viaje->Enfoque=-1;d->Viaje->Seguimiento=0.;}
        else if(!d->Regresos.IsEmpty()){
            auto pila=d->Regresos;const auto x=pila.Pop();
            if(Abrir(a,x.Curso)){
                auto& v=*a.Vista->Paralelos;v.Regresos=MoveTemp(pila);
                v.Saltar(a,x.T,false);
                v.Giro=x.Giro;v.Eleva=x.Eleva;v.Zoom=x.Zoom;v.ConRotulos=x.Rotulos;
                v.RamaLibre=x.Rama;v.SenalLibre=x.Senal;v.TiempoManual=x.Manual;
                v.Aplicar(a,x.T);v.Colocar(a,.0);AstraEscalas::Restaurar(a,v,x);
            }
        }else AstraPerspectiva::Cerrar(a);
        return true;
    }
    if(o==TEXT("ver.par.volver")||o==TEXT("ver.cal.cerrar")){d->CambiarPanel(a,0);return true;}
    if(o==TEXT("ver.cal.red")||o==TEXT("ver.par.red")||o==TEXT("ver.par.pelicula")||o==TEXT("ver.par.intervencion")||o==TEXT("ver.par.trabajo")||o==TEXT("ver.par.patologia")){
        FString id;
        if(o==TEXT("ver.par.red")&&(d->Curso>=6||d->Ejercicio)){
            FAstraCaminos::Abrir(a,FString());
            return true;
        }
        if(o==TEXT("ver.cal.red")&&d->Grafo)id=d->Grafo->Ruta();
        if(o==TEXT("ver.par.intervencion"))id=d->Texto(TEXT("medicamento"));
        if(o==TEXT("ver.par.trabajo"))id=d->Texto(TEXT("trabajo"));
        if(o==TEXT("ver.par.patologia"))id=d->Texto(TEXT("patologia"));
        if(id.IsEmpty())id=d->Texto(TEXT("enlace"));
        if(id.Len())FAstraCaminos::Abrir(a,id);
        return true;
    }
    if(AstraEscalas::Orden(a,*d,o))return true;
    if(d->Calculo&&d->Grafo){d->Grafo->Orden(o,frac);return true;}
    if(o==TEXT("ver.par.entrada")||o==TEXT("ver.par.resultado")){
        d->CambiarPanel(a,3);
        if(o==TEXT("ver.par.entrada")&&d->Calculo&&d->Grafo)d->Grafo->Abrir(d->Texto(TEXT("pinA")));
        return true;
    }
    if(o==TEXT("ver.par.indice")){d->CambiarPanel(a,1);return true;}
    if(o==TEXT("ver.par.fuente")){d->CambiarPanel(a,2);return true;}
    if(o==TEXT("ver.par.grafo")){d->CambiarPanel(a,3);return true;}
    if(o.StartsWith(TEXT("ver.par.ir."))){
        const int n=FCString::Atoi(*o.Mid(11));
        if(d->Bloques.IsValidIndex(n)){
            const int paso=d->Bloques[n]->GetIntegerField(TEXT("desde"));
            d->Saltar(a,paso?r->Inicio[paso]+.001:0.,true);
        }
        return true;
    }
    if(o==TEXT("ver.par.anterior")||o==TEXT("ver.par.siguiente")){
        d->Hoja=FMath::Clamp(d->Hoja+(o==TEXT("ver.par.anterior")?-1:1),0,int((d->Bloques.Num()-1)/10));return true;
    }
    if(o==TEXT("ver.par.copiar")){
        FPlatformApplicationMisc::ClipboardCopy(*d->Texto(TEXT("url")));
        d->Aviso=TEXT("Enlace copiado");return true;
    }
    if(d->Optica&&d->Optica->Orden(a,*d,o,frac))return true;
    if(overlay)return true;
    if(d->Viaje&&d->Viaje->Orden(a,*d,o,frac))return true;
    if(d->DetalleO2&&d->DetalleO2->Orden(a,*d,o,frac))return true;
    if(d->Torax&&d->Torax->Orden(a,*d,o,frac))return true;
    if(o==TEXT("ver.par.tiempo")){
        d->Saltar(a,FMath::Clamp(frac,0.,1.)*r->Total,!r->Pausa);
    }else if(o==TEXT("ver.par.reloj")){
        d->Pausar(a,true);
        d->TiempoManual=FMath::Clamp(frac,0.,1.)*60.;
        d->Aplicar(a,r->T);
    }else if(o==TEXT("ver.par.voz")){
        r->Voz=!r->Voz;r->Sonar(a);d->AnteriorVoz=-1.;
    }else if(o==TEXT("ver.par.pausa")){
        AstraRelojParalelo::Reanudar(a);
    }else if(o==TEXT("ver.par.mas")||o==TEXT("ver.par.menos")||o==TEXT("ver.par.repetir")){
        const int salto=o==TEXT("ver.par.mas")?1:o==TEXT("ver.par.menos")?-1:0;
        const int n=FMath::Clamp(d->N+salto,0,r->Inicio.Num()-1);
        d->Saltar(a,r->Inicio[n]+.001,true);
    }else if(o==TEXT("ver.par.centrar")){
        if(d->Viaje){d->Viaje->Enfoque=-1;d->Viaje->Seguimiento=.0;}
        d->Giro=d->Eleva=0.;d->Zoom=1.;
    }else if(o==TEXT("ver.par.rotulos"))d->ConRotulos=!d->ConRotulos;
    else if(o==TEXT("ver.par.acercar"))Rueda(a,1.);
    else if(o==TEXT("ver.par.alejar"))Rueda(a,-1.);
    else if(o.StartsWith(TEXT("ver.par.rama."))){
        d->Pausar(a,true);
        d->RamaLibre=FMath::Clamp(FCString::Atoi(*o.Right(1)),0,2);
        d->Aplicar(a,r->T);
    }else if(o.StartsWith(TEXT("ver.par.canal."))){
        d->Pausar(a,true);
        d->SenalLibre=FMath::Clamp(FCString::Atoi(*o.Right(1)),0,2);
        d->CambiarPanel(a,3);
    }
    return true;
}
bool Tecla(FAstraAtlas& a,const FKey& k){
    auto d=AstraRelojParalelo::Obtener(a);
    if(!d)return false;
    auto pulsar=[&](const TCHAR* codigo){return Orden(a,codigo,.5);};
    if(k==EKeys::Escape)return pulsar(TEXT("ver.par.cerrar"));
    if(d->Calculo){
        if(k==EKeys::Left)return pulsar(TEXT("ver.cal.atras"));
        if(k==EKeys::Right)return pulsar(TEXT("ver.cal.adelante"));
        if(k==EKeys::Up)return pulsar(TEXT("ver.cal.anterior"));
        if(k==EKeys::Down)return pulsar(TEXT("ver.cal.siguiente"));
        if(k==EKeys::Enter)return pulsar(TEXT("ver.cal.red"));
        return true;
    }
    if(k==EKeys::E)return pulsar(TEXT("ver.esc.local"));
    if(k==EKeys::Q)return pulsar(d->Ejercicio?TEXT("ver.par.volver"):TEXT("ver.esc.reto"));
    if(d->Ejercicio){
        if(k==EKeys::Left)return pulsar(TEXT("ver.esc.prev"));
        if(k==EKeys::Right)return pulsar(TEXT("ver.esc.sig"));
        if(k==EKeys::One)return pulsar(TEXT("ver.esc.resp.0"));
        if(k==EKeys::Two)return pulsar(TEXT("ver.esc.resp.1"));
        if(k==EKeys::Three)return pulsar(TEXT("ver.esc.resp.2"));
        return true;
    }
    if(d->Escalas&&k==EKeys::Enter)return pulsar(TEXT("ver.esc.funcion"));
    if(k==EKeys::I)return pulsar(d->Indice?TEXT("ver.par.volver"):TEXT("ver.par.indice"));
    if(k==EKeys::F)return pulsar(d->Detalle?TEXT("ver.par.volver"):TEXT("ver.par.fuente"));
    if(k==EKeys::G)return pulsar(TEXT("ver.par.grafo"));
    if(k==EKeys::Right)return pulsar(d->Indice?TEXT("ver.par.siguiente"):TEXT("ver.par.mas"));
    if(k==EKeys::Left)return pulsar(d->Indice?TEXT("ver.par.anterior"):TEXT("ver.par.menos"));
    if(k==EKeys::SpaceBar)return pulsar(TEXT("ver.par.pausa"));
    if(k==EKeys::V)return pulsar(TEXT("ver.par.voz"));
    if(k==EKeys::R)return pulsar(TEXT("ver.par.repetir"));
    if(k==EKeys::Home)return pulsar(TEXT("ver.par.centrar"));
    if(k==EKeys::Enter)return pulsar(TEXT("ver.par.pelicula"));
    return true;
}
}