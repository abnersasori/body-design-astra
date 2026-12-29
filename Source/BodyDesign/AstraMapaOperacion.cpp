#include "AstraOperacion.h"
#include "AstraPantalla.h"
#include "AstraDibujo.h"
#include "Brushes/SlateRoundedBoxBrush.h"

// La posición de estudio sigue en Actual. GrupoMapa cambia sólo la página.
// El puntero ilumina una conexión y actualiza la ficha sin alterar el reloj.
namespace AstraMapaOperacion
{
using Pintor=FAstraPintor;
using Paso=FAstraPasoBypass;
using V=FVector2D;
constexpr uint32 Mar=0x74DECA,Sal=0xEEF6F7,Azul=0xA3C9FA,Ambar=0xF6C182;
constexpr uint32 Base=0x09131E,Panel=0x101F2D,Papel=0x172D40,Borde=0x2B4456;
constexpr uint32 Suave=0xB4C8D5,Gris=0x92ABBE,Verde=0x214B4E;

struct Rect
{
    double X,Y,W,H;
    double Der()const{return X+W;}
    double Fin()const{return Y+H;}
    double Medio()const{return X+W*.5;}
    double Nivel()const{return Y+H*.5;}
    bool Dentro(const V& v)const{return v.X>=X&&v.X<Der()&&v.Y>=Y&&v.Y<Fin();}
    Rect Interior(double d)const{return {X+d,Y+d,W-2.*d,H-2.*d};}
};

static void Caja(Pintor& p,Rect r,uint32 tono,double radio,float alfa=1.f)
{
    if(r.W<=0.||r.H<=0.)return;
    const FSlateRoundedBoxBrush brocha(FLinearColor::White,float(radio*p.S));
    FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(r.X,r.Y,r.W,r.H),&brocha,
                               ESlateDrawEffect::None,AstraColor(tono,alfa));
}
static void Marco(Pintor& p,Rect r,uint32 fondo,uint32 borde,double radio,double grosor=1.)
{
    Caja(p,r,borde,radio);
    Caja(p,r.Interior(grosor),fondo,radio-grosor);
}
static void Pulsa(Pintor& p,Rect r,const FString& codigo)
{
    p.Hit(r.X,r.Y,r.W,r.H,codigo);
}
static void Centro(Pintor& p,Rect r,const FString& texto,double t,uint32 color,bool negrita=true,int32 alinear=1)
{
    p.Txt(r.X,r.Nivel()-.82*t,texto,t,color,negrita,r.W,alinear);
}

static void Linea(Pintor& p,const TArray<V>& puntos,uint32 tono,double ancho,float alfa=1.f)
{
    TArray<V> lienzo;
    lienzo.Reserve(puntos.Num());
    for(const V& punto:puntos)lienzo.Add(punto*p.S);
    FSlateDrawElement::MakeLines(p.L,++p.Z,p.G.ToPaintGeometry(),lienzo,
                               ESlateDrawEffect::None,AstraColor(tono,alfa),true,float(ancho*p.S));
}
static void Disco(Pintor& p,V v,double r,uint32 tono)
{
    Caja(p,{v.X-r,v.Y-r,2.*r,2.*r},tono,r);
}
static void Puerto(Pintor& p,V v,uint32 tono)
{
    Disco(p,v,5.7,Base);
    Disco(p,v,4.4,tono);
    Disco(p,v,2.2,Panel);
}
static void Flecha(Pintor& p,V punta,V dir,uint32 color,double largo=5.4)
{
    const V normal(-dir.Y,dir.X);
    const V atras=punta-dir*largo;
    Linea(p,{atras+normal*(.68*largo),punta,atras-normal*(.68*largo)},color,2.);
}
static FString Numero(int32 n){return FString::Printf(TEXT("%02d"),n);}
static FString AbrirPaso(const Paso& q){return FString(TEXT("op.ir."))+q.Id;}
static FString Pagina(int32 n){return FString::Printf(TEXT("op.grupo.%d"),n);}

