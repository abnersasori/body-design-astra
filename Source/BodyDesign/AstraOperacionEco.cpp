#include "AstraOperacionTinta.h"
#include "AstraInjerto.h"
#include "AstraRed.h"
#include "AstraLatido.h"
#include "HAL/PlatformApplicationMisc.h"

using OP=FAstraOperacion;
namespace EcoDeCuatroCamaras {
using namespace TintaPuente;
using Mesa=AstraEcoDocente::Mesa;

static const TCHAR* const referencias[]={
    TEXT("https://commons.wikimedia.org/wiki/File:Transesophageal_echo.jpg"),
    TEXT("https://www.mdpi.com/2227-9059/13/11/2680"),
    TEXT("https://doi.org/10.3389/fanes.2025.1490270.s002")
};
static const TCHAR* const nombres[]={TEXT("Origen del haz"),TEXT("Aurícula izq."),TEXT("Mitral"),TEXT("Ventrículo izq.")};
// El primer grupo describe el rectángulo de la figura 3B. Para el vídeo solo hay dos juegos de referencias manuales.
static V2 Referencia(int parte,int par){
    const V2 corte[]={{.467,.041},{.467,.253},{.538,.488},{.611,.645}};
    const V2 a[]={{348.,18.},{369.,92.},{360.,146.},{401.,217.}};
    const V2 b[]={{348.,18.},{369.,92.},{390.,148.},{394.,205.}};
    if(par<0)return corte[parte];
    const V2 pix=par==0?a[parte]:b[parte];
    return V2(pix.X/768.,pix.Y/420.);
}
struct Ventana {
    double X=0.,Y=0.,W=1.,H=1.;
    Ventana(V2 p,double k){
        W=H=1.-.51*k;
        X=FMath::Clamp(p.X-W*.5,0.,1.-W);Y=FMath::Clamp(p.Y-H*.5,0.,1.-H);
    }
    V2 Punto2D(const FSlateRect& r,V2 p)const{
        return V2(r.Left+(r.Right-r.Left)*(p.X-X)/W,r.Top+(r.Bottom-r.Top)*(p.Y-Y)/H);
    }
};
static void Area(Pintor& p,const Ventana& z,const FSlateRect& r){
    // Con el vídeo en marcha se orienta por una región. El ecógrafo no exportó contornos de valva.
    const V2 a=z.Punto2D(r,V2(337./768.,111./420.)),b=z.Punto2D(r,V2(434./768.,182./420.));
    for(int signoX:{-1,1})for(int signoY:{-1,1}){
        const double x=signoX==1?a.X:b.X,y=signoY==1?a.Y:b.Y;
        p.Linea2(x,y,x+12.*signoX,y,ambar,2.1);p.Linea2(x,y,x,y+12.*signoY,ambar,2.1);
    }
}
}
bool OP::EsEco()const{
    return Es(TEXT("via"))||Es(TEXT("sonda"))||Es(TEXT("plano"))||Es(TEXT("latido"));
}
void OP::IniciarEco(){
    const int etapa=Es(TEXT("latido"))?2:Es(TEXT("plano"))?1:0;
    const int parte=AntesDeLeer.Parte>=0?AntesDeLeer.Parte:Frase<4?0:Frase==4?1:Frase==5?2:3;
    Eco.Entrar(etapa,parte,Reloj,Es(TEXT("via"))?0.:U);
    if(etapa==2&&Manual&&TiempoVideo>=0.){
        Eco.Vista.Estudio=TiempoVideo;Eco.Vista.Pausa=Fijo;Eco.Origen=Eco.Vista;
    }
    Lector.Reloj=Eco.Vista.Atlas;
}
bool OP::MandoEco(A& a,const FString& cmd,double valor){
    using namespace EcoDeCuatroCamaras;
    auto& v=Eco.Vista;
    if(cmd==TEXT("op.estudio.copiar")){
        FPlatformApplicationMisc::ClipboardCopy(referencias[v.Plano]);Estado=TEXT("Enlace copiado");return true;
    }
    if(cmd==TEXT("op.estudio.pausa"))Eco.Invertir();
    if(cmd==TEXT("op.estudio.volver")){CentrarCaso(a);Eco.Restaurar();}
    if(cmd==TEXT("op.estudio.detalle")&&v.Plano!=0){v.Detalle=!v.Detalle;CentrarCaso(a);}
    if(cmd==TEXT("op.var.eco.atlas")&&v.Plano==2)Eco.RelojModelo(valor);
    if(cmd==TEXT("op.var.eco.video")&&v.Plano==2)Eco.RelojVideo(valor);
    if(cmd==TEXT("op.var.eco.via")&&v.Plano!=2)Eco.Via(valor);
    if(cmd==TEXT("op.eco.mas")||cmd==TEXT("op.eco.menos")){
        if(v.Plano==2)Eco.Pasar(cmd==TEXT("op.eco.mas")?1:-1);
        else Eco.Via(v.Recorrido+(cmd==TEXT("op.eco.mas")?.02:-.02));
    }
    if(cmd==TEXT("op.eco.ritmo"))Eco.Velocidad=Eco.Velocidad<.5?1.:.25;
    if(cmd==TEXT("op.eco.a")||cmd==TEXT("op.eco.b")){
        if(v.Plano==2){CentrarCaso(a);Eco.Comparar(cmd==TEXT("op.eco.a")?0:1);}
    }
    int proximo=v.Plano;
    if(cmd==TEXT("op.estudio.anterior"))proximo=(v.Plano+2)%3;
    if(cmd==TEXT("op.estudio.siguiente"))proximo=(v.Plano+1)%3;
    for(int j=0;j<4;j++){
        const FString k=FString::FromInt(j);
        if(j<3&&cmd==TEXT("op.eco.")+k)proximo=j;
        if(cmd==TEXT("op.eco.ver.")+k&&v.Plano>0&&(v.Plano==1||v.Par>=0)){
            CentrarCaso(a);v.Parte=j;
            if(v.Plano==1&&j>0&&v.Recorrido<.62)Eco.Via(.62);
        }
    }
    if(v.Plano==2&&v.Par<0)v.Parte=2;
    if(proximo!=v.Plano||cmd==TEXT("op.eco.0")){
        CentrarCaso(a);Estado.Reset();Eco.Elegir(proximo);
    }
    Lector.Reloj=v.Atlas;
    return true;
}



