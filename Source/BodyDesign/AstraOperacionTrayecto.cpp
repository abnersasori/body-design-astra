#include "AstraOperacionTinta.h"
#include "AstraRed.h"
#include "HAL/PlatformApplicationMisc.h"
using OP=FAstraOperacion;

bool OP::CargarTrayecto(TArray<FAstraTexto>& caps){
    const auto voz=AstraDatos::Leer(TEXT("operacion/trayecto.json"));
    const auto doc=AstraDatos::Leer(TEXT("operacion/trayecto_fuentes.json"));
    if(!voz||!doc)return false;
    FAstraTexto c;c.Id=TEXT("by_trayecto");c.Seccion=TEXT("bypass");c.Grupo=TEXT("Operación");
    c.Titulo=voz->GetStringField(TEXT("titulo"));c.Duracion=voz->GetNumberField(TEXT("duracion"));
    c.Bajada=TEXT("Seguí la mamaria izquierda desde la pared del pecho hasta la coronaria.");
    const auto& a0=voz->GetArrayField(TEXT("inicio"));const auto& frase=voz->GetArrayField(TEXT("frases"));
    const auto& temas=voz->GetArrayField(TEXT("fichas"));const auto& zonas=voz->GetArrayField(TEXT("focos"));
    const auto& fuentes=doc->GetArrayField(TEXT("fuentes"));
    constexpr int total=AstraQuirofano::Tramos[6];
    if(a0.Num()!=total||frase.Num()!=total||temas.Num()!=total||zonas.Num()!=total||fuentes.Num()!=total)return false;
    TArray<TramoMamaria> tmp;
    for(int i=0;i<total;++i){
        const auto& r=fuentes[i]->AsObject();const auto& ficha=temas[i]->AsArray();const double t=a0[i]->AsNumber();
        if(ficha.Num()!=2||!r||r->GetNumberField(TEXT("frase"))!=i||!FMath::IsFinite(t)||t<0.||(!i&&t!=0.)||(i&&t<=c.Inicio.Last()))return false;
        auto& nota=tmp.AddDefaulted_GetRef();
        nota.Grupo=int(zonas[i]->AsNumber());
        if(nota.Grupo<0||nota.Grupo>5||i<AstraQuirofano::Tramos[nota.Grupo]||i>=AstraQuirofano::Tramos[nota.Grupo+1])return false;
        nota.Titulo=ficha[0]->AsString();nota.Clave=ficha[1]->AsString();
        nota.Fuente=r->GetStringField(TEXT("nombre"));nota.Enlace=r->GetStringField(TEXT("url"));nota.Destino=r->GetStringField(TEXT("destino"));
        nota.Local=int(r->GetNumberField(TEXT("local")));
        if(!PorID.Contains(nota.Destino)||nota.Local<0||!nota.Enlace.StartsWith(TEXT("https://")))return false;
        c.Inicio.Add(t);c.Frases.Add(frase[i]->AsString());
    }
    if(!FMath::IsFinite(c.Duracion)||c.Duracion<=c.Inicio.Last())return false;
    OrigenVaso=MoveTemp(tmp);caps.Add(MoveTemp(c));return true;
}
bool OP::TieneTrayecto()const{
    return !ClaseT&&!ClaseQ&&!ClaseEco&&!Demostracion&&Enlace<0&&OrigenVaso.Num()&&
        (Es(TEXT("mamaria"))||Es(TEXT("pericardio"))||Es(TEXT("conducto"))||Es(TEXT("estabilizador"))||
        Es(TEXT("encuentro"))||Es(TEXT("union"))||Es(TEXT("dos_vias"))||Es(TEXT("territorio")));
}
bool OP::IniciarTrayecto(A& a,int n){
    const int32* ix=a.Indice.Find(TEXT("by_trayecto"));
    if(!ix||!OrigenVaso.IsValidIndex(n))return false;
    const double s=a.Capitulos[*ix].Inicio[n];
    const bool seguir=Activa(a)&&ClaseT;
    const Registro memoria=seguir?VueltaT:(Activa(a)&&TieneTrayecto()?Guardar(a):Registro{});
    Busca.Cancelar();Visitando=false;a.Salir=false;Panel.Reset();
    if(FAstraCaminos::Activo(a))a.Caminos.Reset();
    if(seguir){a.Pausa=false;a.MoverTiempo(s);}else a.Ver(*ix,s);
    VueltaT=memoria;
    a.Zoom=Acercar=1.;a.Giro=a.Elevacion=0.;Pieza=-1;Foco=0.;Estado.Reset();
    ActualizarQuirofano(a,0.);
    return true;
}
bool OP::TeclaTrayecto(A& a,const FKey& k){
    if(Panel==TEXT("buscar")||Panel==TEXT("figuras"))return false;
    auto orden=[&](const TCHAR* s){return Orden(a,s,.5);};
    if(k==EKeys::Escape||k==EKeys::BackSpace)return orden(Panel.IsEmpty()?TEXT("op.t.volver"):TEXT("op.cerrar"));
    if(k==EKeys::F4)return orden(TEXT("op.buscar"));
    if(k==EKeys::Home)return orden(TEXT("op.inicio"));
    if(k==EKeys::F)return orden(TEXT("op.t.fuente"));
    if(!Panel.IsEmpty())return true;
    if(k==EKeys::SpaceBar)return orden(TEXT("op.t.pausa"));
    if(k==EKeys::Left)return orden(TEXT("op.t.menos"));
    if(k==EKeys::Right)return orden(TEXT("op.t.mas"));
    if(k==EKeys::R)return orden(TEXT("op.t.repetir"));
    if(k==EKeys::T)return orden(TEXT("op.t.volver"));
    if(k==EKeys::C)return orden(TEXT("op.centrar"));
    if(k==EKeys::N)return orden(TEXT("op.rotulos"));
    return true;
}
bool OP::MandarTrayecto(A& a,const FString& c,double f){
    if(c==TEXT("op.inicio")||c==TEXT("op.cerrar")||c==TEXT("op.buscar")||c==TEXT("op.voz"))return false;
    if(Panel==TEXT("buscar")||Panel==TEXT("figuras"))return false;
    if(c==TEXT("op.t.fuente")){Menu(a,TEXT("fuenteT"));return true;}
    if(c==TEXT("op.t.copiar")){FPlatformApplicationMisc::ClipboardCopy(*OrigenVaso[Frase].Enlace);Estado=TEXT("Enlace copiado");return true;}
    if(c==TEXT("op.t.origen")){
        const TramoMamaria paso=OrigenVaso[Frase];
        Derivar(a,TEXT("bypass ")+paso.Destino,paso.Local);return true;
    }
    if(!Panel.IsEmpty())return true;
    if(c==TEXT("op.rotar")||c==TEXT("op.centrar")||c==TEXT("op.rotulos")||c==TEXT("zoom+")||c==TEXT("zoom-"))return false;
    if(c.StartsWith(TEXT("op.pieza."))){if(!a.Pausa)a.CambiarPausa();return false;}
    if(c.StartsWith(TEXT("op.t.ir.")))return IniciarTrayecto(a,FCString::Atoi(*c.Mid(8)));
    if(c==TEXT("op.t.volver")){
        const Registro r=VueltaT;
        if(r.Id.IsEmpty())Cambiar(a,TEXT("dos_vias"));else Restaurar(a,r);
    }else if(c==TEXT("op.t.t")){a.MoverTiempo(a.Cap().Duracion*f);ActualizarQuirofano(a,0.);}
    else if(c==TEXT("op.t.pausa")){
        if(a.Pausa&&a.Tiempo>=a.Cap().Duracion-.09)return IniciarTrayecto(a);
        a.CambiarPausa();
    }else if(c==TEXT("op.t.menos")||c==TEXT("op.t.mas")||c==TEXT("op.t.repetir")){
        return IniciarTrayecto(a,FMath::Clamp(Frase+(c==TEXT("op.t.menos")?-1:c==TEXT("op.t.mas")?1:0),0,OrigenVaso.Num()-1));
    }
    return true;
}