enum class EClase : uint8 {Principal,Opcional,Referencia};
struct FNodo
{
    Rect R;
    int32 Id;
    EClase Clase;
    bool Entra=false,Sale=false,Recibe=false;
};
struct FEnlace
{
    int32 Desde,Hasta;
    bool Vertical,PorArriba;
    double Separacion;
};
struct FGrafo
{
    TArray<FNodo> Nodos;
    TArray<FEnlace> Enlaces;
    int32 Agregar(int32 id,Rect r,EClase tipo)
    {
        return Nodos.Add(FNodo{r,id,tipo});
    }
    void Unir(int32 a,int32 b,bool vertical=false,double separacion=0.,bool rodear=false)
    {
        if(!Nodos.IsValidIndex(a)||!Nodos.IsValidIndex(b))return;
        if(vertical)Nodos[a].Sale=true;
        if(vertical||rodear)Nodos[b].Entra=true;
        else Nodos[b].Recibe=true;
        Enlaces.Add(FEnlace{a,b,vertical,rodear,separacion});
    }
    int32 NodoPrincipal(int32 id)const
    {
        return Nodos.IndexOfByPredicate([&](const FNodo& q){return q.Id==id&&q.Clase==EClase::Principal;});
    }
};

static void Curva(TArray<V>& trazo,V a,V b,V c,V d)
{
    if(trazo.IsEmpty())trazo.Add(a);
    for(int32 j=1;j<=24;++j){
        const double t=j/24.,u=1.-t;
        trazo.Add(a*(u*u*u)+b*(3.*t*u*u)+c*(3.*t*t*u)+d*(t*t*t));
    }
}
static void Cable(Pintor& p,const FGrafo& g,const FEnlace& e,int32 foco,double techo)
{
    const auto& a=g.Nodos[e.Desde];
    const auto& b=g.Nodos[e.Hasta];
    const bool activo=a.Id==foco||b.Id==foco;
    const bool rama=b.Clase==EClase::Opcional;
    const bool ref=b.Clase==EClase::Referencia;
    const uint32 tono=rama?(activo?Ambar:0x9F8059):ref?(activo?Azul:0x547592):(activo?Mar:0x54998F);
    const V ini=e.Vertical?V(a.R.Medio(),a.R.Fin()):V(a.R.Der(),a.R.Nivel()+e.Separacion);
    const V fin=(e.Vertical||e.PorArriba)?V(b.R.Medio(),b.R.Y):V(b.R.X,b.R.Nivel());
    const V dir=(e.Vertical||e.PorArriba)?V(0.,1.):V(1.,0.);
    TArray<V> puntos;
    if(e.Vertical)puntos={ini,fin};
    else if(e.PorArriba){
        // Segundo ramal de vigilancia. El cable pasa por un corredor libre
        // sobre la primera columna, sin atravesar sus títulos ni sus puertos.
        const V c(ini.X+59.,techo);
        Curva(puntos,ini,ini+V(45.,0.),c-V(45.,0.),c);
        const V q(fin.X-22.,techo);
        puntos.Add(q);
        Curva(puntos,q,q+V(16.,0.),V(fin.X,techo+8.),fin);
    }else{
        const V c((fin.X-ini.X)*.56,0.);
        Curva(puntos,ini,ini+c,fin-c,fin);
    }
    if(activo)Linea(p,puntos,tono,6.3,.12f);
    Linea(p,puntos,tono,activo?2.55:1.72);
    Flecha(p,fin-dir*7.8,dir,tono);
}