void OP::MostrarEco(P& p){
    using namespace TintaPuente;
    using namespace EcoDeCuatroCamaras;
    const auto& v=Eco.Vista;
    const int j=v.Plano;
    const bool video=j==2,corte=j==1,par=video&&v.Par>=0;
    const double y=PY-.5*PH,abajo=y+PH,x=PW+23.,w=An-PW-46.,pie=Al-57.;
    const TCHAR* pregunta[]={TEXT("¿Por qué la sonda queda detrás del corazón?"),TEXT("¿Cómo se convierte el corte en un abanico?"),TEXT("¿Qué cambia en la mitral durante el latido?")};
    const TCHAR* seccion[]={TEXT("1    Trayecto"),TEXT("2    Corte"),TEXT("3    Movimiento")};
    p.Caja(0.,0.,An,y,tinta);
    p.Txt(22.,12.,TEXT("OPERACIÓN   /   ECOGRAFÍA TRANSESOFÁGICA"),11.6,agua,true,PW-44.);
    p.Txt(22.,39.,pregunta[j],19.3,papel,true,PW-45.);
    if(p.A.Indice.Contains(TEXT("by_ecoguia")))p.Boton(x,4.,w-347.,30.,RetornoEco.Continuar>=0.?TEXT("Retomar guía    G"):TEXT("Guía con voz    G"),TEXT("op.eco.guia"),false,11.8,ambar);
    else p.Txt(x,10.,TEXT("DEL CUERPO A LA IMAGEN"),11.3,gris,true,w-347.);
    p.Boton(x+w-336.,4.,144.,30.,Estado.IsEmpty()?TEXT("Copiar fuente"):Estado,TEXT("op.estudio.copiar"),false,11.2,azul);
    p.Boton(x+w-185.,4.,185.,30.,TEXT("Volver al paso    C"),TEXT("op.estudio.salir"),true,11.9);
    const double an=(w-28.)/3.;
    for(int i=0;i<3;i++){
        const double l=x+(an+14.)*i;
        if(i)Flecha(p,V2(l-13.,58.),V2(l-2.,58.),i<=j?agua:tenue,1.5,5.);
        p.Boton(l,39.,an,38.,seccion[i],TEXT("op.eco.")+FString::FromInt(i),i==j,12.45);
    }
    p.Caja(0.,y-1.,An,1.,surco);
    Modelo(p);
    p.Caja(PW,y,An-PW,PH,panel);
    const double ty=y+18.,top=ty+42.;
    if(v.Plano==0){
        Franja(p,x,ty,w,TEXT("PERFIL    /    ILUSTRACIÓN ANATÓMICA"),TEXT("NHLBI    ·    NIH"));
        Cuadro(p,TEXT("Trayecto.jpg"),x,top,w,PH-217.);
        const double nota=abajo-143.;
        p.Txt(x,nota,TEXT("EL PERFIL DEL ATLAS MIRA AL OTRO LADO"),12.3,ambar,true,w);
        p.Parrafo(x,nota+25.,w,TEXT("Localizá la nariz y la columna en los dos perfiles. La tráquea lleva aire y queda delante del esófago. El extremo de la sonda envía ultrasonido desde el esófago, cerca de la aurícula izquierda."),14.,papel,4);
    }else{
        Franja(p,x,ty,w,corte?TEXT("TORRE Y PIRRI    /    FIGURA 3B"):TEXT("JAN Y COLS.    /    VIDEO 2"),corte?TEXT("0°   ·   CC BY 4.0"):TEXT("29°   ·   CC BY 4.0"));
        const double ht=corte?PH-248.:FMath::Min(w*420./768.,PH-286.);
        p.Caja(x,top,w,ht,0x010508);
        const V2 fijo=video&&!par?V2(385.5/768.,146.5/420.):Referencia(v.Parte,v.Par);
        const Ventana zona(fijo,Eco.Lupa);
        const auto marco=Cuadro(p,corte?TEXT("Plano.png"):TEXT(""),x,top,w,ht,video?v.Cuadro():-1,zona.X,zona.Y,zona.X+zona.W,zona.Y+zona.H);
        const auto punto=zona.Punto2D(marco,fijo);
        if(video&&!par)Area(p,zona,marco);
        else if(marco.Right>marco.Left&&marco.Bottom>marco.Top){
            Diana(p,punto.X,punto.Y,ambar,v.Parte==0?9.:13.);
            for(int i=0;i<4;i++){
                const V2 a=zona.Punto2D(marco,Referencia(i,v.Par));
                if(a.X>marco.Left+6.&&a.X<marco.Right-6.&&a.Y>marco.Top+5.&&a.Y<marco.Bottom-5.)
                    p.Hit(a.X-20.,a.Y-20.,40.,40.,TEXT("op.eco.ver.")+FString::FromInt(i));
            }
        }
        double z=top+ht+11.;
        if(video){
            p.Txt(x,z,TEXT("Cuadro ")+FString::FromInt(v.Cuadro()+1)+TEXT(" / 136   ·   ")+Num(v.Cuadro()/25.,2)+TEXT(" s"),11.4,agua,true,214.);
            Barra(p,x+222.,z+10.,w-232.,TEXT("op.var.eco.video"),v.Cuadro()/135.);
            z+=37.;
        }
        if(corte||par){
            for(int i=0;i<4;i++){
                const double sz=(w-21.)/4.;
                p.Boton(x+i*(sz+7.),z,sz,37.,nombres[i],TEXT("op.eco.ver.")+FString::FromInt(i),v.Parte==i,11.7);
            }
            z+=51.;
        }else{
            p.Txt(x,z,TEXT("ZONA DE LA MITRAL    /    MARCO FIJO"),11.9,ambar,true,w);
            z+=31.;
        }
        const TCHAR* cortes[]={
            TEXT("El vértice queda cerca de la sonda. El arco ancho es la parte más profunda. El círculo señala el origen del haz. En el modelo podés ver el cabezal que lo produce."),
            TEXT("La aurícula izquierda queda junto al esófago. Buscá la primera cavidad oscura desde el vértice. Su proximidad a la sonda la sitúa arriba en este corte."),
            TEXT("Entre la aurícula y el ventrículo aparecen trazos claros finos. Son ecos de las valvas de la mitral. En el siguiente plano podés mirar cómo se mueven."),
            TEXT("Seguí el recorrido desde la aurícula a través de la mitral. Del otro lado está el ventrículo izquierdo. En este plano se ve hacia tu derecha.")};
        const TCHAR* notas[]={
            TEXT("El vértice es la región más cercana al cabezal. El número 29° indica el ángulo del plano. Esta secuencia y la imagen estática provienen de estudios distintos."),
            TEXT("La aurícula queda entre el vértice y la mitral. Usala como referencia superior al comparar las dos imágenes."),
            v.Par==0?TEXT("En A, el trazo claro se inclina hacia abajo. Fijate en la zona oscura debajo de él. Pulsá B para buscar cómo cambia su forma."):TEXT("En B los ecos de las valvas quedan más próximos. La zona oscura del ventrículo se ve más estrecha en este plano."),
            TEXT("La zona oscura es la cavidad. Compará el espacio entre los bordes en los dos cuadros. Su área visible depende del corte y del momento del latido.")};
        const TCHAR* txt=v.SalidaVI>=0.?TEXT("La izquierda muestra la salida aórtica del modelo. El registro de la derecha sigue siendo de cuatro cámaras. Elegí A o B para recuperar la vista de la mitral."):corte?cortes[v.Parte]:par?notas[v.Parte]:TEXT("Mirá los trazos claros en el recuadro y la cavidad oscura debajo. Elegí A y B para detener dos instantes. El recuadro orienta la mirada sin seguir el borde de la válvula.");
        p.Parrafo(x,z,w,txt,13.75,papel,4);
        p.Txt(x,abajo-27.,video?TEXT("ETE tras drenaje pericárdico    ·    104 latidos/min en pantalla    ·    25 cuadros/s"):TEXT("Marcas añadidas al recorte. El modelo y el estudio comparten referencias anatómicas."),11.15,gris,false,w);
    }

    p.Caja(0.,abajo,An,Al-abajo,tinta);p.Caja(0.,abajo,An,1.,surco);
    if(video){
        const auto m=AstraInjerto::DatosETE(v.Atlas);
        const bool entrada=m.QMitral>1.e-4,salida=m.QAorta>1.e-4;
        const double paso=(PW-76.)/4.;
        const double y1=abajo+8.;
        Dato(p,20.,y1,paso,TEXT("Aurícula izquierda"),Num(m.PAuricula)+TEXT(" mmHg"),agua,14.4);
        Dato(p,20.+paso,y1,paso,TEXT("Ventrículo izq."),Num(m.PVentriculo)+TEXT(" mmHg"),agua,14.4);
        Dato(p,20.+paso*2.,y1,paso,TEXT("Volumen del VI"),Num(m.Volumen)+TEXT(" mL"),papel,14.4);
        Dato(p,20.+paso*3.,y1,paso+39.,TEXT("Flujo del modelo"),entrada?TEXT("Hacia el ventrículo"):salida?TEXT("Hacia la aorta"):TEXT("Ambas cerradas"),ambar,14.);
        p.Txt(20.,abajo+59.,TEXT("Modelo   ")+Num(v.Atlas,3)+TEXT(" s / 0,800 s"),11.5,agua,true,218.);
        Barra(p,247.,abajo+68.,PW-275.,TEXT("op.var.eco.atlas"),v.Atlas/.8,agua);
        const FString estado=entrada?TEXT("La presión auricular supera a la ventricular y la sangre entra por la mitral."):salida?TEXT("La mitral está cerrada y la sangre sale hacia la aorta."):TEXT("El volumen cambia muy poco mientras ambas válvulas están cerradas.");
        p.Parrafo(x,abajo+12.,w,estado,13.1,papel,2);
        p.Parrafo(x,abajo+56.,w,par?TEXT("A y B emparejan formas a modo de ejemplo. Las presiones y los volúmenes pertenecen al modelo."):TEXT("Los relojes son independientes. Arrastrá una barra y la otra conservará su instante."),12.15,ambar,2);
    }else{
        p.Txt(23.,abajo+13.,corte?TEXT("PLANO DEL HAZ EN EL CORAZÓN"):TEXT("POSICIÓN EN EL MODELO"),11.9,agua,true,PW-47.);
        const FString donde=v.Encuadre>=0.?TEXT("Perfil anatómico"):corte?(v.Recorrido<.44?TEXT("Junto al esófago"):TEXT("Corte del corazón")):(v.Recorrido<.26?TEXT("Boca y faringe"):v.Recorrido<.55?TEXT("Esófago"):v.Recorrido<.875?TEXT("Tras la tráquea"):TEXT("Junto a la aurícula"));
        p.Txt(23.,abajo+46.,donde,14.4,papel,true,205.);
        Barra(p,240.,abajo+57.,PW-268.,TEXT("op.var.eco.via"),v.Recorrido);
        p.Parrafo(x,abajo+18.,w,corte?TEXT("La imagen plana muestra ecos, no una fotografía de la superficie. El orden de las estructuras permite orientarse al pasar de una vista a la otra."):TEXT("El modelo permite estudiar posición y vecindad. El personal especializado valora la seguridad y consigue una ventana de imagen adecuada."),13.5,ambar,3);
    }
    const double paso=(PW-66.)/3.;
    p.Boton(22.,pie,paso,39.,v.Pausa?TEXT("Reproducir    Espacio"):TEXT("Pausa    Espacio"),TEXT("op.estudio.pausa"),true,12.);
    p.Boton(32.+paso,pie,paso,39.,Eco.Restante>0.?TEXT("Volviendo al inicio"):TEXT("Rebobinar    R"),TEXT("op.estudio.volver"),false,12.,ambar);
    p.Boton(42.+paso*2.,pie,paso,39.,TEXT("Conexiones    F5"),TEXT("op.estudio.red"),false,12.,azul);
    if(video){
        const double sz=(w-24.)/4.;
        p.Boton(x,pie,sz,39.,TEXT("Instante A"),TEXT("op.eco.a"),v.Par==0,12.5);
        p.Boton(x+sz+8.,pie,sz,39.,TEXT("Instante B"),TEXT("op.eco.b"),v.Par==1,12.5);
        p.Boton(x+sz*2.+16.,pie,sz,39.,v.Detalle?TEXT("Vista completa  D"):TEXT("Detalle   D"),TEXT("op.estudio.detalle"),v.Detalle,11.85);
        p.Boton(x+sz*3.+24.,pie,sz,39.,Eco.Velocidad==1.?TEXT("Velocidad  1×"):TEXT("Velocidad  ¼×"),TEXT("op.eco.ritmo"),false,11.85);
    }else{
        const double sz=(w-18.)/3.;
        p.Boton(x,pie,sz,39.,TEXT("‹    Anterior"),TEXT("op.estudio.anterior"),false,12.);
        if(corte)p.Boton(x+sz+9.,pie,sz,39.,v.Detalle?TEXT("Vista completa   D"):TEXT("Detalle   D"),TEXT("op.estudio.detalle"),v.Detalle,12.);
        else p.Boton(x+sz+9.,pie,sz,39.,TEXT("Inicio del trayecto"),TEXT("op.eco.0"),false,12.);
        p.Boton(x+sz*2.+18.,pie,sz,39.,corte?TEXT("Ver latido   ›"):TEXT("Ver el corte   ›"),TEXT("op.estudio.siguiente"),true,12.3);
    }
}


#include "AstraGuiaEco.inl"
