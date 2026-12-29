#include "AstraEscalas.h"
#include "AstraViajeOxigeno.h"
#include "AstraEstudioOptico.h"
#include "AstraCineTorax.h"
#include "AstraPanelParalelo.h"
#include "AstraRed.h"
#include "HAL/PlatformApplicationMisc.h"
namespace AstraEscalas {
using namespace AstraLienzoParalelo;
using namespace AstraDatos;
using A=FAstraAtlas;
using J=D::J;
using R=D::FRegreso;
static J Mapa(){
    static J js;
    if(!js)js=Leer(TEXT("origenes/escalas.json"));
    return js;
}
static J Zonas(){
    auto m=Mapa();
    return m&&m->HasField(TEXT("territorios"))?m->GetObjectField(TEXT("territorios")):J();
}
static J Region(const FString& nombre){
    auto z=Zonas();return z&&z->HasField(nombre)?z->GetObjectField(nombre):J();
}
static FString TemaClase(A& a){
    auto m=Mapa();if(!m||!a.Capitulos.IsValidIndex(a.Actual))return {};
    const auto& cl=a.Cap();
    auto id=Cadena(m->GetObjectField(TEXT("porId")),*cl.Id);
    return id.Len()?id:Cadena(m->GetObjectField(TEXT("grupos")),*cl.Grupo);
}
FString TemaActual(const D& d){
    if(d.Tema.Len())return d.Tema;
    if(d.Curso>=6)return TEXT("alveolo");
    auto m=Mapa();if(!m)return {};
    auto lista=m->GetObjectField(TEXT("pasos"));
    const auto id=FString::FromInt(d.Curso);
    if(!lista||!lista->HasField(id))return {};
    const auto& v=lista->GetArrayField(id);
    return v.IsValidIndex(d.N)?v[d.N]->AsString():FString();
}
static J Meta(const FString& id,int k){
    auto reg=Region(id);
    if(!reg||!reg->HasField(TEXT("tarjetas")))return {};
    const auto& tarjetas=reg->GetArrayField(TEXT("tarjetas"));
    return tarjetas.IsValidIndex(k)?tarjetas[k]->AsObject():J();
}
void Guardar(const D& d,R& estado){
    // Se vuelven a crear las mallas al regresar. Aquí sólo se conservan números.
    if(d.Torax){
        const auto& s=*d.Torax;
        estado.Extras={s.Separar,s.Exposicion,s.Aspereza,s.Luz,double(s.Canal),double(s.CanalManual),double(s.Panel),
                       double(s.Medidas),double(s.ConPulmon),double(s.ConCorazon),double(s.ConVasos),double(s.EscalaReal),double(s.Liso)};
    }else if(d.Viaje){
        const auto& s=*d.Viaje;
        estado.Extras={double(s.Manual),s.Ajuste,s.Corte,double(s.Comparar),double(s.Evidencia),double(s.Senal),double(s.Umbral),double(s.CapasCanal),double(s.Enfoque),s.Seguimiento,
                       double(s.MapaBomba),double(s.CapaBomba),double(s.IonBomba),double(s.NivelBomba),s.PlanoBomba,
                       s.VistaAnterior.X,s.VistaAnterior.Y,s.VistaAnterior.Z,double(s.FocoNube),double(s.VecinoBomba),s.EspesorBomba};
    }else if(d.Optica){
        const auto& s=*d.Optica;
        estado.Extras={s.Ampliacion,s.Yaw,s.Pitch,s.Fov,s.FaseLocal,s.Recorte.X,s.Recorte.Y,double(s.Guia),double(s.Llenar),double(s.AutoZoom)};
    }
}
static TArray<R> Recordar(A& a,D& d){
    auto pila=d.Regresos;
    if(pila.Num()>13)pila.RemoveAt(0);
    R v{d.OrdenCurso(),a.Vista->Relato->T,d.Giro,d.Eleva,d.Zoom,d.ConRotulos,d.RamaLibre,d.SenalLibre,d.TiempoManual};
    Guardar(d,v);
    pila.Add(MoveTemp(v));return pila;
}
void Restaurar(A& a,D& d,const R& estado){
    const auto& e=estado.Extras;
    if(d.Torax&&e.Num()==13){
        auto& s=*d.Torax;
        s.Separar=e[0];s.Exposicion=e[1];s.Aspereza=e[2];s.Luz=e[3];s.Canal=int(e[4]);
        s.CanalManual=e[5]>.5;s.Panel=e[6]>.5;s.Medidas=e[7]>.5;s.ConPulmon=e[8]>.5;
        s.ConCorazon=e[9]>.5;s.ConVasos=e[10]>.5;s.EscalaReal=e[11]>.5;s.Liso=e[12]>.5;
    }else if(d.Viaje&&e.Num()==21){
        auto& s=*d.Viaje;s.Manual=int(e[0]);s.Ajuste=e[1];s.Corte=e[2];s.Comparar=e[3]>.5;s.Evidencia=e[4]>.5;s.Senal=int(e[5]);s.Umbral=int(e[6]);s.CapasCanal=int(e[7]);s.Enfoque=int(e[8]);s.Seguimiento=e[9];s.Anterior=-1;
        s.MapaBomba=int(e[10]);s.CapaBomba=int(e[11]);s.IonBomba=int(e[12]);s.NivelBomba=int(e[13]);s.PlanoBomba=e[14];
        s.VistaAnterior=FVector(e[15],e[16],e[17]);s.FocoNube=int(e[18]);s.VecinoBomba=int(e[19]);s.EspesorBomba=e[20];
    }else if(d.Optica&&e.Num()==10){
        auto& s=*d.Optica;
        s.Ampliacion=e[0];s.Yaw=e[1];s.Pitch=e[2];s.Fov=e[3];s.FaseLocal=e[4];s.Recorte=FVector2D(e[5],e[6]);
        s.Guia=e[7]>.5;s.Llenar=e[8]>.5;s.AutoZoom=e[9]>.5;
    }
    if(e.Num())d.Colocar(a,.0);
}
bool Retornar(A& a){
    if(!a.EscalaVolver||!a.EscalaVolver->Viaje.Num())return false;
    auto pila=a.EscalaVolver->Viaje;
    R v=pila.Pop();
    if(!AstraPerspectiva::Comando(a,v.Curso)||!a.Vista||!a.Vista->Paralelos)return false;
    auto& d=*a.Vista->Paralelos;
    a.EscalaVolver.Reset();
    d.Regresos=MoveTemp(pila);
    d.Saltar(a,v.T,false);
    d.Giro=v.Giro;d.Eleva=v.Eleva;d.Zoom=v.Zoom;d.ConRotulos=v.Rotulos;
    d.RamaLibre=v.Rama;d.SenalLibre=v.Senal;d.TiempoManual=v.Manual;
    d.Aplicar(a,v.T);d.Colocar(a,.0);Restaurar(a,d,v);return true;
}
static FString Cod(int k){
    const TCHAR* ids[]={TEXT("paralelos"),TEXT("circuitos"),TEXT("destinos"),TEXT("diagnostico"),TEXT("torax"),TEXT("senales"),TEXT("alveolar"),TEXT("criomapa")};
    return k>=0&&k<=7?FString(ids[k]):FString();
}
void Visitar(A& a,D& d,int index,int paso,bool correr){
    if(index<0||index>7||paso<0)return;
    auto pila=Recordar(a,d);
    if(index!=d.Curso&&!AstraParalelos::Abrir(a,Cod(index)))return;
    auto& nuevo=*a.Vista->Paralelos;
    auto r=a.Vista->Relato;
    if(!r||!r->Inicio.IsValidIndex(paso))return;
    nuevo.Regresos=MoveTemp(pila);nuevo.Tema.Reset();
    nuevo.Giro=nuevo.Eleva=0.;nuevo.Zoom=1.;
    nuevo.Saltar(a,paso?r->Inicio[paso]+.001:.0,correr);
}
static void AbrirFicha(A& a,D* d,const J& tarjeta,bool directo=false){
    if(!tarjeta)return;
    const int k=tarjeta->GetIntegerField(TEXT("curso")),i=tarjeta->GetIntegerField(TEXT("paso"));
    if(k>=0){
        if(d)Visitar(a,*d,k,i,true);
        else if(AstraPerspectiva::Comando(a,Cod(k))&&a.Vista&&a.Vista->Paralelos){
            auto& v=*a.Vista;
            if(v.Relato&&v.Relato->Inicio.IsValidIndex(i))v.Paralelos->Saltar(a,i?v.Relato->Inicio[i]+.001:0.,directo);
        }
        return;
    }
    auto dir=Cadena(tarjeta,TEXT("direccion"));
    if(dir.IsEmpty())return;
    auto regresar=MakeShared<FAstraOrigenParalelo>();
    if(d)regresar->Viaje=Recordar(a,*d);
    // La red local ya valida la existencia y el destino de cada referencia.
    if(FAstraCaminos::Abrir(a,dir)){
        FAstraCaminos::Orden(a,TEXT("red.ir"));
        if(d&&!a.Vista)a.EscalaVolver=regresar;
    }
}
void Iniciar(A& a,bool diag,const FString& tema){
    FString id=tema.Len()?tema:TemaClase(a);
    if(!Region(id))id=TEXT("pulmon");
    auto f=Meta(id,diag?4:1);
    if(!f){AstraPerspectiva::Comando(a,diag?TEXT("diagnostico"):TEXT("destinos"));return;}
    if(diag){AbrirFicha(a,nullptr,f,true);return;}
    // La vista de entrada conserva el cuerpo en la posición de esta clase.
    auto origen=Meta(id,0);
    if(!origen||origen->GetIntegerField(TEXT("curso"))<0)origen=f;
    if(origen->GetIntegerField(TEXT("curso"))<0){
        auto z=Mapa()->GetObjectField(TEXT("pasos"));
        int i=0;
        for(const auto& paso:z->GetArrayField(TEXT("2"))){
            if(paso->AsString()==id)break;
            ++i;
        }
        if(i>=z->GetArrayField(TEXT("2")).Num())i=0;
        origen=MakeShared<FJsonObject>();origen->SetNumberField(TEXT("curso"),2);origen->SetNumberField(TEXT("paso"),i);
    }
    AbrirFicha(a,nullptr,origen);
    if(a.Vista&&a.Vista->Paralelos){
        auto& d=*a.Vista->Paralelos;d.Tema=id;d.CambiarPanel(a,4);
    }
}
static void Proponer(A& a,D& d,int desplazamiento){
    if(!d.Retos.Num())return;
    if(!d.Ejercicio||!d.Retos.IsValidIndex(d.Pregunta)){
        int distancia=MAX_int32;d.Pregunta=0;
        for(int i=0;i<d.Retos.Num();++i){
            int pos=d.Retos[i]->GetIntegerField(TEXT("indiceGlobal"));
            int coste=FMath::Abs(pos-d.N);
            if(d.Fichas[pos]->GetIntegerField(TEXT("orden"))!=d.Valor(TEXT("orden")))coste+=233;
            if(coste<distancia){d.Pregunta=i;distancia=coste;}
        }
    }
    d.Pregunta=(d.Retos.Num()+d.Pregunta+desplazamiento)%d.Retos.Num();
    d.Opcion=-1;d.Aviso.Reset();
    d.CambiarPanel(a,5);
}
bool Orden(A& a,D& d,const FString& o){
    if(!o.StartsWith(TEXT("ver.esc.")))return false;
    if(o.StartsWith(TEXT("ver.esc.foco.")))return Elegir(a,d,o);
    if(o==TEXT("ver.esc.instrumento")&&d.Viaje){
        const auto k=d.Viaje->Deposito(d);
        auto qs=AstraDatos::Leer(TEXT("origenes/midiendo_proteinas.json"));
        if(qs&&qs->HasField(k)){
            auto ejemplo=qs->GetObjectField(k);
            if(ejemplo->HasField(TEXT("curso")))Visitar(a,d,5,ejemplo->GetIntegerField(TEXT("curso")),true);
        }
        return true;
    }
    if(o==TEXT("ver.esc.criomapa")){
        Visitar(a,d,7,0,true);return true;
    }
    if(o==TEXT("ver.esc.alveolo")){
        Visitar(a,d,6,0,true);
        return true;
    }
    if(o==TEXT("ver.esc.local")){
        if(d.Escalas){d.CambiarPanel(a,0);return true;}
        if(!Region(TemaActual(d)))return true;
        d.CambiarPanel(a,4);
    }else if(o.StartsWith(TEXT("ver.esc.tema."))){
        FString tema=o.Mid(13);
        if(Region(tema)){d.Tema=tema;d.CambiarPanel(a,4);}
    }else if(o==TEXT("ver.esc.funcion")||o==TEXT("ver.esc.diag")){
        AbrirFicha(a,&d,Meta(TemaActual(d),o==TEXT("ver.esc.funcion")?1:4));
    }else if(o.StartsWith(TEXT("ver.esc.ir."))&&(d.Escalas||(d.Viaje&&d.Viaje->Enfoque>=0))){
        int k=FCString::Atoi(*o.Mid(11));
        const FString id=TemaActual(d);
        if(k==2&&d.Curso!=6&&(id==TEXT("pulmon")||id==TEXT("alveolo")))Visitar(a,d,6,0,true);
        else AbrirFicha(a,&d,Meta(id,k));
    }else if(o==TEXT("ver.esc.reto"))Proponer(a,d,0);
    else if(d.Ejercicio&&d.Retos.IsValidIndex(d.Pregunta)){
        if(o==TEXT("ver.esc.prev"))Proponer(a,d,-1);
        if(o==TEXT("ver.esc.sig"))Proponer(a,d,1);
        if(o.StartsWith(TEXT("ver.esc.resp."))&&d.Opcion==-1)d.Opcion=FMath::Clamp(FCString::Atoi(*o.Right(1)),0,2);
        if(o==TEXT("ver.esc.prueba"))Visitar(a,d,d.Curso,d.Retos[d.Pregunta]->GetIntegerField(TEXT("indiceGlobal")),true);
        if(o==TEXT("ver.esc.copia")){
            auto tx=Cadena(d.Retos[d.Pregunta],TEXT("url"));
            if(tx.StartsWith(TEXT("https://"))){FPlatformApplicationMisc::ClipboardCopy(*tx);d.Aviso=TEXT("Enlace copiado");}
        }
    }
    return true;
}


void Mostrar(D& d,P& p){
    const double w=p.W,h=p.H;
    const auto id=TemaActual(d);const auto reg=Region(id);
    if(!reg)return;
    const auto grupo=Cadena(reg,TEXT("nombre"));
    const bool pulmonar=id==TEXT("pulmon")||id==TEXT("alveolo");
    const double left=FMath::Clamp(w*.412,505.,w-931.);
    const double x=left+39.,an=w-x-38.;
    p.Caja(0.,0.,left,h,0x03090F,.19f);
    p.Caja(left,0.,w-left,h,Base,.985f);
    p.Caja(left,0.,1.,h,Trazo);
    p.Hit(0.,0.,left,h,TEXT("ver.par.volver"));
    p.Caja(20.,26.,left-48.,69.,Base,.913f);
    p.Txt(38.,37.,TEXT("ANATOMY    /    ASTRA     ·     EN PAUSA"),11.8,Menta,true,left-82.);
    p.Txt(38.,59.,grupo,16.7,Blanco,true,left-80.);
    p.Caja(21.,h-111.,left-49.,78.,Base,.93f);
    p.Txt(38.,h-101.,d.Direccion()+TEXT("     ·     ")+d.TituloCurso(),12.2,Menta,true,left-84.);
    p.Txt(38.,h-73.,d.Texto(TEXT("bloque")),15.,Blanco,true,left-80.);
    p.Txt(x,32.,TEXT("ESCALAS    /    ELEGÍ QUÉ QUERÉS OBSERVAR"),13.,Menta,true,an-233.);
    p.Boton(w-246.,24.,207.,40.,TEXT("Volver a la vista    Esc"),TEXT("ver.par.volver"),false,12.);
    p.Txt(x,75.,grupo,25.,Blanco,true,an-(pulmonar?474.:338.));
    if(pulmonar)p.Boton(w-496.,77.,178.,37.,TEXT("Del mapa al ion    ›"),TEXT("ver.esc.criomapa"),d.Curso==7,12.4,Celeste);
    if(pulmonar){
        p.Boton(w-306.,77.,267.,37.,TEXT("Máquinas del alvéolo    ›"),TEXT("ver.esc.alveolo"),d.Curso==6,12.4,Menta);
    }
    p.Parrafo(x,125.,an-12.,Cadena(reg,TEXT("descripcion")),15.4,Texto2,2);
    const double cw=(an-28.)/3.,rh=(h-337.)/3.;
    const auto& q=reg->GetArrayField(TEXT("tarjetas"));
    for(int k=0;k<q.Num()&&k<9;++k){
        auto item=q[k]->AsObject();const int destino=item->GetIntegerField(TEXT("curso"));
        double xx=x+(k%3)*(cw+14.),yy=199.+(k/3)*rh;
        const bool fuerte=k==1;
        const double al=rh-13.;
        const bool foco=Encima(p,xx,yy,cw,al);
        const uint32 tinta=k>=6?Coral:k>=3?Celeste:Menta;
        p.Caja(xx,yy,cw,al,foco?0x214254:fuerte?0x163A3D:Hoja1);
        p.Caja(xx,yy,cw,2.2,foco||fuerte?tinta:Trazo);
        p.Txt(xx+16.,yy+16.,Cadena(item,TEXT("titulo")),12.9,tinta,true,cw-30.);
        const bool irCanal= k==2&&pulmonar&&d.Curso!=6;
        p.Parrafo(xx+16.,yy+52.,cw-32.,irCanal?FString(TEXT("Canal de sodio y bomba de la célula")):Cadena(item,TEXT("relacion")),15.7,Blanco,3,false,true);
        p.Txt(xx+16.,yy+al-33.,irCanal?TEXT("ALVÉOLO   /   3D"):destino==2?TEXT("O₂   /   ENERGÍA"):destino==3?TEXT("DIAGNÓSTICO"):destino==4?TEXT("TÓRAX  3D"):TEXT("ATLAS"),11.5,Texto2,true,cw-62.);
        p.Txt(xx+cw-47.,yy+al-43.,TEXT("›"),22.,tinta,true,25.,2);
        p.Hit(xx,yy,cw,al,irCanal?FString(TEXT("ver.esc.alveolo")):TEXT("ver.esc.ir.")+FString::FromInt(k));
    }
    const auto y=h-116.;
    if(d.Retos.Num())p.Boton(x,y,209.,40.,TEXT("Ponerme a prueba   Q"),TEXT("ver.esc.reto"),false,12.1,Ambar);
    else p.Boton(x,y,209.,40.,TEXT("Ver la red local   F2"),TEXT("ver.par.red"),false,12.1,Menta);
    p.Boton(x+221.,y,183.,40.,TEXT("Dependencias    G"),TEXT("ver.par.grafo"),false,12.,Menta);
    p.Boton(x+417.,y,187.,40.,TEXT("Fuentes   F"),TEXT("ver.par.fuente"),false,12.,Celeste);
    p.Boton(w-238.,y,200.,40.,TEXT("Índice del curso   I"),TEXT("ver.par.indice"),false,12.);
    p.Txt(x,y+57.,TEXT("Cada vista conserva la región de estudio. Al pasar al tejido, las formas y los tiempos son ilustrativos."),12.,Texto2,false,an);
}
void Reto(D& d,P& p){
    if(!d.Retos.IsValidIndex(d.Pregunta))return;
    const auto& q=d.Retos[d.Pregunta];
    const auto& opts=q->GetArrayField(TEXT("opciones"));
    int bien=q->GetIntegerField(TEXT("correcta"));
    const bool ver=d.Opcion>=0;
    const auto w=p.W,h=p.H,x=w*.054,an=w-2*x,mitad=(an-23.)*.50,xd=x+mitad+23.;
    const auto fin=h-139.;
    p.Caja(0.,0.,w,h,Base);
    p.Txt(x,35.,d.TituloCurso().ToUpper()+TEXT("    /    EJERCICIO ")+Dos(d.Pregunta+1)+TEXT("  DE  ")+Dos(d.Retos.Num()),13.,Menta,true,an-294.);
    p.Boton(w-x-234.,27.,234.,42.,TEXT("Volver a la vista   Esc"),TEXT("ver.par.volver"),false,12.5);
    p.Txt(x,85.,Cadena(q,TEXT("titulo")),24.,Blanco,true,an-28.);
    p.Parrafo(x,146.,an-5.,Cadena(q,TEXT("pregunta")),18.,Blanco,3);
    const double y=254.,alto=fin-y;
    p.Caja(x,y,mitad,alto,Hoja1);p.Caja(xd,y,mitad,alto,Hoja2);
    Sello(p,x+22.,y+24.,mitad-40.,TEXT("ELEGÍ UNA RESPUESTA"),Menta);
    for(int i=0;i<3;i++){
        const double yy=y+78.+i*(alto-159.)/3.,aa=(alto-159.)/3.-12.;
        bool sobre=!ver&&Encima(p,x+20.,yy,mitad-40.,aa);
        uint32 c=ver&&i==bien?Menta:i==d.Opcion?Coral:Texto2;
        p.Caja(x+20.,yy,mitad-40.,aa,ver&&i==bien?0x164443:i==d.Opcion?0x48262B:sobre?0x253E51:Base);
        p.Caja(x+20.,yy,3.,aa,c);
        p.Txt(x+39.,yy+aa*.5-14.,FString::FromInt(i+1),17.,c,true,32.);
        const FString s=opts[i]->AsString();const double wd=mitad-119.;
        p.Parrafo(x+76.,yy+aa*.5-(p.Mide(s,15.7,true)>wd?23.:12.),wd,s,15.7,Blanco,2,false,true);
        if(!ver)p.Hit(x+20.,yy,mitad-40.,aa,TEXT("ver.esc.resp.")+FString::FromInt(i));
    }
    p.Boton(x+20.,fin-65.,mitad-40.,41.,TEXT("Ver este paso en el modelo"),TEXT("ver.esc.prueba"),false,13.,Celeste);
    Sello(p,xd+24.,y+24.,mitad-46.,!ver?TEXT("ANTES DE RESPONDER"):bien==d.Opcion?TEXT("CORRECTO"):TEXT("REVISÁ LA RESPUESTA  ")+FString::FromInt(bien+1),!ver?Ambar:bien==d.Opcion?Menta:Coral);
    if(ver){
        p.Parrafo(xd+24.,y+76.,mitad-48.,Cadena(q,TEXT("comprobacion")),15.8,Blanco,5,false,true);
        p.Parrafo(xd+24.,y+215.,mitad-48.,Cadena(q,TEXT("explicacion")),15.3,Texto2,6);
    }else{
        p.Parrafo(xd+24.,y+87.,mitad-48.,Cadena(q,TEXT("prediccion")),16.5,Blanco,5,false,true);
        p.Parrafo(xd+24.,y+267.,mitad-48.,TEXT("Podés volver al modelo y revisar la explicación. Al elegir una opción vas a poder comprobar tu razonamiento."),15.,Texto2,4);
    }
    p.Txt(xd+24.,fin-105.,Cadena(q,TEXT("fuente")),12.1,Texto2,false,mitad-48.);
    p.Boton(xd+24.,fin-65.,210.,41.,TEXT("Copiar la fuente"),TEXT("ver.esc.copia"),false,12.5,Celeste);
    p.Txt(xd+247.,fin-56.,d.Aviso,12.,Menta,true,mitad-269.);
    p.Txt(x,h-78.,Cadena(q,TEXT("apartado")),14.,Texto2,true,an-604.);
    p.Boton(w-x-546.,h-91.,159.,43.,TEXT("‹   Anterior"),TEXT("ver.esc.prev"),false,13.);
    p.Boton(w-x-374.,h-91.,195.,43.,TEXT("Volver a intentar"),TEXT("ver.esc.reto"),false,13.);
    p.Boton(w-x-166.,h-91.,166.,43.,TEXT("Siguiente   ›"),TEXT("ver.esc.sig"),false,13.,Menta);
}
}