static void FichaNodo(Pintor& p,const FNodo& nodo,const Paso& q,int32 actual,int32 foco,int32 padre)
{
    const Rect& r=nodo.R;
    const bool opcion=nodo.Clase==EClase::Opcional,ref=nodo.Clase==EClase::Referencia;
    const bool actualAqui=nodo.Id==actual&&!ref;
    const bool ilumina=nodo.Id==foco;
    const bool raiz=nodo.Id==padre&&!ref;
    const bool encima=r.Dentro(p.Cursor);
    const uint32 tinta=opcion?Ambar:ref?Azul:Mar;
    const uint32 linea=actualAqui?Mar:ilumina?tinta:raiz?Ambar:opcion?0x5A493B:ref?0x354D65:0x355266;
    const uint32 fondo=actualAqui?Verde:ilumina?(opcion?0x423731:0x214154):
                       opcion?0x25282C:ref?0x142536:Papel;
    if(actualAqui||encima)Caja(p,r.Interior(-3.),actualAqui?Mar:tinta,13.,.115f);
    Marco(p,r,fondo,linea,10.,actualAqui?2.:ilumina?1.5:1.);
    if(ref){
        const bool amplio=r.H>88.;
        const double h=amplio?14.:12.3;
        const bool dos=p.Mide(q.Instrumento,h,false)>r.W-43.;
        const double interlinea=FMath::Max(h*1.77,p.Letra->Measure(FString(TEXT("Ágj")),p.Fuente(h,false)).Y/p.S+1.);
        p.Parrafo(r.X+20.,r.Nivel()-interlinea*(dos?1.:.5),r.W-40.,q.Instrumento,h,
                  ilumina?Sal:Suave,2,false,false);
    }else if(!opcion){
        const double w=41.;
        const Rect n={r.X+15.,r.Nivel()-17.,w,34.};
        Caja(p,n,actualAqui?Mar:ilumina?0x285555:0x203D4F,7.);
        Centro(p,n,Numero(q.Orden+1),12.5,actualAqui?Base:Mar);
        const double x=n.Der()+13.,an=r.Der()-x-18.;
        const bool conPregunta=r.H>=114.;
        const bool dos=p.Mide(q.Nombre,13.1,true)>an-3.;
        const double y=conPregunta?r.Y+19.:r.Nivel()-(dos?21.7:10.7);
        p.Parrafo(x,y,an,q.Nombre,13.1,Sal,2,false,true);
        if(conPregunta)p.Parrafo(x,y+(dos?50.:30.),an,q.Pregunta,11.5,Suave,3);
    }else{
        const bool estrecho=r.W<280.;
        const double x=r.X+15.;
        if(estrecho){
            const FString posicion=FString::Printf(TEXT("%d / %d"),q.Local+1,q.Total);
            p.Txt(x,r.Nivel()-21.,posicion,10.5,Ambar,true,r.W-30.);
            p.Txt(x,r.Nivel()-2.,q.Rama,11.8,Sal,true,r.W-30.);
        }else{
            const double y=r.Nivel()-(r.H>106.?40.:21.5);
            p.Txt(x,y,q.Rama,11.4,Ambar,true,r.W-30.);
            p.Txt(x,y+20.,q.Nombre,12.35,Sal,true,r.W-30.);
            if(r.H>106.)p.Parrafo(x,y+49.,r.W-30.,q.Pregunta,11.25,Suave,2);
        }
    }
    if(actualAqui)Disco(p,V(r.Der()-11.,r.Y+11.),3.2,Mar);
    if(nodo.Entra)Puerto(p,V(r.Medio(),r.Y),tinta);
    if(nodo.Sale)Puerto(p,V(r.Medio(),r.Fin()),tinta);
    if(nodo.Recibe)Puerto(p,V(r.X,r.Nivel()),tinta);
    Pulsa(p,r,AbrirPaso(q));
}