void OP::MostrarTrayecto(P& p){
    using namespace TintaPuente;
    auto& a=p.A;const auto& c=a.Cap();const auto& ficha=OrigenVaso[Frase];
    const bool cine=Cine(p);const double y=PY-.5*PH,bajo=PY+.5*PH;
    const TCHAR* zonas[]={TEXT("El obstáculo"),TEXT("En el pecho"),TEXT("Liberación"),TEXT("Nuevo trayecto"),TEXT("La sutura"),TEXT("Flujo común")};
    p.Caja(0.,0.,An,y,tinta);p.Caja(0.,y-1.,An,1.,surco);
    p.Txt(23.,10.,TEXT("BYPASS    /    MAMARIA IZQUIERDA     /     ")+Dig(ficha.Grupo+1)+TEXT("   ")+FString(zonas[ficha.Grupo]).ToUpper(),11.7,agua,true,An*.61-42.);
    p.Txt(23.,cine?30.:37.,ficha.Titulo,22.6,papel,true,An*.61-36.);
    if(cine){
        p.Txt(An*.55,10.,TEXT("ANATOMY   /   ASTRA       ·       ")+Dig(Frase+1)+TEXT("  DE  23"),11.3,gris,true,An*.45-24.,2);
        p.Txt(An*.55,34.,ficha.Clave,14.2,ambar,true,An*.45-24.,2);
    }else{
        p.Boton(An-632.,19.,109.,48.,TEXT("Inicio"),TEXT("op.inicio"),false,13.);
        p.Boton(An-512.,19.,128.,48.,TEXT("Buscar    F4"),TEXT("op.buscar"),false,13.,azul);
        p.Boton(An-373.,19.,128.,48.,TEXT("Fuente    F"),TEXT("op.t.fuente"),false,13.,azul);
        p.Boton(An-234.,19.,210.,48.,VueltaT.Id.IsEmpty()?TEXT("Ver el bypass    T"):TEXT("Volver al punto    T"),TEXT("op.t.volver"),true,13.);
    }
    Modelo(p);
    const TCHAR* visto=Frase<=3?TEXT("Corte del modelo    /    Corazón y coronaria"):
        Frase<=12?TEXT("Desde dentro    /    Mirando hacia el pecho"):
        Frase<=15?TEXT("Desde delante    /    Pared del pecho abierta"):
        Frase<=17?TEXT("Vista exterior    /    Reconstrucción"):
        Frase<=21?TEXT("Corte didáctico    /    El color indica el origen"):
        TEXT("Vista completa    /    Referencia clavicular");
    const double anchoCaja=p.Mide(visto,11.9,true)+34.;
    p.Caja(14.,bajo-45.,anchoCaja,34.,tinta,.92f);p.Txt(28.,bajo-37.,visto,11.9,gris,true,anchoCaja-21.);
    if(!cine){
        p.Boton(PW-286.,bajo-46.,132.,37.,TEXT("Rótulos    N"),TEXT("op.rotulos"),false,12.,Etiquetas?agua:gris);
        p.Boton(PW-141.,bajo-46.,124.,37.,TEXT("Centrar   C"),TEXT("op.centrar"),false,12.);
    }
    const double tam=cine?17.:15.8,pos=FMath::Clamp(a.Tiempo/c.Duracion,0.,1.);
    p.Caja(0.,bajo,An,Al-bajo,tinta);p.Caja(0.,bajo,An,1.,surco);
    const bool dos=p.Mide(c.Frases[Frase],tam)>An-112.;
    p.Parrafo(52.,bajo+(cine?(dos?13.:28.):(dos?9.:19.)),An-104.,c.Frases[Frase],tam,papel,2,true);
    if(cine){p.Caja(0.,Al-3.,An*pos,3.,agua);return;}
    const double b=(An-104.)/6.;
    for(int i=0;i<6;i++){
        p.Boton(24.+i*(b+11.),Al-93.,b,32.,Dig(i+1)+TEXT("    ")+zonas[i],TEXT("op.t.ir.")+FString::FromInt(AstraQuirofano::Tramos[i]),i==ficha.Grupo,12.4);
    }
    p.Boton(24.,Al-52.,74.,37.,TEXT("Atrás"),TEXT("op.t.menos"),false,12.5);
    p.Boton(108.,Al-52.,175.,37.,a.Pausa?(pos>.999?TEXT("Reiniciar"):TEXT("Continuar")):TEXT("Pausa   Espacio"),TEXT("op.t.pausa"),true,12.6);
    p.Boton(293.,Al-52.,93.,37.,TEXT("Siguiente"),TEXT("op.t.mas"),false,12.4);
    p.Txt(405.,Al-43.,Tiempo(a.Tiempo),12.,papel,true);
    Barra(p,474.,Al-33.,An-474.-359.,TEXT("op.t.t"),pos);
    p.Txt(An-358.,Al-43.,Tiempo(c.Duracion),12.,gris,true,62.,2);
    p.Boton(An-278.,Al-52.,121.,37.,TEXT("Repetir   R"),TEXT("op.t.repetir"),false,12.4);
    p.Boton(An-147.,Al-52.,123.,37.,a.Voz?TEXT("Sin voz"):TEXT("Activar voz"),TEXT("op.voz"),false,12.4);
    if(Panel==TEXT("fuenteT")){
        const double x=An-665.,w=638.,h=381.,v=y+24.;
        p.Hit(0.,0.,An,Al,TEXT("op.cerrar"));p.Caja(x,v,w,h,tinta,.985f);p.Hit(x,v,w,h,TEXT("op.t.nada"));
        p.Caja(x,v,4.,h,agua);
        p.Txt(x+27.,v+22.,TEXT("REFERENCIA     /     ")+Dig(Frase+1),12.,agua,true);
        p.Boton(x+w-123.,v+12.,104.,35.,TEXT("Cerrar   Esc"),TEXT("op.cerrar"),false,12.3);
        p.Parrafo(x+27.,v+65.,w-54.,ficha.Fuente,18.,papel,2);
        p.Parrafo(x+27.,v+128.,w-54.,ficha.Enlace,13.,azul,2);
        p.Parrafo(x+27.,v+182.,w-54.,TEXT("Este ejemplo conserva la entrada de la mamaria izquierda. Las ramas, los cierres y el movimiento son una reconstrucción didáctica. Hay otras formas de hacer un bypass."),15.4,gris,4);
        p.Boton(x+27.,v+h-69.,w*.425,46.,Estado.IsEmpty()?TEXT("Copiar enlace"):Estado,TEXT("op.t.copiar"),false,13.2,azul);
        p.Boton(x+37.+w*.425,v+h-69.,w*.575-64.,46.,TEXT("Ver en la operación"),TEXT("op.t.origen"),true,13.2);
    }else if(!Panel.IsEmpty())Paneles(p);
}
