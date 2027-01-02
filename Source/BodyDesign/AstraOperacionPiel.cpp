#include "AstraOperacionTinta.h"
#include "AstraAccesoTorax.h"
#include "AstraRed.h"
#include "AstraBarreraPiel.h"
#include "HAL/PlatformApplicationMisc.h"
#include "AstraPielTapon.inl"
#include "AstraPielCorte.inl"

using OP=FAstraOperacion;
#include "AstraBordeNativo.inl"
#include "AstraDoblePiel.inl"
#include "AstraParedVascular.h"
#include "AstraQuirofano.h"
#include "AstraClasePared.inl"
#include "AstraFotoPared.inl"
namespace AulaPiel {
constexpr int Grupos[]={0,3,9,13,16,21,26};
static const TCHAR* const Nombres[]={TEXT("Tórax"),TEXT("Capas"),TEXT("Herida"),TEXT("Coagulación"),TEXT("Control"),TEXT("Esternón")};
inline AstraBarrera::Ensayo EnsayoDe(const OP& o){
    using namespace AstraBarrera;
    Ensayo e=Escena(o.Frase,o.U);
    if(o.PruebaPiel){e.T=o.RelojPiel;e.Profundidad=o.NivelPiel;e.Modo=o.ControlPiel?Caso::Control:Caso::Aspirar;}
    return e;
}
}
bool OP::CargarPiel(TArray<FAstraTexto>& caps){
    const auto v=AstraDatos::Leer(TEXT("operacion/piel.json"));
    if(!v)return false;
    FAstraTexto c;c.Id=TEXT("by_piel");c.Grupo=TEXT("Operación");c.Seccion=TEXT("bypass");
    c.Titulo=v->GetStringField(TEXT("titulo"));c.Duracion=v->GetNumberField(TEXT("duracion"));
    c.Bajada=TEXT("Piel, vasos, hemostasia y sangrado del esternón.");
    const auto& reloj=v->GetArrayField(TEXT("inicio"));const auto& fichas=v->GetArrayField(TEXT("planos"));
    if(fichas.Num()!=AulaPiel::Grupos[6]||reloj.Num()!=fichas.Num()||!FMath::IsFinite(c.Duracion))return false;
    TArray<LeccionPiel> temp;
    for(int i=0;i<fichas.Num();++i){
        const auto& r=fichas[i]->AsObject();const double pos=reloj[i]->AsNumber();
        if(!r||!FMath::IsFinite(pos)||pos>=c.Duracion||(!i&&pos!=0.)||(i&&pos<=c.Inicio.Last()))return false;
        auto& f=temp.AddDefaulted_GetRef();
        f.Grupo=int(r->GetNumberField(TEXT("grupo")));f.Local=int(r->GetNumberField(TEXT("local")));
        if(f.Grupo<0||f.Grupo>=6||i<AulaPiel::Grupos[f.Grupo]||i>=AulaPiel::Grupos[f.Grupo+1])return false;
        f.Titulo=r->GetStringField(TEXT("titulo"));f.Clave=r->GetStringField(TEXT("clave"));
        f.Pregunta=r->GetStringField(TEXT("pregunta"));f.Detalle=r->GetStringField(TEXT("lectura"));f.Limite=r->GetStringField(TEXT("limite"));
        f.Fuente=r->GetStringField(TEXT("fuente"));f.Enlace=r->GetStringField(TEXT("url"));f.Destino=r->GetStringField(TEXT("destino"));
        const FString voz=r->GetStringField(TEXT("voz"));
        if(!PorID.Contains(f.Destino)||!f.Enlace.StartsWith(TEXT("https://"))||voz.IsEmpty()||f.Local<0)return false;
        c.Frases.Add(voz);c.Inicio.Add(pos);
    }
    FichasPiel=MoveTemp(temp);caps.Add(MoveTemp(c));return true;
}
bool OP::TienePiel()const{
    return !ClasePiel&&!ClaseQ&&!ClaseT&&!ClaseEco&&!Demostracion&&Enlace<0&&!FichasPiel.IsEmpty()&&
        (Es(TEXT("linea"))||Es(TEXT("incision"))||Es(TEXT("esternon"))||Es(TEXT("separador"))||Es(TEXT("cierre")));
}
bool OP::IniciarPiel(A& a,int n,bool borde){
    const int32* ix=a.Indice.Find(borde?TEXT("by_borde"):TEXT("by_piel"));
    if(!ix||!(borde?FichasBorde:FichasPiel).IsValidIndex(n))return false;
    const double tiempo=a.Capitulos[*ix].Inicio[n];
    const bool piel=Activa(a)&&ClasePiel,misma=piel&&!ClasePared&&borde==ClaseBorde;
    const Registro antes=piel?VueltaPiel:(Activa(a)&&TienePiel()?Guardar(a):Registro{});
    const bool desde=borde&&piel&&!ClaseBorde&&!ClasePared&&!PruebaPiel;
    const Registro retorno=desde?Guardar(a):DesdePiel;
    const bool volver=desde||(misma&&VuelveAPiel);
    Busca.Cancelar();Visitando=false;a.Salir=false;Panel.Reset();PruebaPiel=false;
    if(FAstraCaminos::Activo(a))a.Caminos.Reset();
    if(misma){a.Pausa=false;a.MoverTiempo(tiempo);}else a.Ver(*ix,tiempo);
    VueltaPiel=antes;VuelveAPiel=volver;DesdePiel=retorno;Pieza=-1;Foco=0.;Estado.Reset();
    a.Zoom=Acercar=1.;a.Giro=a.Elevacion=0.;
    ActualizarPiel(a,0.);return true;
}
void OP::ActualizarPiel(A& a,double dt){
    const auto& c=a.Cap();int j=0;
    while(c.Inicio.IsValidIndex(j+1)&&a.Tiempo>=c.Inicio[j+1])++j;
    if(j!=Frase){
        Frase=j;Pieza=-1;NombreParte.Reset();Estado.Reset();Foco=0.;
        a.Zoom=Acercar=1.;a.Giro=a.Elevacion=0.;
    }
    Local=a.Tiempo-c.Inicio[j];U=FMath::Clamp(Local/((c.Inicio.IsValidIndex(j+1)?c.Inicio[j+1]:c.Duracion)-c.Inicio[j]),0.,1.);
    Reloj=a.Tiempo;
    if(PruebaPiel&&CorrePiel&&Panel.IsEmpty()){
        RelojPiel=FMath::Min(1.,RelojPiel+dt/9.);
        if(RelojPiel>=1.)CorrePiel=false;
    }
    a.E.Id=c.Id;a.E.T=PruebaPiel?RelojPiel*9.:a.Tiempo;a.E.U=PruebaPiel?RelojPiel:U;
    a.E.Frase=Frase;a.E.Fase=LeccionesPiel()[Frase].Grupo;
    const double k=a.Grabador?1.:1.-FMath::Exp(-11.*dt);
    Acercar+=(a.Zoom-Acercar)*k;Foco+=((Pieza>=0?1.:0.)-Foco)*k;
}
void OP::GeometriaPiel(FAstraDibujo& e,FVector& centro,double& alto,double& giro,double& eleva){
    if(ClasePared){GeometriaPared(e,centro,alto,giro,eleva);return;}
    if(ClaseBorde&&!PruebaPiel){GeometriaBorde(e,centro,alto,giro,eleva);return;}
    const auto ens=AulaPiel::EnsayoDe(*this);
    if(!PruebaPiel&&(Frase<3||Frase>=21)){
        const int plano=Frase==0?0:Frase<=2?1:Frase<=22?2:Frase==23?3:4;
        const double u=Frase==0?U*.55:Frase==1?U*.5:Frase==2?.5+.5*U:Frase==21?.78*U:Frase==22?.78+.22*U:Frase==24?.5*U:Frase==25?.5+.5*U:U;
        const auto m=AstraBarrera::Resolver(ens);
        AstraAccesoTorax::PielTorax(e,plano,u,Reloj,m.Escape,AstraBarrera::Visible(ens,m),centro,alto,giro,eleva);
    }else if(!PruebaPiel&&Frase>=13&&Frase<=15){
        AstraPielTapon::Mostrar(e,Frase-13,U,Reloj,centro,alto,giro,eleva);
    }else if(!PruebaPiel&&Frase==3&&U<.31){
        AstraAccesoTorax::PielTorax(e,0,.55+.45*U/.31,Reloj,0.,0.,centro,alto,giro,eleva);
    }else{
        const double u=Frase==3?(U-.31)/.69:U;
        AstraCortePiel::Trozo corte(e,PruebaPiel?17:Frase,u,PruebaPiel?RelojPiel*9.:Reloj,ens);
        corte.Generar(centro,alto,giro,eleva);
    }
}
bool OP::TeclaPiel(A& a,const FKey& k){
    if(Panel==TEXT("buscar")||Panel==TEXT("figuras"))return false;
    auto cmd=[&](const TCHAR* t){return Orden(a,t,.5);};
    if(k==EKeys::Escape||k==EKeys::BackSpace)return cmd(!Panel.IsEmpty()?TEXT("op.cerrar"):PruebaPiel?TEXT("op.p.probar"):TEXT("op.p.volver"));
    if(k==EKeys::Home)return cmd(TEXT("op.inicio"));
    if(k==EKeys::F4)return cmd(TEXT("op.buscar"));
    if(k==EKeys::F)return cmd(TEXT("op.p.fuente"));
    if(!Panel.IsEmpty())return true;
    if(k==EKeys::SpaceBar)return cmd(TEXT("op.p.pausa"));
    if(k==EKeys::P)return cmd(ClasePared?TEXT("op.p.marcas"):TEXT("op.p.probar"));
    if(k==EKeys::A&&PruebaPiel)return cmd(TEXT("op.p.a"));
    if(k==EKeys::B&&PruebaPiel)return cmd(TEXT("op.p.b"));
    if(k==EKeys::D&&PruebaPiel)return cmd(TEXT("op.p.control"));
    if(k==EKeys::H)return cmd(TEXT("op.p.volver"));
    if(k==EKeys::C)return cmd(TEXT("op.centrar"));
    if(k==EKeys::N)return cmd(TEXT("op.rotulos"));
    if(k==EKeys::R)return cmd(TEXT("op.p.repetir"));
    if(k==EKeys::Left)return cmd(TEXT("op.p.menos"));
    if(k==EKeys::Right)return cmd(TEXT("op.p.mas"));
    return true;
}
bool OP::MandarPiel(A& a,const FString& c,double f){
    if(c==TEXT("op.inicio")||c==TEXT("op.cerrar")||c==TEXT("op.buscar")||c==TEXT("op.voz"))return false;
    if(Panel==TEXT("buscar")||Panel==TEXT("figuras"))return false;
    if(c==TEXT("op.p.fuente")){Menu(a,TEXT("fuentePiel"));return true;}
    const auto& ficha=LeccionesPiel()[FraseObservable()];
    if(c==TEXT("op.p.equipo")&&Panel==TEXT("fuentePiel")&&ClaseBorde&&FraseObservable()>=15&&FraseObservable()<=19){
        FPlatformApplicationMisc::ClipboardCopy(TEXT("https://ohiomedical.com/wp-content/uploads/Principles-of-Vacuum-Clinical-Application-in-the-Hospital-Environment-SOT645.pdf#page=19"));
        Estado=TEXT("Referencia copiada");return true;
    }
    if(c==TEXT("op.p.copiar")){FPlatformApplicationMisc::ClipboardCopy(*ficha.Enlace);Estado=TEXT("Enlace copiado");return true;}
    if(c==TEXT("op.p.origen")){const auto paso=ficha;Panel.Reset();
        if(paso.Destino==TEXT("piel"))return IniciarPiel(a,paso.Local);
        Cambiar(a,paso.Destino);
        if(a.Cap().Inicio.IsValidIndex(paso.Local))a.MoverTiempo(a.Cap().Inicio[paso.Local]);return true;}
    if(!Panel.IsEmpty())return true;
    if(c==TEXT("op.rotar")||c==TEXT("op.centrar")||c==TEXT("op.rotulos")||c==TEXT("zoom+")||c==TEXT("zoom-"))return false;
    if(c.StartsWith(TEXT("op.pieza."))){if(!a.Pausa)a.CambiarPausa();CorrePiel=false;return false;}
    auto ir=[&](int i){return ClasePared?IniciarPared(a,i):IniciarPiel(a,i,ClaseBorde);};
    if(ClasePared&&c==TEXT("op.p.marcas")){MarcasPared=!MarcasPared;return true;}
    if(ClasePared&&c==TEXT("op.p.probar"))return false;
    if(c.StartsWith(TEXT("op.p.ir.")))return ir(FCString::Atoi(*c.Mid(8)));
    if(c==TEXT("op.p.volver")){
        if(ClaseBorde&&VuelveAPiel){
            const Registro d=DesdePiel;
            if(!IniciarPiel(a))return false;
            a.MoverTiempo(d.Tiempo);ActualizarPiel(a,0.);
            a.Zoom=Acercar=d.Zoom;a.Giro=d.Giro;a.Elevacion=d.Elev;
            if(d.Pausa!=a.Pausa)a.CambiarPausa();
            return true;
        }
        const Registro r=VueltaPiel;
        const bool ya=ClaseBorde&&r.Id==TEXT("incision");
        if(r.Id.IsEmpty())Cambiar(a,ClasePared?TEXT("mamaria"):TEXT("incision"));else Restaurar(a,r);
        if(ya)DetalleYaVisto=true;
    }else if(c==TEXT("op.p.probar")){
        PruebaPiel=!PruebaPiel;
        if(PruebaPiel){
            VeniaPausada=a.Pausa;if(!a.Pausa)a.CambiarPausa();
            ControlPiel=ClaseBorde?(Frase==18||Frase==19):(Frase==19||Frase==20);CorrePiel=true;RelojPiel=0.;
            NivelPiel=Frase==(ClaseBorde?12:9)?.33:Frase==(ClaseBorde?13:10)?.66:1.;
        }else if(!VeniaPausada&&a.Pausa)a.CambiarPausa();
        Pieza=-1;Foco=0.;a.Giro=a.Elevacion=0.;a.Zoom=Acercar=1.;
    }else if(PruebaPiel){
        if(c==TEXT("op.p.control"))ControlPiel=!ControlPiel;
        else if(c==TEXT("op.p.a"))ControlPiel=false;
        else if(c==TEXT("op.p.b"))ControlPiel=true;
        else if(c==TEXT("op.p.nivel"))NivelPiel=AstraBarrera::Recorta(f);
        else if(c==TEXT("op.p.t")){RelojPiel=AstraBarrera::Recorta(f);CorrePiel=false;}
        else if(c==TEXT("op.p.repetir")){RelojPiel=0.;CorrePiel=true;}
        else if(c==TEXT("op.p.pausa")){if(RelojPiel>=1.)RelojPiel=0.;CorrePiel=!CorrePiel;}
        else if(c==TEXT("op.p.menos")||c==TEXT("op.p.mas")){
            RelojPiel=AstraBarrera::Recorta(RelojPiel+(c==TEXT("op.p.mas")?.05:-.05));CorrePiel=false;
        }
    }else if(c==TEXT("op.p.t")){a.MoverTiempo(a.Cap().Duracion*f);ActualizarPiel(a,0.);}
    else if(c==TEXT("op.p.pausa")){
        if(a.Pausa&&a.Tiempo>=a.Cap().Duracion-.09)return ir(0);
        a.CambiarPausa();
    }else if(c==TEXT("op.p.menos")||c==TEXT("op.p.mas")||c==TEXT("op.p.repetir")){
        return ir(FMath::Clamp(Frase+(c==TEXT("op.p.menos")?-1:c==TEXT("op.p.mas")?1:0),0,LeccionesPiel().Num()-1));
    }
    return true;
}