// La fila activa nunca se deduce de una supuesta historia de navegación.
// El grupo y los segmentos representan orden de lectura, no etapas completadas.
static void Cabecera(Pintor& p,Rect marco,const FAstraOperacion& op,int32 origen)
{
    const bool inicio=origen<=0;
    const double x=marco.X,y=marco.Y;
    // Marca de tres terminales, igual que la bifurcación de la ruta.
    const V a(x+6.,y+30.),b(x+41.,y+16.),c(x+41.,y+44.);
    TArray<V> linea;
    Curva(linea,a,a+V(16.,0.),b-V(16.,0.),b);Linea(p,linea,Mar,2.3);
    linea.Reset();Curva(linea,a,a+V(16.,0.),c-V(16.,0.),c);Linea(p,linea,Ambar,2.3);
    Puerto(p,a,Mar);Puerto(p,b,Mar);Puerto(p,c,Ambar);
    p.Txt(x+64.,y+1.,TEXT("Mapa del bypass coronario"),20.3,Sal,true,397.);
    const FString cantidad=FString::Printf(TEXT("%d etapas"),op.Principal.Num());
    p.Txt(x+65.,y+36.,cantidad,11.8,Gris);
    const double marca=x+65.+p.Mide(cantidad,11.8)+18.;
    p.Linea2(marca-5.,y+50.,marca+4.,y+41.,Ambar,1.7);
    Disco(p,V(marca+4.,y+41.),3.3,Ambar);
    p.Txt(marca+16.,y+36.,FString::Printf(TEXT("%d desvíos opcionales"),op.Ramas.Num()),11.8,Suave);
    const double cerrar=marco.Der()-148.;
    p.Boton(cerrar,y+9.,148.,42.,TEXT("Cerrar mapa"),TEXT("op.cerrar"),true,12.3);
    p.Boton(cerrar-124.,y+9.,114.,42.,TEXT("Buscar"),TEXT("op.buscar"),false,12.2);
    if(inicio){
        Centro(p,{x+470.,y+2.,cerrar-620.-x,56.},TEXT("Elegí un grupo para ver sus etapas."),13.,Suave,false);
        return;
    }
    const Paso& n=op.N();
    p.Boton(cerrar-326.,y+9.,192.,42.,TEXT("Fisiología del paso actual"),TEXT("op.fisio"),false,11.6,Azul);
    const Rect estado={x+469.,y+1.,cerrar-345.-x-469.,59.};
    const bool encima=estado.Dentro(p.Cursor);
    if(encima)Caja(p,estado,Verde,9.,.68f);
    p.Linea2(estado.X,estado.Y+7.,estado.X,estado.Fin()-7.,Borde,1.4);
    Disco(p,V(estado.X+23.,estado.Y+17.),4.2,Mar);
    const FString donde=n.Principal()?TEXT("ETAPA ACTUAL  ·  ")+Numero(origen):
                        TEXT("DESVÍO ACTUAL  ·  DESDE ")+Numero(origen);
    p.Txt(estado.X+37.,estado.Y+8.,donde,10.6,Mar,true,estado.W-60.);
    p.Txt(estado.X+19.,estado.Y+27.,n.Nombre,13.75,Sal,true,estado.W-32.);
    Pulsa(p,estado,Pagina(n.Seccion));
}

static void Pestanas(Pintor& p,Rect r,const FAstraOperacion& op,int32 seleccion,int32 origen)
{
    const double paso=22.,an=(r.W-5.*paso)/6.;
    for(int32 grupo=0;grupo<6;++grupo){
        const Rect f={r.X+grupo*(an+paso),r.Y,an,r.H};
        const bool existe=grupo==seleccion;
        const bool encima=f.Dentro(p.Cursor);
        int32 primero=0,ultimo=0;
        for(int32 j:op.Principal){
            if(op.Pasos[j].Seccion!=grupo)continue;
            if(!primero)primero=j;
            ultimo=j;
        }
        if(!primero)continue;
        const int32 total=ultimo-primero+1;
        const bool actual=origen>=primero&&origen<=ultimo;
        const uint32 color=existe?Mar:encima?Sal:Borde;
        Marco(p,f,existe?0x173B40:encima?0x213848:Panel,color,10.,existe?1.7:1.);
        p.Txt(f.X+15.,f.Y+11.,op.Pasos[primero].Grupo,13.1,existe?Mar:Sal,true,f.W-90.);
        p.Txt(f.Der()-78.,f.Y+14.,Numero(primero)+TEXT(" – ")+Numero(ultimo),10.65,actual?Mar:Suave,true,62.,2);
        const double d=5.,w=(f.W-32.-d*(total-1))/total;
        for(int32 j=0;j<total;++j){
            const double x=f.X+16.+j*(w+d);
            const bool presente=primero+j==origen;
            Caja(p,{x,f.Fin()-18.,w,4.4},presente?Mar:existe?0x488580:0x395364,2.);
            if(!op.Pasos[primero+j].Ramas.IsEmpty()){
                const V a(x+w*.5,f.Fin()-15.8),b=a+V(8.4,-8.4);
                Linea(p,{a,b},Ambar,1.75);
                Disco(p,b,3.25,Ambar);
            }
            if(presente){
                Disco(p,V(x+w*.5,f.Fin()-15.8),5.3,Mar);
                Disco(p,V(x+w*.5,f.Fin()-15.8),2.1,Base);
            }
        }
        Pulsa(p,f,Pagina(grupo));
        if(grupo<5)Flecha(p,V(f.Der()+14.,f.Nivel()),V(1.,0.),0x698698,5.8);
    }
}

static void Inspector(Pintor& p,Rect r,const Paso& q,int32 numero,int32 actual)
{
    const bool propia=actual==q.Orden+1;
    const uint32 tema=q.Principal()?Mar:Ambar;
    Marco(p,r,Panel,Borde,14.);
    const double x=r.X+24.,an=r.W-48.;
    const FString id=q.Principal()?TEXT("ETAPA  ")+Numero(numero):
           FString::Printf(TEXT("DESVÍO DE %02d  ·  %d / %d"),numero,q.Local+1,q.Total);
    p.Txt(x,r.Y+21.,id,10.9,tema,true,an-156.);
    p.Txt(x+an-151.,r.Y+21.,propia?TEXT("EN CURSO"):TEXT("VISTA PREVIA"),10.4,propia?Mar:Gris,true,151.,2);
    double y=p.Parrafo(x,r.Y+50.,an,q.Nombre,17.7,Sal,2,false,true);
    y=p.Parrafo(x,y+7.,an,q.Pregunta,12.8,Suave,3)+18.;
    p.Caja(x,y,an,1.,Borde);
    y+=19.;
    const double eje=x+5.5,tx=x+23.,w=an-23.;
    const double t=12.25;
    const auto dato=[&](const TCHAR* nombre,const FString& texto,uint32 tono,int32 maximo,bool conectar){
        const double centro=y+8.;
        p.Txt(tx,y,nombre,10.5,tono,true,w);
        y=p.Parrafo(tx,y+21.,w,texto,t,Sal,maximo)+16.;
        if(conectar){
            p.Linea2(eje,centro+6.,eje,y+1.,0x3F6773,1.75);
            Flecha(p,V(eje,y-2.),V(0.,1.),0x639494,4.4);
        }
        Puerto(p,V(eje,centro),tono);
    };
    dato(TEXT("ENTRADA"),q.Entrada,Mar,3,true);
    dato(TEXT("INSTRUMENTO O REFERENCIA"),q.Instrumento,Azul,3,true);
    dato(TEXT("RESULTADO"),q.Resultado,Mar,6,false);
    if(!q.Limite.IsEmpty()){
        const double resto=r.Fin()-y-17.;
        const int32 lineas=FMath::Clamp(FMath::FloorToInt((resto-26.)/20.4),2,6);
        p.Caja(x,y+2.,an,1.,Borde);
        p.Txt(x,y+14.,TEXT("ALCANCE"),10.5,Ambar,true);
        p.Parrafo(x,y+35.,an,q.Limite,11.35,Suave,lineas);
    }
}