namespace AulaPiel {
using namespace TintaPuente;
static void Comparar(OP& o,Pintor& p,double x,double y,double w,double h){
    using namespace AstraBarrera;
    const auto e=EnsayoDe(o);const auto m=Resolver(e);const bool manual=o.PruebaPiel;
    const bool b=e.Modo==Caso::Control,a=e.Modo==Caso::Aspirar;
    const auto& ficha=o.FichasPiel[manual?(b?19:17):o.Frase];
    const bool hueso=e.Modo==Caso::Oseo;
    const uint32 co=0xFF8C84,liquido=0x803E4A;
    if(manual){
        p.Boton(x,y,w*.5-5.,42.,TEXT("A    Solo aspirar"),TEXT("op.p.a"),!b,14.,ambar);
        p.Boton(x+w*.5+5.,y,w*.5-5.,42.,TEXT("B    Controlar también"),TEXT("op.p.b"),b,14.,agua);
        y+=62.;h-=62.;
    }
    p.Txt(x,y,manual?TEXT("MISMA HERIDA    /    CAMBIÁ CON D"):ficha.Clave.ToUpper(),12.9,agua,true,w);
    p.Txt(x,y+31.,manual?TEXT("Profundidad de la abertura"):ficha.Pregunta,18.8,papel,true,w);
    if(manual){
        const TCHAR* capa=m.Profundidad==0.?TEXT("Intacta"):m.Profundidad<e.Zona.Asa()?TEXT("Vasos intactos"):m.Profundidad<=e.Zona.Rama()?TEXT("Capilar"):TEXT("Dos fuentes");
        p.Txt(x,y+34.,capa,13.5,ambar,true,w,2);
        Barra(p,x+4.,y+86.,w-8.,TEXT("op.p.nivel"),e.Profundidad,ambar);
        p.Txt(x,y+100.,TEXT("Superficie"),11.4,gris,true,w);p.Txt(x,y+100.,TEXT("Dermis"),11.4,gris,true,w,2);
        y+=70.;h-=70.;
    }
    // Cada magnitud tiene su propia escala relativa. En el modo de ensayo la
    // comparación punteada se calcula con el mismo reloj y la misma profundidad.
    const double t=y+80.,alto=manual?FMath::Clamp(.222*h,96.,119.):FMath::Clamp(.354*h,142.,252.),base=t+alto;
    const int n=114;
    const double izquierda=x+9.,derecha=x+w-9.;
    p.Caja(x,t-12.,w,alto+24.,0x05111D);
    const double reloj=izquierda+e.T*(derecha-izquierda);
    for(int i=0;i<=4;++i){
        const double v=t+alto*i*.25;
        p.Linea2(izquierda,v,derecha,v,0x26394A,1.,.68f);
    }
    double anterior=0.,contraste=0.,nivel=0.;
    for(int i=0;i<=n;i++){
        const double r=FMath::Min(e.T,double(i)/n);
        const double px=izquierda+(derecha-izquierda)*r;
        Ensayo sub=e;sub.T=r;
        const auto fila=Resolver(sub);
        const double flujo=base-fila.Escape*alto*.946,vol=base-Visible(e,fila)*alto*.92;
        if(i&&vol<base-.1)p.Caja(anterior,vol,px-anterior+.12,base-vol,liquido,.89f);
        if(i)p.Linea2(anterior,nivel,px,flujo,co,2.55);
        if(b){
            sub.Modo=Caso::Aspirar;
            const auto mA=Fuente(sub,r);
            const double valor=base-mA.Escape*alto*.946;
            if(i&&(i/3)%2==0&&FMath::Abs(valor-flujo)>3.)p.Linea2(anterior,contraste,px,valor,gris,1.75);
            contraste=valor;
        }
        anterior=px;nivel=flujo;
        if(r>=e.T)break;
    }
    p.Linea2(reloj,t,reloj,base,agua,1.3,.84f);Punto(p,reloj,base-m.Escape*alto*.946,co,4.);
    p.Txt(x+7.,base+18.,TEXT("Inicio"),11.3,gris,true,w);
    p.Txt(x,base+18.,TEXT("Tiempo del ensayo"),11.3,gris,true,w-7.,2);
    p.Caja(x,base+55.,23.,3.,co);p.Txt(x+34.,base+45.,TEXT("Salida actual"),13.3,co,true,w*.45);
    p.Caja(x+w*.51,base+49.,22.,14.,liquido);p.Txt(x+w*.51+32.,base+45.,TEXT("Sangre visible"),13.3,0xF3B6C4,true,w*.49-34.);
    const double dy=base+86.;
    const TCHAR* estado=m.Escape<.002?TEXT("Sin salida"):m.Escape<.055?TEXT("Muy baja"):m.Escape<.4?TEXT("Baja"):TEXT("Activa");
    Dato(p,x,dy,.33*w,TEXT("Fuente"),estado,m.Escape>.06?co:agua,17.1);
    Dato(p,x+.33*w,dy,.34*w,TEXT("Cantidad visible"),Num(m.Reserva*100.,1)+TEXT(" u"),papel,17.1);
    Dato(p,x+.67*w,dy,.33*w,TEXT("Ya retirado"),Num(m.Retirada*100.,1)+TEXT(" u"),azul,17.1);
    const FString mensaje=manual?(m.Escape==0.?TEXT("La abertura todavía no alcanza un vaso. Probá avanzar hasta que aparezca una nueva fuente."):
            b?TEXT("El trazo punteado conserva la salida de A. Alterná los ensayos y comprobá qué cambia al despejar el campo."):
              TEXT("El líquido retirado cuenta como sangre que ya salió. Probá B sin mover el tiempo y compará la fuente.")):ficha.Detalle;
    const double pie=y+h-54.;
    p.Parrafo(x,dy+(manual?59.:65.),w,mensaje,manual?14.2:15.2,papel,manual?3:4);
    const TCHAR* nota=hueso?TEXT("Borde del hueso · Mecanismo ilustrativo"):b?TEXT("Punteado   /   Salida en A"):a?TEXT("El aspirador retira líquido del surco"):TEXT("La salida depende de los vasos alcanzados");
    p.Caja(x,pie-9.,w,1.,surco);
    p.Txt(x,pie,nota,12.,ambar,true,w);
    p.Txt(x,pie+25.,TEXT("u = unidades del modelo   ·   Escalas relativas, sin equivalencia en mL"),11.6,gris,false,w);
}
static void Lamina(OP& o,Pintor& p,double x,double y,double w,double h){
    const bool grasa=o.Frase==(o.ClaseBorde?8:7);
    const auto& f=o.LeccionesPiel()[o.Frase];
    p.Txt(x,y,TEXT("MICROSCOPÍA   /   PIEL HUMANA"),12.6,agua,true,w);
    p.Txt(x,y+29.,TEXT("Hematoxilina y eosina"),18.6,papel,true,w);
    const double alto=FMath::Min(h-266.,w*.94),ww=FMath::Min(w*.58,alto*241./324.);
    const auto r=o.Cuadro(p,TEXT("PielCorte41.jpg"),x,y+75.,ww,alto,-1,4./750.,5./334.,245./750.,329./334.);
    const double tx=x+ww+25.,ta=w-ww-25.;
    constexpr double sitios[]={.090,.148,.250,.571};
    const TCHAR* nombres[]={TEXT("Epidermis"),TEXT("Dermis papilar"),TEXT("Dermis reticular"),TEXT("Hipodermis")};
    const uint32 colores[]={0xFFDAA0,0xFFAB9C,0xFFAB9C,0xF6C565};
    const int actual=o.ClaseBorde?(grasa?(o.U<.28?1:o.U<.58?2:3):0):(grasa?3:o.U<.55?0:o.U<.77?1:2);
    for(int j=0;j<4;++j){
        const bool foco=j==actual;
        const double cy=r.Top+(r.Bottom-r.Top)*sitios[j],cx=r.Left+(r.Right-r.Left)*.307;
        const double py=r.Top+(r.Bottom-r.Top)*(.081+.191*j);
        const uint32 col=foco?colores[j]:gris;
        if(foco){
            p.Linea2(cx,cy,r.Right+9.,cy,0x192034,3.7);
            p.Linea2(cx,cy,r.Right+9.,cy,col,1.5);
            p.Linea2(r.Right+8.,cy,tx-6.,py,col,1.4);
            Aro(p,cx,cy,8.,0x192034,3.2);Aro(p,cx,cy,7.1,col,1.6);
        }
        p.Txt(tx,py-10.,nombres[j],foco?14.5:12.7,col,true,ta);
    }
    p.Parrafo(tx,r.Top+.761*(r.Bottom-r.Top),ta,TEXT("Referencia humana. Región sin especificar."),12.3,gris,3);
    p.Parrafo(x,r.Bottom+17.,w,f.Detalle,14.7,papel,3);
    p.Caja(x,y+h-70.,w,1.,surco);
    p.Txt(x,y+h-56.,TEXT("Linares-Gonzalez y cols.   ·   Life, 2021   ·   Fig. 1a   ·   CC BY 4.0"),11.2,agua,true,w);
    p.Txt(x,y+h-30.,TEXT("Histología, U. de Granada   ·   Recorte y marcadores de Astra"),11.3,gris,false,w);
}

static void Orientar(OP& o,Pintor& p,double x,double y,double w,double h){
    const int n=o.Frase;const auto& f=o.FichasPiel[n];
    const bool pared=n<3||n>23,celula=n>=13&&n<=15;
    p.Txt(x,y,f.Clave.ToUpper(),12.7,agua,true,w);
    p.Parrafo(x,y+34.,w,f.Pregunta,20.,papel,2,false,true);
    const double zona=y+.237*h;
    const int activo=pared?(n==0?0:n<3?1:2):celula?n-13:(n==4?0:n==5?1:n==3?(o.U<.48?0:o.U<.75?1:2):-1);
    if(n==8){
        const double z=zona-24.;
        // Mismo origen y misma escala para las dos medidas, nunca se sustituyen
        // por un falso ecograma. Se muestra la media de cada capa por separado.
        const AstraBarrera::Perfil tejido;
        const double valores[]={tejido.Epidermis,tejido.Dermis};
        for(int j=0;j<2;++j){
            const double top=z+j*71.;
            const uint32 c=j?0xFFAE9C:0xF7D59A;
            p.Txt(x,top,j?TEXT("Dermis"):TEXT("Epidermis"),15.,c,true,w*.52);
            p.Txt(x,top,Num(valores[j],3)+TEXT(" mm"),15.,papel,true,w,2);
            p.Caja(x,top+31.,w,15.,surco);p.Caja(x,top+31.,w*valores[j]/2.,15.,c);
        }
        p.Txt(x,z+137.,TEXT("Medias del pecho   ·   50 MHz   ·   Corte longitudinal"),12.,gris,true,w);
        p.Txt(x,z+163.,TEXT("Wang y cols.    /    Tabla 3    ·    74 participantes"),11.8,agua,false,w);
    }else{
        const TCHAR* capas[]={TEXT("Epidermis"),TEXT("Dermis"),TEXT("Hipodermis")};
        const TCHAR* anterior[]={TEXT("Piel"),TEXT("Esternón"),TEXT("Pericardio")};
        const TCHAR* respuesta[]={TEXT("Vaso"),TEXT("Plaquetas"),TEXT("Fibrina")};
        const TCHAR* notas[]={TEXT("Barrera"),TEXT("Vasos y fibras"),TEXT("Tejido graso")};
        const TCHAR* refs[]={TEXT("Cubre el tórax"),TEXT("Pared ósea"),TEXT("Envuelve el corazón")};
        const TCHAR* estados[]={TEXT("Se estrecha"),TEXT("Se adhieren"),TEXT("Refuerza")};
        const uint32 tints[]={0xF7D59A,0xFFAB99,0xF9C166};
        const int niveles[]={4,5,7},zonas[]={3,21,24};
        const double cw=(w-16.)/3.;
        p.Linea2(x+cw*.5,zona+16.,x+w-cw*.5,zona+16.,surco,2.);
        for(int i=0;i<3;++i){
            const double left=x+i*(cw+8.),cx=left+cw*.5;
            const auto ton=i==activo?(celula?agua:tints[i]):gris;
            if(!Cine(p)){
                const int destino=pared?zonas[i]:celula?i+13:niveles[i];
                p.Hit(left,zona-3.,cw,112.,TEXT("op.p.ir.")+FString::FromInt(destino));
            }
            p.Caja(cx-17.,zona-3.,34.,38.,panel);
            Aro(p,cx,zona+16.,i==activo?12.:8.,ton,i==activo?2.1:1.2);
            if(i==activo)Punto(p,cx,zona+16.,ton,4.5);
            p.Txt(left,zona+46.,pared?anterior[i]:celula?respuesta[i]:capas[i],15.2,ton,true,cw,1);
            p.Parrafo(left,zona+76.,cw,pared?refs[i]:celula?estados[i]:notas[i],12.4,gris,2,true);
        }
    }
    const double detalle=y+(n==8?.565:.49)*h;
    p.Caja(x,detalle-17.,w,1.,surco);
    p.Txt(x,detalle,TEXT("DÓNDE MIRAR"),11.9,agua,true,w);
    p.Parrafo(x,detalle+28.,w,f.Detalle,16.4,papel,4);
    p.Caja(x,y+h-119.,w,1.,surco);
    p.Txt(x,y+h-100.,celula?TEXT("TIEMPO Y ESCALA"):TEXT("QUÉ TENER EN CUENTA"),11.6,ambar,true,w);
    p.Parrafo(x,y+h-73.,w,f.Limite,14.5,gris,3);
}
}
void OP::MostrarPiel(P& p){
    using namespace TintaPuente;
    auto& a=p.A;const auto& cap=a.Cap();
    const bool cine=Cine(p);
    const int n=FraseObservable();
    const bool rastro=ClaseBorde&&!PruebaPiel;
    const auto& ficha=LeccionesPiel()[n];
    const double y=PY-PH*.5,bajo=PY+PH*.5;
    p.Caja(0.,0.,An,y,tinta);p.Caja(0.,y-1.,An,1.,surco);
    const FString banda=ClasePared?TEXT("BYPASS   /   PARED TORÁCICA    /    ")+Dig(ficha.Grupo+1)+TEXT("   ")+AtlasPared::Grupos[ficha.Grupo]:PruebaPiel?TEXT("LABORATORIO    /    HERIDA LOCAL"):rastro?TEXT("BYPASS   /   INCISIÓN    /    ")+Dig(ficha.Grupo+1)+TEXT("   ")+MarcoPiel::Nombres[ficha.Grupo]:
        TEXT("BYPASS    /    PIEL Y HEMOSTASIA     /     ")+Dig(ficha.Grupo+1)+TEXT("   ")+FString(AulaPiel::Nombres[ficha.Grupo]).ToUpper();
    p.Txt(23.,10.,banda,11.9,agua,true,An*.53-42.);
    p.Txt(23.,cine?30.:36.,PruebaPiel?TEXT("Comparar una misma herida"):ficha.Titulo,22.8,papel,true,An*.53-39.);
    if(cine){
        p.Txt(An*.54,10.,TEXT("ANATOMY   /   ASTRA       ·       ")+Dig(n+1)+TEXT("  DE  ")+Dig(LeccionesPiel().Num()),11.4,gris,true,An*.46-24.,2);
        p.Txt(An*.52,34.,ClasePared?ficha.Pregunta:rastro?TEXT("De la incisión al capilar"):TEXT("¿Por qué sangra al abrir el pecho?"),14.1,ambar,true,An*.48-24.,2);
    }else{
        p.Boton(An-677.,21.,91.,47.,TEXT("Inicio"),TEXT("op.inicio"),false,12.7);
        p.Boton(An-576.,21.,111.,47.,TEXT("Buscar   F4"),TEXT("op.buscar"),false,12.7,azul);
        p.Boton(An-455.,21.,108.,47.,TEXT("Fuente   F"),TEXT("op.p.fuente"),false,12.7,azul);
        if(ClasePared){
            p.Boton(An-337.,21.,137.,47.,TEXT("Marcas    P"),TEXT("op.p.marcas"),MarcasPared,12.9,ambar);
            p.Boton(An-190.,21.,167.,47.,VueltaPiel.Id.IsEmpty()?TEXT("Ver cirugía    V"):TEXT("Volver al punto    V"),TEXT("op.p.volver"),true,12.9);
        }else{
        p.Boton(An-337.,21.,137.,47.,PruebaPiel?TEXT("Ver clase   P"):TEXT("Probar   P"),TEXT("op.p.probar"),PruebaPiel,12.9,ambar);
        p.Boton(An-190.,21.,167.,47.,(VueltaPiel.Id.IsEmpty()&&!VuelveAPiel)?(rastro?TEXT("Incisión    B"):TEXT("Incisión    H")):
            (rastro?(SeguimosIncision?TEXT("Volver al paso    B"):TEXT("Volver al punto    B")):TEXT("Volver al punto    H")),TEXT("op.p.volver"),true,12.9);
        }
    }
    Modelo(p);
    if(!ClasePared&&Etiquetas&&(rastro?(n==7||n==8||n==10):(n==5||n==6||n==7))){
        const FString clave=rastro?(n==7?TEXT("Epidermis"):n==8?(U<.58?TEXT("Dermis"):TEXT("Hipodermis")):TEXT("Glóbulo rojo")):n==5?(U<.59?TEXT("Glóbulo rojo"):TEXT("Difusión")):n==7?TEXT("Adipocitos"):U<.55?TEXT("Epidermis"):U<.77?TEXT("Dermis papilar"):TEXT("Dermis reticular");
        const auto& regs=p.A.E.Rotulos;
        for(int i=0;i<regs.Num()&&i<Anclas.Num();++i)if(regs[i].Texto==clave){
            const auto& v=Anclas[i];
            if(v.X<20.||v.X>PW-20.||v.Y<y+18.||v.Y>bajo-64.)continue;
            const double radio=(n==(rastro?10:5)?16.:12.)+1.35*FMath::Cos(4.55*Reloj);
            Aro(p,v.X,v.Y,radio,0x192034,3.8);
            Aro(p,v.X,v.Y,radio,regs[i].Color,1.75);
        }
    }
    if(ClasePared)MostrarPared(p);
    else if(DobleBorde())MostrarBorde(p);
    else{
    p.Caja(PW,y,An-PW,PH,panel);p.Caja(PW,y,1.,PH,surco);
    const double x=PW+31.,w=An-x-30.;
    if(rastro||n==6||n==7)AulaPiel::Lamina(*this,p,x,y+30.,w,PH-52.);
    else if((n>=9&&n<=12)||(n>=16&&n<=23))AulaPiel::Comparar(*this,p,x,y+27.,w,PH-42.);
    else AulaPiel::Orientar(*this,p,x,y+35.,w,PH-61.);
    }
    const bool micro=n>=13&&n<=15,torax=n<3||n>=21||(n==3&&U<.31);
    const bool aparatos=!ClasePared&&(rastro?(n==6||(n>=15&&n<=19)):(n>=16&&n<=20));
    const TCHAR* visto=ClasePared?AtlasPared::Punto(n):rastro?((n<=4||n>=23||(n==5&&U<.40))?TEXT("Tórax   /   Recreación"):
       n==6?TEXT("Micrótomo   /   Esquema sin escala"):(n>=15&&n<=19)?TEXT("Instrumentos fuera de escala"):
       n>=20?TEXT("Vaso dérmico   /   Modelo"):TEXT("Piel   /   Ampliación didáctica")):aparatos?TEXT("Dermis   /   Instrumentos fuera de escala"):torax?(n==1||n==2?TEXT("Atlas   /   Cara interna del tórax"):n>=21&&n<=23?TEXT("Borde esternal   /   Poros ilustrativos"):TEXT("Atlas   /   Vista anterior")):
        micro?TEXT("Arteriola   /   Corte didáctico"):n<9?TEXT("Piel   /   Reconstrucción didáctica"):TEXT("Dermis   /   Modelo local");
    const double an=p.Mide(visto,11.7,true)+32.;
    p.Caja(14.,bajo-46.,an,34.,tinta,.94f);
    p.Txt(27.,bajo-38.,visto,11.7,gris,true,an-21.);
    // La barra se calcula con el mismo campo de visión del modelo, también al girar y acercar.
    if(AltoCM>1.e-7&&!aparatos){
        const double maximo=AltoCM*112./PH;
        double paso=FMath::Pow(10.,FMath::FloorToDouble(FMath::LogX(10.,maximo)));
        if(5.*paso<=maximo)paso*=5.;else if(2.*paso<=maximo)paso*=2.;
        const double px=PH*paso/AltoCM,cx=PW-(cine?84.:322.);
        const FString unidad=paso>=1.?Num(paso,0)+TEXT(" cm"):paso>=.1?Num(paso*10.,0)+TEXT(" mm"):Num(paso*10000.,0)+TEXT(" µm");
        p.Caja(cx-70.,bajo-54.,140.,43.,tinta,.90f);p.Txt(cx-68.,bajo-50.,unidad,11.8,papel,true,136.,1);
        p.Caja(cx-px*.5,bajo-22.,px,1.5,papel);for(double j:{-.5,.5})p.Caja(cx+px*j,bajo-28.,1.4,7.,papel);
    }
    if(!cine){
        if(ClasePared){
            p.Boton(16.,y+12.,173.,37.,TEXT("Campo realista    J"),TEXT("op.45.campo"),false,12.8,ambar);
            p.Boton(199.,y+12.,152.,37.,TEXT("Disecciones    I"),TEXT("op.45.disecciones"),false,12.8,agua);
        }
        if(!FichasBorde.IsEmpty()&&!PruebaPiel&&!ClaseBorde&&!ClasePared)
            p.Boton(14.,y+12.,257.,37.,TEXT("Ver la incisión en contexto    B"),TEXT("op.borde"),false,12.6,agua);
        p.Boton(PW-240.,bajo-49.,113.,37.,TEXT("Rótulos   N"),TEXT("op.rotulos"),false,12.2,Etiquetas?agua:gris);
        p.Boton(PW-117.,bajo-49.,102.,37.,TEXT("Centrar   C"),TEXT("op.centrar"),false,12.2);
    }
    p.Caja(0.,bajo,An,Al-bajo,tinta);p.Caja(0.,bajo,An,1.,surco);
    const double tam=cine?17.1:15.6,pos=PruebaPiel?RelojPiel:FMath::Clamp(a.Tiempo/cap.Duracion,0.,1.);
    const FString linea=PruebaPiel?TEXT("Mové la profundidad y el tiempo. Al cambiar de A a B se conserva el instante. Con P volvés a la clase donde la dejaste."):cap.Frases[Frase];
    const bool dos=p.Mide(linea,tam)>An-114.;
    p.Parrafo(48.,bajo+(cine?(dos?14.:28.):(dos?8.:18.)),An-96.,linea,tam,papel,2,true);
    if(cine){p.Caja(0.,Al-3.,An*pos,3.,agua);return;}
    const int grupos=ClasePared?AtlasPared::Cantidad:ClaseBorde?MarcoPiel::Cantidad:6;
    const double ancho=(An-48.-11.*(grupos-1))/grupos;
    for(int i=0;i<grupos;++i)
        p.Boton(24.+i*(ancho+11.),Al-93.,ancho,32.,Dig(i+1)+TEXT("    ")+(ClasePared?AtlasPared::Grupos[i]:ClaseBorde?MarcoPiel::Nombres[i]:AulaPiel::Nombres[i]),TEXT("op.p.ir.")+FString::FromInt(ClasePared?AtlasPared::Inicio[i]:ClaseBorde?MarcoPiel::InicioGrupo[i]:AulaPiel::Grupos[i]),i==(ClaseBorde?MarcoPiel::Grupo(Frase):ficha.Grupo),12.6);
    p.Boton(24.,Al-52.,74.,37.,PruebaPiel?TEXT("−"):TEXT("Atrás"),TEXT("op.p.menos"),false,12.5);
    const bool pausa=PruebaPiel?!CorrePiel:a.Pausa;
    p.Boton(108.,Al-52.,175.,37.,pausa?(pos>.999?TEXT("Reiniciar"):TEXT("Continuar")):TEXT("Pausa   Espacio"),TEXT("op.p.pausa"),true,12.6);
    p.Boton(293.,Al-52.,93.,37.,PruebaPiel?TEXT("+"):TEXT("Siguiente"),TEXT("op.p.mas"),false,12.4);
    p.Txt(405.,Al-43.,PruebaPiel?Num(pos*100.,0)+TEXT(" %"):Tiempo(a.Tiempo),12.,papel,true);
    Barra(p,474.,Al-33.,An-474.-359.,TEXT("op.p.t"),pos);
    p.Txt(An-358.,Al-43.,PruebaPiel?TEXT("Fin"):Tiempo(cap.Duracion),12.,gris,true,62.,2);
    p.Boton(An-278.,Al-52.,121.,37.,TEXT("Repetir   R"),TEXT("op.p.repetir"),false,12.4);
    p.Boton(An-147.,Al-52.,123.,37.,a.Voz?TEXT("Sin voz"):TEXT("Activar voz"),TEXT("op.voz"),false,12.4);
    if(Panel==TEXT("fuentePiel")){
        const double l=An-710.,v=y+21.,anchoF=682.,h=406.;
        p.Hit(0.,0.,An,Al,TEXT("op.cerrar"));p.Caja(l,v,anchoF,h,tinta,.993f);p.Hit(l,v,anchoF,h,TEXT("op.p.nada"));p.Caja(l,v,4.,h,agua);
        p.Txt(l+27.,v+21.,TEXT("REFERENCIA    /    ")+Dig(n+1),12.,agua,true);
        p.Boton(l+anchoF-123.,v+12.,104.,35.,TEXT("Cerrar   Esc"),TEXT("op.cerrar"),false,12.3);
        p.Parrafo(l+27.,v+61.,anchoF-54.,ficha.Fuente,17.1,papel,3);
        p.Parrafo(l+27.,v+140.,anchoF-54.,ficha.Enlace,13.,azul,2);
        p.Parrafo(l+27.,v+202.,anchoF-54.,ficha.Limite,15.,papel,3);
        if(ClaseBorde&&n>=15&&n<=19){
            p.Parrafo(l+27.,v+249.,anchoF-54.,TEXT("Equipo de aspiración convencional. El líquido se recoge en el frasco. El nivel es ilustrativo."),13.,gris,2);
            p.Boton(l+27.,v+292.,anchoF-54.,32.,TEXT("Ohio Medical   ·   Aspiración quirúrgica   ·   pág. 19     /     Copiar fuente del equipo"),TEXT("op.p.equipo"),false,12.5,agua);
        }else if(ClasePared)p.Parrafo(l+27.,v+269.,anchoF-54.,TEXT("Las fotografías y la TC son de muestras diferentes. Los dos ejes arteriales proceden del atlas. Sus ramas y el tejido blando están modelados."),13.,gris,3);
        else p.Parrafo(l+27.,v+269.,anchoF-54.,TEXT("Vasos y flujos esquemáticos. Las fuentes explican el fenómeno. La reconstrucción no reproduce una herida individual."),13.,gris,3);
        p.Boton(l+27.,v+h-69.,anchoF*.425,46.,Estado.IsEmpty()?TEXT("Copiar enlace"):Estado,TEXT("op.p.copiar"),false,13.2,azul);
        p.Boton(l+37.+anchoF*.425,v+h-69.,anchoF*.575-64.,46.,ficha.Destino==TEXT("piel")?TEXT("Ampliar en la clase de piel"):TEXT("Ver en la operación"),TEXT("op.p.origen"),true,13.2);
    }else if(!Panel.IsEmpty())Paneles(p);
}