static void Salto(Pintor& p,Rect r,const Paso& q,bool atras)
{
    const bool encima=r.Dentro(p.Cursor);
    Marco(p,r,encima?Verde:Papel,encima?Mar:Borde,8.);
    const V punta=V(atras?r.X+15.:r.Der()-15.,r.Nivel());
    const V sentido=V(atras?-1.:1.,0.);
    Flecha(p,punta,sentido,Mar,5.6);
    Linea(p,{punta,punta-sentido*14.},Mar,1.8);
    const double tx=r.X+(atras?43.:14.);
    const double w=r.W-57.;
    const FString texto=(atras?FString(TEXT("GRUPO ANTERIOR")):FString(TEXT("GRUPO SIGUIENTE")))+TEXT("  ·  ")+Numero(q.Orden+1);
    p.Txt(tx,r.Y+7.,texto,9.9,Mar,true,w,atras?0:2);
    p.Txt(tx,r.Y+25.,q.Nombre,11.8,Sal,true,w,atras?0:2);
    Pulsa(p,r,AbrirPaso(q));
}

// Todos los nodos de un grupo caben en el alto de seis filas. Los desvíos
// con varios pasos se enlazan con Despues dentro de su propia secuencia.
static Rect Fila(Rect carril,int32 j,int32 total,double alto)
{
    const double distancia=total>1?FMath::Min((carril.H-alto)/(total-1),total==2?237.:152.):0.;
    return {carril.X,carril.Nivel()+distancia*(j-(total-1)*.5)-alto*.5,carril.W,alto};
}
static TArray<int32> Recorrido(const FAstraOperacion& op,int32 id)
{
    TArray<int32> lista;
    while(id>0&&op.Pasos.IsValidIndex(id)&&!lista.Contains(id)){
        const Paso& q=op.Pasos[id];
        if(q.Principal())break;
        lista.Add(id);
        if(q.Despues.IsEmpty())break;
        id=op.PorID.FindRef(q.Despues);
    }
    return lista;
}

static void ConstruirPanel(Pintor& p,const FAstraOperacion& op,int32 grupo,Rect zona,
                           int32& foco,int32 principalActual)
{
    TArray<int32> principales,desvios;
    for(int32 id:op.Principal)if(op.Pasos[id].Seccion==grupo)principales.Add(id);
    for(int32 id:op.Ramas)if(op.Pasos[id].Seccion==grupo)desvios.Add(id);
    if(principales.IsEmpty())return;

    Marco(p,zona,0x0D1B28,Borde,14.);
    const Rect papel={zona.X+26.,zona.Y+74.,zona.W-52.,zona.H-172.};
    const bool paralelos=desvios.Num()==2&&op.Pasos[desvios[0]].Padre==op.Pasos[desvios[1]].Padre;
    const bool abanico=desvios.Num()>2;
    const bool fichas=desvios.IsEmpty();
    const double an=papel.W*(paralelos?.335:abanico?.360:.434);
    const double hueco=papel.W*(paralelos?.115:abanico?.124:fichas?.112:.150);
    const Rect ruta={papel.X,papel.Y,an,papel.H};
    const Rect margen={ruta.Der()+hueco,papel.Y,papel.W-an-hueco,papel.H};
    const double y=zona.Y+23.;
    Disco(p,V(ruta.X+4.,y+8.),4.3,Mar);
    p.Txt(ruta.X+18.,y,TEXT("RECORRIDO PRINCIPAL"),10.8,Mar,true,ruta.W-20.);
    Disco(p,V(margen.X+4.,y+8.),4.3,fichas?Azul:Ambar);
    const FString detalle=fichas?FString(TEXT("INSTRUMENTOS Y REFERENCIAS")):
                         FString::Printf(TEXT("DESVÍOS OPCIONALES  ·  %d"),desvios.Num());
    p.Txt(margen.X+18.,y,detalle,10.8,fichas?Azul:Ambar,true,margen.W-20.);

    // Cuadrícula discreta en el espacio de trabajo. Los conectores se dibujan
    // antes que los nodos para que no pasen por encima de sus textos.
    for(double x=papel.X+10.;x<papel.Der();x+=33.)
        p.Linea2(x,papel.Y-17.,x,papel.Fin()+12.,0x20384B,.82,.35f);
    for(double v=papel.Y-17.;v<papel.Fin()+12.;v+=33.)
        p.Linea2(papel.X-8.,v,papel.Der()+8.,v,0x20384B,.82,.35f);

    FGrafo grafo;
    grafo.Nodos.Reserve(14);grafo.Enlaces.Reserve(14);
    const int32 cantidad=principales.Num();
    const double alto=cantidad==2?144.:cantidad==3?86.:cantidad==4?76.:cantidad==5?69.:60.;
    int32 previo=INDEX_NONE;
    for(int32 j=0;j<cantidad;++j){
        const int32 id=principales[j];
        const int32 a=grafo.Agregar(id,Fila(ruta,j,cantidad,alto),EClase::Principal);
        grafo.Unir(previo,a,true);
        previo=a;
        if(fichas){
            const int32 b=grafo.Agregar(id,Fila(margen,j,cantidad,alto),EClase::Referencia);
            grafo.Unir(a,b);
        }
    }

    for(int32 j=0;j<desvios.Num();++j){
        const int32 raiz=desvios[j];
        const int32 origen=op.PorID.FindRef(op.Pasos[raiz].Padre);
        const int32 inicio=grafo.NodoPrincipal(origen);
        if(inicio==INDEX_NONE)continue;
        const TArray<int32> recorrido=Recorrido(op,raiz);
        const int32 m=recorrido.Num();
        if(m==0)continue;
        int32 anterior=inicio;
        if(paralelos){
            const double w=(margen.W-25.)*.5;
            const Rect banda={margen.X+j*(w+25.),margen.Y+9.,w,margen.H-9.};
            for(int32 k=0;k<m;++k){
                const int32 b=grafo.Agregar(recorrido[k],Fila(banda,k,m,60.),EClase::Opcional);
                grafo.Unir(anterior,b,k>0,k==0?(j? -8.:8.):0.,j>0&&k==0);
                anterior=b;
            }
        }else{
            Rect r=Fila(margen,j,desvios.Num(),60.);
            if(!abanico){
                // En Examinar, cada desvío corresponde a una observación distinta.
                const double nivel=grafo.Nodos[inicio].R.Nivel();
                r.H=128.;r.Y=FMath::Clamp(nivel-r.H*.83,margen.Y,margen.Fin()-r.H);
            }
            const double w=(r.W-(m-1)*36.)/m;
            const auto& hijos=op.Pasos[origen].Ramas;
            const int32 pos=hijos.IndexOfByKey(op.Pasos[raiz].Id);
            const double toma=pos<0?0.:(pos-.5*(hijos.Num()-1))*12.5;
            for(int32 k=0;k<m;++k){
                const Rect nodo={r.X+(w+36.)*k,r.Y,w,r.H};
                const int32 b=grafo.Agregar(recorrido[k],nodo,EClase::Opcional);
                grafo.Unir(anterior,b,false,k==0?toma:0.);
                anterior=b;
            }
        }
    }

    // El cursor sólo modifica la vista previa. El doble borde y el punto de
    // color menta permanecen en el nodo que está abierto en la operación.
    foco=principalActual>0&&op.Pasos[principalActual].Seccion==grupo?op.Actual:principales[0];
    for(const FNodo& n:grafo.Nodos)if(n.R.Dentro(p.Cursor)){foco=n.Id;break;}
    const int32 padre=op.PorID.FindRef(op.Pasos[foco].Padre);
    for(const FEnlace& e:grafo.Enlaces)Cable(p,grafo,e,foco,papel.Y-14.);
    for(const FNodo& n:grafo.Nodos)FichaNodo(p,n,op.Pasos[n.Id],op.Actual,foco,padre);
    for(const FEnlace& e:grafo.Enlaces)if(!e.Vertical){
        const Rect& r=grafo.Nodos[e.Desde].R;
        const uint32 color=grafo.Nodos[e.Hasta].Clase==EClase::Referencia?Azul:Ambar;
        Puerto(p,V(r.Der(),r.Nivel()+e.Separacion),color);
    }

    const double pie=zona.Fin()-71.;
    const auto& primero=op.Pasos[principales[0]];
    const auto& ultimo=op.Pasos[principales.Last()];
    const int32 antes=op.PorID.FindRef(primero.Antes);
    const int32 despues=op.PorID.FindRef(ultimo.Despues);
    const Rect izq={papel.X,pie,papel.W*.5-12.,52.},der={papel.Medio()+12.,pie,papel.W*.5-12.,52.};
    p.Caja(papel.X,pie-13.,papel.W,1.,Borde);
    if(antes>0)Salto(p,izq,op.Pasos[antes],true);
    else Centro(p,izq,TEXT("Elegí una etapa para abrirla."),12.3,Suave,false,0);
    if(despues>0)Salto(p,der,op.Pasos[despues],false);
    else Centro(p,der,TEXT("Fin del recorrido principal"),12.3,Suave,false,2);
}

static void Dibujar(Pintor& p,const FAstraOperacion& op)
{
    p.Caja(0.,0.,p.W,p.H,Base);
    if(op.Principal.IsEmpty()||!op.Pasos.IsValidIndex(op.Actual)){
        p.Boton(p.W-184.,26.,148.,42.,TEXT("Cerrar mapa"),TEXT("op.cerrar"),true,12.3);
        return;
    }
    const double ancho=FMath::Min(1850.,p.W-52.),alto=FMath::Min(1030.,p.H-42.);
    const Rect marco={(p.W-ancho)*.5,(p.H-alto)*.5,ancho,alto};
    const int32 origen=op.Portada()?0:op.N().Principal()?op.Actual:op.PorID.FindRef(op.N().Padre);
    const int32 grupo=FMath::Clamp(op.GrupoMapa>=0?op.GrupoMapa:op.N().Seccion,0,5);
    Cabecera(p,marco,op,origen);
    Pestanas(p,{marco.X,marco.Y+74.,ancho,65.},op,grupo,origen);
    const double derecha=FMath::Clamp(.315*ancho,448.,517.);
    const Rect caja={marco.X,marco.Y+157.,ancho-derecha-18.,alto-157.};
    const Rect datos={caja.Der()+18.,caja.Y,derecha,caja.H};
    int32 foco=op.Principal[0];
    ConstruirPanel(p,op,grupo,caja,foco,origen);
    const Paso& q=op.Pasos[foco];
    Inspector(p,datos,q,q.Principal()?foco:op.PorID.FindRef(q.Padre),op.Actual);
    // La acción situada bajo la ficha es estable al retirar el cursor del grafo.
    const Rect pie={datos.X+23.,datos.Fin()-71.,datos.W-46.,52.};
    if(origen>0&&!op.N().Principal()){
        const Paso& origenRama=op.Pasos[origen];
        const FString retorno=TEXT("Origen del desvío  ·  ")+Numero(origen)+TEXT("  ")+origenRama.Nombre;
        p.Boton(pie.X,pie.Y,pie.W,pie.H,retorno,AbrirPaso(origenRama),false,11.6,Ambar);
    }else if(origen>0&&op.N().Seccion!=grupo){
        p.Boton(pie.X,pie.Y,pie.W,pie.H,TEXT("Ubicar mi etapa actual"),Pagina(op.N().Seccion),false,12.2,Mar);
    }else if(op.Portada()){
        const int32 primero=op.Principal[0];
        p.Boton(pie.X,pie.Y,pie.W,pie.H,TEXT("Comenzar por la etapa 01"),AbrirPaso(op.Pasos[primero]),false,12.2,Mar);
    }else{
        p.Caja(pie.X,pie.Y-13.,pie.W,1.,Borde);
        p.Parrafo(pie.X,pie.Y+3.,pie.W,TEXT("Pasá el cursor por un nodo para leer su ficha. Elegilo para abrir esa etapa."),11.65,Suave,2);
    }
}
} // AstraMapaOperacion

void FAstraOperacion::Mapa(P& p)
{
    p.A.Areas.Reset();
    AstraMapaOperacion::Dibujar(p,*this);
}
