// Se incluye una sola vez en AstraXenium.cpp, después del lector de las
// dos imágenes originales. Los datos, las texturas y la voz son los del libro.
#pragma once
#include "AstraEstudioCorazon.h"

namespace AstraTejidoGuiado {
using namespace AstraXeniumInterno;
using P=FAstraPintor;
using EstadoX=FAstraEstadoXenium;
using V2=FVector2D;
constexpr uint32 Naranja=0xFFB45D,GrisFondo=0x06111A,Luz=0x1E3947;

struct Marco {
    double X,Y,W,H;
    bool ContienePunto(V2 a,double margen=0.)const{
        return a.X>=X+margen&&a.X<=X+W-margen&&a.Y>=Y+margen&&a.Y<=Y+H-margen;
    }
};
struct Vista {
    Marco Recorte;
    FPlano Plano;
    double Aumento;
};
struct Objetivo {
    double X,Y,Z;
};
static double Suave(double minV,double maxV,double f){
    return FMath::SmoothStep(minV,maxV,f);
}
static Objetivo Transito(Objetivo a,Objetivo b,double f){
    // La fase local se vuelve a evaluar tras cada salto. El fotograma anterior
    // no interviene y las posiciones de la voz nunca se modifican.
    const double u=Suave(0.,.76,f);
    return {FMath::Lerp(a.X,b.X,u),FMath::Lerp(a.Y,b.Y,u),a.Z*FMath::Pow(b.Z/a.Z,u)};
}
static Vista Encuadre(Marco hueco,Marco fuente,Objetivo destino){
    const double z=FMath::Max(1.,destino.Z);
    const double s0=FMath::Min(hueco.W/fuente.W,hueco.H/fuente.H);
    const double s=s0*z,an=fuente.W*s0,al=fuente.H*s0;
    const Marco rc{hueco.X+(hueco.W-an)*.5,hueco.Y+(hueco.H-al)*.5,an,al};
    const double dx=fuente.W*.5/z,dy=fuente.H*.5/z;
    const double cx=FMath::Clamp(destino.X,fuente.X+dx,fuente.X+fuente.W-dx);
    const double cy=FMath::Clamp(destino.Y,fuente.Y+dy,fuente.Y+fuente.H-dy);
    return {rc,{rc.X+an*.5-cx*s,rc.Y+al*.5-cy*s,s},z};
}
static void AbrirFoto(P& p,FImagen& foto,const Vista& v,double ancho,double alto){
    const Marco& r=v.Recorte;
    p.L.PushClip(FSlateClippingZone(p.Geo(r.X,r.Y,r.W,r.H)));
    // La imagen y todas sus anotaciones comparten el mismo origen y escala.
    foto.Ver(p,v.Plano.X,v.Plano.Y,ancho*v.Plano.Esc,alto*v.Plano.Esc);
}
static void Recta(P& p,V2 a,V2 b,uint32 tono,double ancho,float opacidad=1.f){
    if(opacidad<=.001f)return;
    const bool altoContraste=ancho>=3.;
    p.Linea2(a.X,a.Y,b.X,b.Y,GrisFondo,ancho+(altoContraste?3.9:2.8),(altoContraste?.96f:.84f)*opacidad);
    p.Linea2(a.X,a.Y,b.X,b.Y,tono,ancho,opacidad);
}
static void Esquinas(P& p,V2 centro,double ancho,double alto,uint32 tono,double alfa=1.,bool tincion=false){
    if(alfa<=.001)return;
    const double dx=ancho*.5,dy=alto*.5;
    const double d=FMath::Min(tincion?21.:16.,FMath::Min(dx,dy)*.59);
    const double trazo=tincion?3.25:2.15;
    for(double sx:{-1.,1.})for(double sy:{-1.,1.}){
        const V2 e(centro.X+sx*dx,centro.Y+sy*dy);
        Recta(p,e,{e.X-sx*d,e.Y},tono,trazo,float(alfa));
        Recta(p,e,{e.X,e.Y-sy*d},tono,trazo,float(alfa));
    }
}
static void MapaOrigen(P& p,FImagen& foto,const Vista& vista,Marco mini,Marco fuente,
                       double originalW,double originalH,uint32 color){
    const Vista todo=Encuadre(mini,fuente,{fuente.X+fuente.W*.5,fuente.Y+fuente.H*.5,1.});
    AbrirFoto(p,foto,todo,originalW,originalH);
    const auto& r=vista.Recorte;
    const V2 a=todo.Plano.AVisor(vista.Plano.AImagen({r.X,r.Y}));
    const V2 b=todo.Plano.AVisor(vista.Plano.AImagen({r.X+r.W,r.Y+r.H}));
    // El rectángulo se obtiene invirtiendo la transformación de la vista real.
    // El interior de ambas imágenes se conserva sin teñir.
    const double u=FMath::Max(a.X,todo.Recorte.X+2.);
    const double v=FMath::Max(a.Y,todo.Recorte.Y+2.);
    const double j=FMath::Min(b.X,todo.Recorte.X+todo.Recorte.W-2.);
    const double l=FMath::Min(b.Y,todo.Recorte.Y+todo.Recorte.H-2.);
    Recta(p,{u,v},{j,v},color,1.6);Recta(p,{j,v},{j,l},color,1.6);
    Recta(p,{j,l},{u,l},color,1.6);Recta(p,{u,l},{u,v},color,1.6);
    p.L.PopClip();
}
static void Pestana(P& p,bool film,double x,double y,double w,double h,const FString& titulo,
                    const FString& orden,bool activa,uint32 tono=Menta,double tam=12.){
    if(!film){
        p.Boton(x,y,w,h,titulo,orden,activa,tam);
    }else{
        p.Caja(x,y,w,h,activa?Luz:Hoja);
        p.Txt(x+5.,y+(h-tam*1.6)*.5,titulo,tam,activa?tono:Tenue,activa,w-10.,1);
    }
    if(activa)p.Caja(x,y+h-2.,w,2.,tono);
}
static void Modos(P& p,bool film,double x,double y,bool he){
    Pestana(p,film,x,y,134.,35.,TEXT("Mapa celular"),TEXT("ver.xen.mapa"),!he);
    Pestana(p,film,x+140.,y,146.,35.,TEXT("Infarto en H&E"),TEXT("ver.xen.he"),he);
}
static void Acento(P& p,double x,double y,double w,double h,uint32 color,bool fuerte){
    p.Caja(x,y,w,h,fuerte?Luz:Alta);
    p.Caja(x,y,fuerte?4.:2.,h,color,fuerte?1.f:.55f);
}
static void FichaOrigenX(P& p,EstadoX& e,const Vista& cam,double x,double y,double w){
    MapaOrigen(p,e.Dapi,cam,{x,y,156.,97.5},{0.,0.,1024.,640.},1024.,640.,Menta);
    p.Txt(x+170.,y+4.,TEXT("CAMPO DE ORIGEN"),11.65,Menta,true,w-172.);
    p.Txt(x+170.,y+34.,TEXT("217,6 × 136 µm"),14.4,Texto,true,w-172.);
    p.Txt(x+170.,y+66.,TEXT("0,2125 µm por píxel"),11.8,Tenue,false,w-172.);
}

// Un destino por frase, en píxeles locales de corazon_xenium.png. El primer
// encuadre de ARN enlaza con el último del capítulo anterior. Los valores de
// las máscaras y de la matriz de expresión se leen siempre del recurso real.
struct PasoX {
    Objetivo Mirada;
    const TCHAR* Titulo;
    const TCHAR* Nota;
};

static const PasoX Delimitar[]={
    {{512.,320.,1.},TEXT("Del volumen al corte"),TEXT("Este campo muestra una sección independiente. La imagen confocal anterior procedía de otra muestra.")},
    {{505.,312.,1.10},TEXT("Un corazón humano adulto"),TEXT("El estudio describe tejido sin enfermedad declarada. Las franjas verticales permiten orientarse al ampliar.")},
    {{505.,308.,1.17},TEXT("Procedencia del tejido"),TEXT("La fuente identifica el órgano y deja sin especificar la cavidad cardíaca.")},
    {{508.,301.,2.70},TEXT("El óvalo central"),TEXT("Las esquinas señalan un foco claro entre dos bandas. Conservá esa referencia al cambiar de capa.")},
    {{508.,301.,3.14},TEXT("¿Dónde termina la célula?"),TEXT("La luz permite distinguir el óvalo. El contorno exterior de la célula sigue siendo incierto.")},
    {{508.,301.,2.58},TEXT("Una longitud conocida"),TEXT("Usá la barra de la izquierda para comparar tamaños. Su longitud en pantalla cambia con la lupa.")},
    {{508.,301.,2.25},TEXT("De micrómetros a milímetros"),TEXT("La barra conserva su valor físico durante este cambio de aumento.")},
    {{508.,301.,3.86},TEXT("DAPI y ADN"),TEXT("El colorante fluorescente se une al ADN. Mirá el contraste entre el óvalo y el tejido vecino.")},
    {{530.,293.,2.95},TEXT("Varios focos próximos"),TEXT("Los núcleos se distinguen por la luz. El brillo por sí solo no identifica el tipo de célula.")},
    {{508.,301.,4.32},TEXT("El contorno azul"),TEXT("El trazo azul sigue la máscara del núcleo. Comparalo con la señal de DAPI que permanece debajo.")},
    {{536.,291.,3.41},TEXT("Máscaras nucleares"),TEXT("El programa localizó los núcleos usando varias profundidades. Aquí solo vemos su proyección.")},
    {{510.,316.,1.76},TEXT("Los contornos en el plano"),TEXT("Las máscaras están registradas sobre el mismo campo. Las dimensiones de esta imagen son las del corte.")},
    {{495.,302.,2.51},TEXT("Una región estimada"),TEXT("La línea verde representa el territorio que el programa asigna alrededor de este núcleo.")},
    {{496.,269.,2.80},TEXT("Un límite de expansión"),TEXT("La versión 1.9 permite expandir la máscara hasta 15 µm. La distancia al borde depende de los núcleos vecinos.")},
    {{542.,286.,3.78},TEXT("Cuando hay un vecino"),TEXT("Entre estos núcleos, dos territorios se encuentran antes de agotar la distancia de expansión.")},
    {{493.,304.,1.70},TEXT("La banda continúa"),TEXT("Seguí la franja vertical a ambos lados del contorno verde. El borde calculado no identifica una membrana.")},
    {{495.,302.,2.53},TEXT("De la forma a la asignación"),TEXT("El contorno verde servirá para asignar señales. Las áreas proceden de las máscaras del estudio.")}
};
static const PasoX Transcritos[]={
    {{495.,302.,2.53},TEXT("El territorio A"),TEXT("El borde dorado destaca la misma región. Los núcleos conservan el contorno azul.")},
    {{501.,301.,4.06},TEXT("A ambos lados del azul"),TEXT("Las dos marcas señalan posiciones reales en el plano. Una queda dentro del perfil nuclear y otra fuera.")},
    {{482.,298.,5.02},TEXT("Una detección de ARN"),TEXT("El recuadro destaca una posición publicada para el gen elegido. Las demás detecciones permanecen visibles.")},
    {{491.,295.,4.42},TEXT("De la señal a la posición"),TEXT("El instrumento decodifica señales fluorescentes. El mapa conserva la posición resultante.")},
    {{508.,301.,3.85},TEXT("El color del visor"),TEXT("Los puntos naranjas señalan detecciones. El fondo en escala de grises conserva la imagen de DAPI.")},
    {{496.,304.,3.10},TEXT("Un mensaje en el tejido"),TEXT("El ARN mensajero lleva información para fabricar una proteína. La cantidad de proteína queda sin medir.")},
    {{492.,302.,2.68},TEXT("El gen DES"),TEXT("El gen elegido codifica la desmina. La capa naranja muestra detecciones de su ARN en este corte.")},
    {{490.,312.,2.29},TEXT("La función de la desmina"),TEXT("La desmina ayuda a alinear las miofibrillas. Este ensayo localiza el ARN y deja sin medir la fuerza muscular.")},
    {{507.,318.,1.35},TEXT("Dos formas de contar"),TEXT("En la imagen se localizan puntos. En la tabla se cuentan señales asignadas que superan un filtro de calidad.")},
    {{512.,320.,1.},TEXT("Todo el campo"),TEXT("El contador inferior incluye todas las posiciones de DES en este recorte, incluso las de baja calidad.")},
    {{495.,302.,2.48},TEXT("Lectura del territorio A"),TEXT("La tabla incluye las señales asignadas a la máscara de A que pasan el filtro de calidad.")},
    {{495.,302.,2.69},TEXT("El filtro de la matriz"),TEXT("La matriz acepta señales con calidad de al menos 20. La capa de puntos carece de esa información individual.")},
    {{485.,312.,2.38},TEXT("Contar sobre la imagen"),TEXT("La posición de un punto no basta para saber si pasó el filtro ni para reconstruir la tabla.")},
    {{495.,302.,2.79},TEXT("DES en A"),TEXT("La primera fila toma la cifra del gen DES en la matriz de este territorio.")},
    {{496.,302.,2.44},TEXT("Todos los genes de A"),TEXT("El total suma los genes con señal aceptada en A. El mapa de puntos sigue mostrando solo DES.")},
    {{524.,302.,2.51},TEXT("Dos territorios"),TEXT("El segundo contorno pertenece a B. Compará los totales de todos los genes asignados.")},
    {{521.,302.,2.33},TEXT("¿Cuál es más denso?"),TEXT("Los territorios tienen tamaños distintos. Compará primero las superficies de las dos máscaras.")},
    {{523.,302.,2.62},TEXT("Una superficie común"),TEXT("Dividí cada total por el área de su territorio y multiplicá por 100. Usá las áreas originales de la matriz.")},
    {{524.,302.,2.48},TEXT("Detecciones por 100 µm²"),TEXT("B tiene menos detecciones en total y más detecciones por unidad de superficie.")},
    {{535.,300.,2.77},TEXT("El tamaño cambia el orden"),TEXT("La superficie mucho menor de B explica por qué se invierte el orden al normalizar.")},
    {{512.,320.,1.},TEXT("El límite de la señal"),TEXT("La detección de ARN en el corte deja abiertas dos preguntas. ¿Cuánta proteína se formó? ¿Qué fuerza hace la fibra?")}
};
static_assert(UE_ARRAY_COUNT(Delimitar)==17&&UE_ARRAY_COUNT(Transcritos)==21);


// La línea se revela únicamente a lo largo de los vértices publicados.
// Las áreas se toman de la matriz, nunca del polígono simplificado.
static void Perfil(P& p,const TArray<V2>& pol,const FPlano& cam,uint32 color,double parte){
    if(pol.Num()<3||parte<.001)return;
    if(parte>=.999){
        LineaCerrada(p,pol,cam,Tinta,5.,.92f);
        LineaCerrada(p,pol,cam,color,2.65,1.f);
        return;
    }
    const double pasos=parte*pol.Num();
    TArray<V2> trazo;
    trazo.Reserve(pol.Num()+1);
    for(int32 i=0;i<=int32(pasos);++i)trazo.Add(cam.AVisor(pol[i])*p.S);
    const int32 k=int32(pasos);
    trazo.Add(cam.AVisor(pol[k]+(pol[(k+1)%pol.Num()]-pol[k])*(pasos-k))*p.S);
    for(int32 i=0;i<2;++i)FSlateDrawElement::MakeLines(p.L,++p.Z,p.G.ToPaintGeometry(),trazo,
        ESlateDrawEffect::None,Color(i?color:Tinta),true,float((i?2.65:5.)*p.S));
}
static void LetraDelBorde(P& p,const Vista& cam,const FSegmento& a,bool segundo){
    if(a.Borde.IsEmpty())return;
    V2 extremo=a.Borde[0];
    const double lado=segundo?1.:-1.;
    for(V2 q:a.Borde)if((q.X-extremo.X)*lado>0.)extremo=q;
    const V2 ancla=cam.Plano.AVisor(extremo),caja=ancla+V2(lado*35.,-17.);
    if(!cam.Recorte.ContienePunto(caja,18.))return;
    const uint32 color=segundo?Lila:Oro;
    Recta(p,ancla,caja,color,1.6);
    p.Caja(caja.X-15.,caja.Y-16.,30.,32.,Fondo,.97f);
    p.Caja(caja.X-15.,caja.Y-16.,30.,2.8,color);
    p.Txt(caja.X-15.,caja.Y-12.,segundo?TEXT("B"):TEXT("A"),15.,color,true,30.,1);
}
static int32 Detectados(P& p,const Vista& cam,const TArray<V2>& puntos){
    // La señal carece de calidad individual en esta capa. Se conservan las
    // dos pasadas del visor. El recuento de la matriz se consulta por separado.
    const auto* blanco=FCoreStyle::Get().GetBrush("WhiteBrush");
    const double radio=FMath::Clamp(1.55*FMath::Sqrt(cam.Aumento),1.55,3.5);
    int32 n=0;
    for(int32 capa=0;capa<2;++capa){
        const int32 z=++p.Z;
        const double radioActual=capa?radio:radio+1.;
        const FLinearColor tinta=capa?Color(0xFFB55B,.97f):Color(0x36160A,.77f);
        for(const V2& xy:puntos){
            const V2 v=cam.Plano.AVisor(xy);
            if(!cam.Recorte.ContienePunto(v))continue;
            if(capa)++n;
            FSlateDrawElement::MakeBox(p.L,z,p.Geo(v.X-radioActual,v.Y-radioActual,2.*radioActual,2.*radioActual),
                blanco,ESlateDrawEffect::None,tinta);
        }
    }
    return n;
}
static void DianaEnFoto(P& p,const Vista& cam,V2 objetivo,double dx,double dy,uint32 tono,double alfa,bool tincion=false){
    const V2 q=cam.Plano.AVisor(objetivo);
    // Las cuatro esquinas aparecen juntas, después de entrar el área completa.
    const Marco& r=cam.Recorte;
    const double ancho=dx*cam.Plano.Esc,alto=dy*cam.Plano.Esc;
    const double mx=FMath::Min(q.X-r.X,r.X+r.W-q.X)-ancho*.5;
    const double my=FMath::Min(q.Y-r.Y,r.Y+r.H-q.Y)-alto*.5;
    Esquinas(p,q,ancho,alto,tono,alfa*Suave(4.,15.,FMath::Min(mx,my)),tincion);
}
static void IndicarX(P& p,EstadoX& e,const Vista& cam,bool arn,int32 i,double u,const TArray<V2>& puntos){
    const double entrar=Suave(.09,.46,u);
    if(!arn){
        if(i>=3&&i<=8){
            DianaEnFoto(p,cam,{508.5,300.5},39.,69.,Oro,i==3?entrar:1.);
            if(i==8)DianaEnFoto(p,cam,{574.5,281.},31.,54.,Azul,entrar);
        }
        if(i==13)DianaEnFoto(p,cam,{489.,209.},29.,20.,Oro,entrar);
        if(i==14)DianaEnFoto(p,cam,{541.,284.},20.,54.,Oro,entrar);
        if(i==15){
            DianaEnFoto(p,cam,{494.,174.},39.,31.,Oro,entrar);
            DianaEnFoto(p,cam,{491.,426.},39.,31.,Oro,entrar);
        }
        return;
    }
    if(i<1||i>4)return;
    // Posiciones de DES comprobadas en la capa XY. Los dos ejemplos solo
    // describen la proyección dentro o fuera del contorno nuclear de A.
    auto punto=[&](int32 id,V2 original,bool interior,double alfa){
        if(!puntos.IsValidIndex(id)||!puntos[id].Equals(original,.0001))return;
        if(Contiene(e.Celdas[e.A].Nucleo,puntos[id])!=interior)return;
        const V2 q=cam.Plano.AVisor(puntos[id]);
        if(cam.Recorte.ContienePunto(q,18.))Esquinas(p,q,27.,27.,Naranja,alfa);
    };
    if(i==1||i==4)punto(713,{511.03125,306.375},true,entrar);
    punto(699,{479.625,300.34375},false,i==1?entrar:1.);
}
static void VentanaX(P& p,EstadoX& e,Marco hueco,const Vista& cam,const TArray<V2>& puntos,
                     int32 i,double u,bool arn,bool film){
    const Marco& r=cam.Recorte;
    const auto& a=e.Celdas[e.A];
    const auto& b=e.Celdas[e.B];
    int32 sobre=INDEX_NONE;
    if(!film&&r.ContienePunto(p.Cursor)){
        const V2 q=cam.Plano.AImagen(p.Cursor);
        for(int32 k=0;k<e.Celdas.Num();++k){
            if(Contiene(e.Celdas[k].Nucleo,q)){sobre=k;break;}
            if(sobre==INDEX_NONE&&Contiene(e.Celdas[k].Borde,q))sobre=k;
        }
        if(sobre!=INDEX_NONE)p.Hit(r.X,r.Y,r.W,r.H,FString::Printf(TEXT("ver.xen.sel.%d"),sobre));
    }
    p.Caja(hueco.X,hueco.Y,hueco.W,hueco.H-42.,GrisFondo);
    AbrirFoto(p,e.Dapi,cam,1024.,640.);
    const double nuclear=!arn&&i==9?Suave(0.,.52,u):1.;
    const double region=!arn&&i==12?Suave(0.,.6,u):1.;
    if(e.Areas||e.Nucleos){
        for(int32 k=0;k<e.Celdas.Num();++k){
            const auto& t=e.Celdas[k];
            if(e.Areas&&k!=e.A&&(k!=e.B||e.Tab!=1))
                LineaCerrada(p,t.Borde,cam.Plano,Menta,1.2,float(.64*region));
            if(e.Nucleos&&k!=e.A){
                LineaCerrada(p,t.Nucleo,cam.Plano,Tinta,2.9,float(.82*nuclear));
                LineaCerrada(p,t.Nucleo,cam.Plano,Azul,1.55,float(.98*nuclear));
            }
        }
        if(e.Nucleos)Perfil(p,a.Nucleo,cam.Plano,Azul,nuclear);
    }
    const int32 visibles=arn?Detectados(p,cam,puntos):0;
    if(e.Areas)Perfil(p,a.Borde,cam.Plano,arn?Oro:Menta,region);
    if(arn&&e.Tab==1){
        Perfil(p,b.Borde,cam.Plano,Lila,i==15?Suave(0.,.44,u):1.);
        LetraDelBorde(p,cam,b,true);
    }
    if(arn)LetraDelBorde(p,cam,a,false);
    IndicarX(p,e,cam,arn,i,u,puntos);
    if(sobre!=INDEX_NONE&&sobre!=e.A&&(sobre!=e.B||e.Tab!=1)&&e.Areas)
        LineaCerrada(p,e.Celdas[sobre].Borde,cam.Plano,Texto,1.9,.94f);
    p.L.PopClip();

    // El ancho de la barra usa exactamente la escala del plano, también
    // durante el movimiento. En las frases 5 y 6 se conserva la barra de 20 µm.
    const bool longitud=!arn&&(i==5||i==6);
    const double micras=longitud||cam.Aumento<3.22?20.:cam.Aumento<4.50?10.:5.;
    const double regla=micras*cam.Plano.Esc/e.Um;
    const double y=hueco.Y+hueco.H-39.,x=r.X+7.,fin=hueco.X+hueco.W-(film?141.:225.);
    if(longitud)p.Caja(x-6.,y-1.,regla+92.,35.,Luz);
    const uint32 color=longitud?Oro:Texto;
    p.Caja(x,y+15.,regla,2.4,color);
    for(double pos:{0.,regla})p.Caja(x+pos-1.,y+8.,2.,16.,color);
    p.Txt(x+regla+12.,y+3.,Valor(micras,0)+TEXT(" µm"),13.,color,true,67.);
    const double iz=x+regla+90.;
    const bool todo=arn&&i==9;
    FString titulo;
    if(arn)titulo=FString::Printf(TEXT("DES    ·    %d en el campo    ·    %d en vista"),puntos.Num(),visibles);
    else if(i>=12)titulo=TEXT("Verde    ·    territorio estimado");
    else if(i>=9)titulo=TEXT("Azul    ·    contorno nuclear");
    else titulo=TEXT("DAPI    ·    imagen original");
    if(todo)p.Caja(iz,y-1.,fin-iz-7.,35.,Luz);
    p.Txt(iz+5.,y+4.,titulo,todo?14.:12.75,arn?Naranja:Texto,true,fin-iz-17.,1);
    if(film){
        p.Txt(fin,y+4.,TEXT("Lupa   ")+Valor(cam.Aumento,2)+TEXT("×"),12.6,Tenue,true,136.,2);
    }else{
        p.Boton(fin,y,32.,31.,TEXT("−"),TEXT("ver.xen.menos"),false,14.);
        p.Txt(fin+34.,y+4.,Valor(cam.Aumento)+TEXT("×"),12.4,Texto,true,49.,1);
        p.Boton(fin+84.,y,32.,31.,TEXT("+"),TEXT("ver.xen.mas"),false,14.);
        p.Boton(fin+122.,y,102.,31.,TEXT("Encuadrar"),TEXT("ver.xen.todo"),false,11.3);
    }
}


static void MetodoX(P& p,EstadoX& e,const Vista& cam,Marco area,const PasoX& paso,
                    bool arn,int32 i,int32 puntos,bool film){
    const double x=area.X,y=area.Y,w=area.W,h=area.H;
    const TCHAR* nombres[]={TEXT("1   ADN"),TEXT("2   Núcleo"),TEXT("3   Región"),TEXT("4   ARN")};
    const uint32 tonos[]={Texto,Azul,Menta,Naranja};
    const double ancho=(w-15.)*.25;
    for(int32 k=0;k<4;++k)Pestana(p,film,x+(ancho+5.)*k,y+51.,ancho,31.,nombres[k],
        FString::Printf(TEXT("ver.xen.paso.%d"),k),k==e.Leccion,tonos[k],11.25);
    const uint32 tono=tonos[e.Leccion];
    p.Txt(x,y+100.,paso.Titulo,17.1,tono,true,w);
    p.Parrafo(x,y+138.,w,paso.Nota,13.35,Texto,3);
    FString etiqueta,valor;
    if(arn){
        if(i==0){etiqueta=TEXT("SEGMENTO EN EL MAPA");valor=TEXT("A     ")+e.Celdas[e.A].Id;}
        else if(i==1){etiqueta=TEXT("POSICIÓN EN EL PLANO");valor=TEXT("Dentro y fuera del perfil");}
        else if(i==2){etiqueta=TEXT("LOCALIZACIÓN");valor=TEXT("Un punto de DES");}
        else if(i==3){etiqueta=TEXT("ORIGEN DEL DATO");valor=TEXT("Fluorescencia decodificada");}
        else if(i==4){etiqueta=TEXT("CAPA DEL VISOR");valor=TEXT("Naranja    ·    ARN de DES");}
        else if(i==5){etiqueta=TEXT("QUÉ SE DETECTA");valor=TEXT("ARN mensajero");}
        else if(i==6){etiqueta=TEXT("GEN SELECCIONADO");valor=TEXT("DES    ·    desmina");}
        else if(i==7){etiqueta=TEXT("PROTEÍNA CODIFICADA");valor=TEXT("Desmina");}
        else if(i==8){etiqueta=TEXT("DOS CONJUNTOS");valor=TEXT("Mapa y matriz de expresión");}
        else {etiqueta=TEXT("DES    /    SIN FILTRO INDIVIDUAL");valor=FString::FromInt(puntos)+TEXT(" puntos en el campo");}
    }else{
        if(i==0){etiqueta=TEXT("IMAGEN ACTUAL");valor=TEXT("Sección en dos dimensiones");}
        else if(i==1){etiqueta=TEXT("MUESTRA INDEPENDIENTE");valor=TEXT("Corazón humano adulto");}
        else if(i==2){etiqueta=TEXT("CAVIDAD CARDÍACA");valor=TEXT("Sin especificar");}
        else if(i==3){etiqueta=TEXT("REFERENCIA CENTRAL");valor=TEXT("Señal de fluorescencia");}
        else if(i==4){etiqueta=TEXT("LÍMITE DE LA IMAGEN");valor=TEXT("Borde celular incierto");}
        else if(i==5){etiqueta=TEXT("BARRA INFERIOR");valor=TEXT("20 µm");}
        else if(i==6){etiqueta=TEXT("EQUIVALENCIA");valor=TEXT("1 µm   =   0,001 mm");}
        else if(i==7){etiqueta=TEXT("COLORANTE FLUORESCENTE");valor=TEXT("DAPI unido al ADN");}
        else if(i==8){etiqueta=TEXT("CONTRASTE");valor=TEXT("Óvalos claros en el tejido");}
        else if(i==9){etiqueta=TEXT("PERFIL AZUL CENTRAL");valor=TEXT("Máscara nuclear");}
        else if(i==10){etiqueta=TEXT("DETECCIÓN DE NÚCLEOS");valor=TEXT("Red neuronal");}
        else if(i==11){etiqueta=TEXT("EN ESTE CAMPO");valor=FString::FromInt(e.Celdas.Num())+TEXT(" segmentos");}
        else if(i==12){etiqueta=TEXT("REGIÓN CENTRAL");valor=Valor(e.Celdas[e.A].Area,2)+TEXT(" µm² de máscara");}
        else if(i==13){etiqueta=TEXT("EXPANSIÓN MÁXIMA   /   XOA 1.9");valor=TEXT("Hasta 15 µm");}
        else if(i==14){etiqueta=TEXT("CONTACTO ENTRE REGIONES");valor=TEXT("El vecino limita el avance");}
        else if(i==15){etiqueta=TEXT("LÍNEA VERDE");valor=TEXT("Límite del algoritmo");}
        else {etiqueta=TEXT("TERRITORIO CENTRAL");valor=e.Celdas[e.A].Id;}
    }
    Acento(p,x,y+224.,w,75.,tono,true);
    p.Txt(x+16.,y+232.,etiqueta,11.4,Tenue,true,w-28.);
    p.Txt(x+16.,y+256.,valor,18.6,Texto,true,w-28.);
    p.Txt(x,y+320.,TEXT("CAMPO DE ORIGEN"),11.6,Menta,true,w*.53);
    p.Txt(x+w*.53,y+320.,TEXT("217,6 × 136 µm"),11.8,Tenue,false,w*.47,2);
    MapaOrigen(p,e.Dapi,cam,{x,y+349.,w,h-391.},{0.,0.,1024.,640.},1024.,640.,Menta);
    p.Txt(x,y+h-31.,TEXT("Xenium Onboard Analysis 1.9    ·    0,2125 µm por píxel"),11.3,Tenue,false,w,1);
}

static void LecturaX(P& p,EstadoX& e,const Vista& cam,Marco area,const PasoX& paso,int32 i,bool film){
    const double x=area.X,y=area.Y,w=area.W,h=area.H;
    const FSegmento& a=e.Celdas[e.A];
    Acento(p,x,y+53.,w,40.,Oro,i==10);
    p.Txt(x+12.,y+60.,TEXT("A     ")+a.Id,14.6,Oro,true,w*.51);
    p.Txt(x+w*.56,y+61.,Valor(a.Area,2)+TEXT(" µm²"),13.5,Texto,true,w*.44-13.,2);
    const double mitad=(w-8.)*.5;
    Acento(p,x,y+102.,mitad,70.,Azul,i==11);
    Acento(p,x+mitad+8.,y+102.,mitad,70.,Oro,i==14);
    p.Txt(x+12.,y+109.,TEXT("Filtro de calidad"),12.,Tenue,false,mitad-20.);
    p.Txt(x+12.,y+133.,TEXT("Q ≥ 20"),17.8,Azul,true,mitad-20.);
    p.Txt(x+mitad+20.,y+109.,TEXT("ARN total en A"),12.,Tenue,false,mitad-20.);
    p.Txt(x+mitad+20.,y+133.,FString::FromInt(a.Total),17.8,Texto,true,mitad-20.);
    p.Txt(x,y+187.,FString::Printf(TEXT("Genes con señal    ·    %d"),a.Expresion.Num()),12.7,Texto,true,w*.64);
    p.Txt(x+w*.64,y+187.,TEXT("Primeros cuatro"),11.5,Tenue,false,w*.36,2);
    const int32 maximo=a.Expresion.IsEmpty()?1:FMath::Max(1,a.Expresion[0].N);
    for(int32 j=0;j<4&&j<a.Expresion.Num();++j){
        const FGen& g=a.Expresion[j];
        const double yy=y+215.+34.*j;
        const bool des=g.Nombre==TEXT("DES");
        Acento(p,x,yy,w,31.,des?Naranja:Regla,des&&i==13);
        p.Txt(x+13.,yy+5.,g.Nombre,12.8,des?Naranja:Texto,true,w*.33-16.);
        p.Caja(x+w*.35,yy+13.,w*.445,5.,Regla);
        p.Caja(x+w*.35,yy+13.,w*.445*g.N/maximo,5.,des?Naranja:Menta);
        p.Txt(x+w*.81,yy+4.,FString::FromInt(g.N),13.1,des?Naranja:Texto,true,w*.19-12.,2);
        if(!film)p.Hit(x,yy,w,31.,FString::Printf(TEXT("ver.xen.gen.%d"),j));
    }
    p.Txt(x,y+365.,paso.Titulo,15.,i==13?Naranja:Oro,true,w);
    p.Parrafo(x,y+398.,w,paso.Nota,12.95,Texto,3);
    FichaOrigenX(p,e,cam,x,y+h-119.,w);
}

static void DosMedidas(P& p,double x,double y,double w,const FString& k,
                       double a,double b,int32 decimales,bool activa){
    if(activa)p.Caja(x,y,w,83.,Luz);
    p.Txt(x+10.,y+2.,k,12.9,activa?Texto:Tenue,true,w-18.);
    const double maximo=FMath::Max(.000001,FMath::Max(a,b));
    for(int32 j=0;j<2;++j){
        const double yy=y+28.+26.*j,r=j?b:a;
        const uint32 tono=j?Lila:Oro;
        p.Txt(x+10.,yy-2.,j?TEXT("B"):TEXT("A"),12.7,tono,true,20.);
        p.Caja(x+40.,yy+6.,w-137.,7.,Regla);
        p.Caja(x+40.,yy+6.,(w-137.)*r/maximo,7.,tono);
        p.Txt(x+w-92.,yy-4.,Valor(r,decimales),14.,tono,true,82.,2);
    }
}
static void ComparacionX(P& p,EstadoX& e,const Vista& cam,Marco area,const PasoX& paso,int32 i,bool film){
    const double x=area.X,y=area.Y,w=area.W,h=area.H;
    const auto& a=e.Celdas[e.A];const auto& b=e.Celdas[e.B];
    p.Txt(x,y+55.,TEXT("A    ")+a.Id,13.1,Oro,true,w*.5);
    p.Txt(x+w*.5,y+55.,TEXT("B    ")+b.Id,13.1,Lila,true,w*.5,2);
    DosMedidas(p,x,y+89.,w,TEXT("ARN total asignado    ·    Q ≥ 20"),a.Total,b.Total,0,i==15);
    DosMedidas(p,x,y+180.,w,TEXT("Área del territorio    ·    µm²"),a.Area,b.Area,2,i==16||i==19);
    const FString formula=i>=17?TEXT("Total de ARN  ÷  área en µm²  ×  100"):TEXT("Comparar por 100 µm²");
    Pestana(p,film,x,y+272.,w,33.,formula,TEXT("ver.xen.calculo"),i>=17,Menta,12.2);
    if(i>=18){
        DosMedidas(p,x,y+313.,w,TEXT("Detecciones por 100 µm²"),
                   100.*a.Total/a.Area,100.*b.Total/b.Area,2,true);
    }else if(i==17){
        p.Txt(x+12.,y+321.,TEXT("A    ")+FString::FromInt(a.Total)+TEXT(" ÷ ")+Valor(a.Area,2)+TEXT(" × 100"),14.2,Oro,true,w-24.);
        p.Txt(x+12.,y+355.,TEXT("B    ")+FString::FromInt(b.Total)+TEXT(" ÷ ")+Valor(b.Area,2)+TEXT(" × 100"),14.2,Lila,true,w-24.);
    }else{
        p.Parrafo(x+12.,y+326.,w-24.,TEXT("¿Se mantiene el orden al comparar la misma superficie de tejido?"),13.1,Tenue,2);
    }
    p.Txt(x,y+406.,paso.Titulo,14.6,Menta,true,w);
    p.Parrafo(x,y+435.,w,paso.Nota,12.1,Texto,3);
    FichaOrigenX(p,e,cam,x,y+h-114.,w);
}


static bool CampoX(P& p,EstadoX& e,Marco marco,bool arn,int32 i,double u,bool film){
    int32 a=INDEX_NONE,b=INDEX_NONE;
    for(int32 k=0;k<e.Celdas.Num();++k){
        if(e.Celdas[k].Id==TEXT("hfohbkmp-1"))a=k;
        if(e.Celdas[k].Id==TEXT("hfoggajd-1"))b=k;
    }
    const auto* puntos=e.Puntos.Find(TEXT("DES"));
    if(!puntos||a==INDEX_NONE||b==INDEX_NONE||e.Celdas[a].Parcial||e.Celdas[b].Parcial)return false;
    const PasoX* pasos=arn?Transcritos:Delimitar;
    const PasoX& paso=pasos[i];
    const Objetivo objetivo=Transito(pasos[FMath::Max(i-1,0)].Mirada,paso.Mirada,u);
    // Al pausar para explorar, el lector libre parte de las mismas capas,
    // pestaña, escala y territorios. Los vectores y la textura no se editan.
    e.A=a;e.B=b;e.Pagina=0;e.Gen=TEXT("DES");e.Zoom=objetivo.Z;
    e.PosicionLeccion={true,V2(objetivo.X,objetivo.Y),V2::ZeroVector};
    e.Paso(arn?3:(i<9?0:i<12?1:2));
    e.Tab=!arn||i<10?2:(i<15?0:1);e.Respuesta=arn&&i>=18;

    const double x=marco.X,y=marco.Y,w=marco.W,h=marco.H;
    const double lateral=FMath::Clamp(.302*w,418.,476.);
    const double campo=w-lateral-14.,fx=x+campo+14.,fy=y+50.,fh=h-82.;
    const double barra=x+campo-499.;
    p.Caja(x,y,w,h,Fondo);
    Modos(p,film,x+4.,y+6.,false);
    p.Txt(x+312.,y+13.,TEXT("CORAZÓN    /    DAPI"),12.4,Texto,true,barra-(x+322.));
    Pestana(p,film,barra,y+6.,104.,35.,TEXT("Sin marcas"),TEXT("ver.xen.original"),!e.Nucleos,Texto);
    Pestana(p,film,barra+110.,y+6.,105.,35.,TEXT("Núcleos"),TEXT("ver.xen.nucleos"),e.Nucleos,Azul);
    Pestana(p,film,barra+221.,y+6.,118.,35.,TEXT("Territorios"),TEXT("ver.xen.areas"),e.Areas);
    Pestana(p,film,barra+345.,y+6.,154.,35.,TEXT("ARN   ·   DES"),TEXT("ver.xen.arn"),arn,Naranja);
    p.Txt(fx+12.,y+3.,TEXT("Corazón humano adulto"),14.,Texto,true,lateral-23.);
    p.Txt(fx+12.,y+26.,TEXT("Sin enfermedad declarada    ·    cavidad sin especificar"),11.3,Tenue,false,lateral-23.);
    const Vista cam=Encuadre({x,fy,campo,fh-42.},{0.,0.,1024.,640.},objetivo);
    VentanaX(p,e,{x,fy,campo,fh},cam,*puntos,i,u,arn,film);
    p.Caja(fx,fy,lateral,fh,Hoja);
    const Marco info{fx+17.,fy,lateral-34.,fh};
    const double ancho=(info.W-12.)/3.;
    Pestana(p,film,info.X,fy+9.,ancho,32.,TEXT("Lectura"),TEXT("ver.xen.leer"),e.Tab==0);
    Pestana(p,film,info.X+ancho+6.,fy+9.,ancho,32.,TEXT("Comparar"),TEXT("ver.xen.comparar"),e.Tab==1);
    Pestana(p,film,info.X+2.*ancho+12.,fy+9.,ancho,32.,TEXT("Método"),TEXT("ver.xen.metodo"),e.Tab==2);
    if(e.Tab==2)MetodoX(p,e,cam,info,paso,arn,i,puntos->Num(),film);
    else if(e.Tab==0)LecturaX(p,e,cam,info,paso,i,film);
    else ComparacionX(p,e,cam,info,paso,i,film);
    p.Caja(x,y+h-30.,w,1.,Regla);
    p.Txt(x+5.,y+h-25.,TEXT("10x Genomics   ·   Human Heart Data with Xenium Human Multi-Tissue and Cancer Panel   ·   2024   ·   muDM Data   ·   CC BY 4.0"),
          10.7,Tenue,false,campo-8.);
    p.Txt(fx,y+h-25.,FString::Printf(TEXT("Recorte de Astra    ·    %d segmentos completos y %d parciales"),
          e.Completo,e.Celdas.Num()-e.Completo),11.,Tenue,false,lateral-6.,2);
    return true;
}

// Figura 2 de Barman y cols. La lupa es digital, con aumento compartido en
// ambas ventanas. Cada centro pertenece al JPEG original de 1750 × 1603.
// Las esquinas orientan la lectura. No hay máscaras diagnósticas ni escala
// de micrómetros conocida en esta figura.
struct CampoHE {
    double X,Y,Dx,Dy;
    const TCHAR* Titulo;
    const TCHAR* TextoBreve;
};
struct PasoHE {
    CampoHE Control,Caso;
    double Z;
    int32 Foco; // 0, núcleos. 1, fibras.
    int32 Lado; // 0, ambos. 1, control. 2, caso publicado.
};
static const PasoHE Tincion[]={
    {{434.,1358.5,0.,0.,TEXT("Control   ·   figura 2e"),TEXT("Tejido cardíaco en la fotografía de referencia.")},
     {434.,855.5,0.,0.,TEXT("Otro caso   ·   figura 2c"),TEXT("Los autores describen aquí un infarto agudo o subagudo.")},1.,0,0},
    {{434.,1358.5,0.,0.,TEXT("Hematoxilina y eosina"),TEXT("La publicación indica un aumento original de 100×.")},
     {434.,855.5,0.,0.,TEXT("Muestras independientes"),TEXT("Cada fotografía procede de un caso distinto. La lupa amplía el recorte en pantalla.")},1.,0,0},
    {{525.,1373.,157.,57.,TEXT("El tejido de referencia"),TEXT("Seguí las bandas rosadas y los pequeños óvalos violetas del control.")},
     {476.,800.,0.,0.,TEXT("Lectura de conjunto"),TEXT("La falta prolongada de riego puede causar la muerte de células cardíacas.")},1.82,0,1},
    {{568.,1378.,65.,19.,TEXT("Una banda rosada"),TEXT("Mirá a lo largo de esta banda. Cerca del extremo derecho del marco se distingue un óvalo.")},
     {482.,788.,0.,0.,TEXT("El segundo campo"),TEXT("Las dos ventanas mantienen su orientación original.")},2.86,0,1},
    {{586.,1379.,23.,15.,TEXT("Hematoxilina   ·   violeta"),TEXT("El óvalo oscuro contrasta con el tejido rosado que lo rodea.")},
     {482.,787.,0.,0.,TEXT("Comparación"),TEXT("La misma tinción permite comparar cómo se distribuyen las zonas violetas.")},3.86,0,1},
    {{564.,1379.,18.,15.,TEXT("Eosina   ·   rosa"),TEXT("El marco se desplaza al citoplasma rosado, junto al óvalo anterior.")},
     {482.,787.,0.,0.,TEXT("Misma tinción"),TEXT("El cambio de color dentro de cada campo ayuda a ubicar estructuras distintas.")},3.54,0,1},
    {{550.,1374.,0.,0.,TEXT("Referencia izquierda"),TEXT("El control queda visible para comparar la distribución de las estructuras.")},
     {480.,789.,193.,98.,TEXT("Infarto agudo o subagudo"),TEXT("Los autores identificaron el infarto en este segundo caso.")},1.87,0,2},
    {{580.,1378.,76.,35.,TEXT("Óvalos en las fibras"),TEXT("En el control se distinguen perfiles violetas separados entre sí.")},
     {484.,776.,117.,41.,TEXT("Distribución de los núcleos"),TEXT("Compará el lugar de los puntos pequeños con el de las bandas musculares.")},2.67,0,0},
    {{583.,1378.,0.,0.,TEXT("Referencia"),TEXT("El óvalo violeta del control sigue cerca del centro.")},
     {483.,775.,82.,24.,TEXT("Grupos entre las fibras"),TEXT("Los puntos oscuros se agrupan en una franja estrecha entre bandas rosadas.")},3.74,0,2},
    {{583.,1378.,0.,0.,TEXT("Límite de la comparación"),TEXT("El tono violeta por sí solo no determina el tipo de célula.")},
     {495.,775.,56.,24.,TEXT("Infiltrado descrito por los autores"),TEXT("El estudio identifica neutrófilos entre las fibras. Las esquinas orientan hacia el grupo.")},4.03,0,2},
    {{583.,1378.,37.,21.,TEXT("Núcleo conservado"),TEXT("En el control se reconoce un óvalo dentro de la banda rosada.")},
     {481.,793.,71.,14.,TEXT("Una banda muscular dañada"),TEXT("Los autores describen pérdida de núcleos musculares en este campo.")},3.86,0,2},
    {{580.,1378.,66.,30.,TEXT("Referencia dentro de la banda"),TEXT("Separá la posición de un núcleo en la fibra de la de los grupos que quedan entre fibras.")},
     {483.,784.,91.,45.,TEXT("Dos zonas vecinas"),TEXT("El marco incluye la banda y el grupo de puntos. La localización ayuda a distinguir ambos hallazgos.")},3.11,0,0},
    {{244.,1472.,144.,43.,TEXT("Dirección de las fibras"),TEXT("Seguí de izquierda a derecha las franjas del campo de referencia.")},
     {212.,837.,164.,58.,TEXT("Forma de las fibras"),TEXT("Compará la trayectoria de las bandas en ambas imágenes. Son muestras independientes.")},2.17,1,0},
    {{242.,1473.,146.,43.,TEXT("Control teñido con H&E"),TEXT("La tinción permite seguir el curso de las franjas musculares.")},
     {192.,838.,155.,63.,TEXT("Ondulación y color"),TEXT("El estudio describe fibras onduladas, más afines a la eosina y con pérdida de estrías.")},2.94,1,2},
    {{434.,1358.5,0.,0.,TEXT("Mirar el campo completo"),TEXT("La referencia permite reconocer las relaciones entre núcleos y bandas.")},
     {434.,855.5,0.,0.,TEXT("Interpretación del estudio"),TEXT("La distribución de los cambios y los hallazgos asociados orientan la lectura del caso.")},1.,1,0}
};


static const PasoHE Cicatriz[]={
    {{434.,1358.5,0.,0.,TEXT("La misma referencia   ·   2e"),TEXT("El control continúa a la izquierda para conservar la orientación.")},
     {1313.,855.5,0.,0.,TEXT("Otro caso   ·   figura 2d"),TEXT("La fotografía derecha procede de una tercera muestra de tejido cardíaco.")},1.,0,0},
    {{511.,1367.,0.,0.,TEXT("Tejido de referencia"),TEXT("Los dos campos se muestran con la misma lupa digital.")},
     {1248.,900.,98.,105.,TEXT("Buscá la flecha negra"),TEXT("Queda algo a la izquierda del centro del campo original. La miniatura conserva su ubicación.")},1.60,0,2},
    {{518.,1367.,0.,0.,TEXT("Marcas de orientación"),TEXT("Las esquinas de color se añaden al mostrar la imagen.")},
     {1226.,916.,48.,66.,TEXT("Flecha de la publicación"),TEXT("La flecha negra está en la fotografía original. Permanece al retirar las marcas de color.")},2.58,0,2},
    {{518.,1367.,0.,0.,TEXT("Referencia de color"),TEXT("Compará el rosa de las fibras con el de la franja más clara en el otro caso.")},
     {1233.,887.,77.,30.,TEXT("Desde la punta de la flecha"),TEXT("La flecha termina junto a una franja pálida que cruza las bandas musculares.")},3.03,1,2},
    {{498.,1367.,0.,0.,TEXT("Fibras del control"),TEXT("Las bandas conservan su dirección al ampliar.")},
     {1228.,876.,94.,32.,TEXT("Fibras y cicatriz"),TEXT("El recuadro rodea la región pálida próxima a la punta negra.")},3.43,1,2},
    {{498.,1367.,0.,0.,TEXT("Referencia independiente"),TEXT("La apariencia de este control ayuda a comparar la disposición del tejido.")},
     {1222.,876.,63.,29.,TEXT("Fibrosis indicada en la figura"),TEXT("Los autores atribuyen la región señalada por la flecha a una lesión previa.")},3.66,1,2},
    {{493.,1367.,0.,0.,TEXT("Tejido muscular"),TEXT("Mirá cómo se continúan las bandas del campo de referencia.")},
     {1198.,867.,124.,40.,TEXT("Tejido de reparación"),TEXT("Una cicatriz puede ser rica en colágeno. Esta imagen no mide su cantidad.")},2.98,1,2},
    {{493.,1367.,91.,42.,TEXT("Referencia muscular"),TEXT("La fotografía muestra la forma del tejido. La fuerza requiere otra medición.")},
     {1231.,875.,112.,36.,TEXT("Sostén de la pared"),TEXT("La cicatriz contribuye al sostén de la pared y carece de la capacidad contráctil del músculo sustituido.")},2.73,1,0},
    {{500.,1367.,0.,0.,TEXT("Orientación conservada"),TEXT("En la miniatura de la derecha, el marco avanza desde la flecha hacia el tejido vecino.")},
     {1362.,879.,98.,46.,TEXT("A la derecha de la punta"),TEXT("Buscá los grupos violetas entre las bandas rosadas del mismo campo.")},2.43,0,2},
    {{511.,1367.,0.,0.,TEXT("Control"),TEXT("Las dos fotografías corresponden a personas distintas.")},
     {1440.,888.,94.,42.,TEXT("Grupos de células inflamatorias"),TEXT("El estudio describe un infiltrado junto a las fibras musculares dañadas.")},3.34,0,2},
    {{511.,1367.,0.,0.,TEXT("Dos hallazgos en el otro campo"),TEXT("La lectura clínica corresponde a los autores de la publicación.")},
     {1322.,891.,0.,0.,TEXT("Lesión previa y reciente"),TEXT("La flecha identifica fibrosis. Más a la derecha se observan los grupos inflamatorios.")},1.85,0,2},
    {{489.,1367.,0.,0.,TEXT("Control sin evidencia de infarto"),TEXT("El control sirve como referencia visual. No es una imagen anterior del mismo corazón.")},
     {1320.,881.,0.,0.,TEXT("Reinfarto según los autores"),TEXT("El estudio interpreta el daño reciente junto a la cicatriz previa como un reinfarto.")},1.58,0,2},
    {{434.,1358.5,0.,0.,TEXT("Hasta dónde llega la imagen"),TEXT("La tinción muestra la distribución de estructuras en un corte fijo.")},
     {1313.,855.5,0.,0.,TEXT("La causa sigue abierta"),TEXT("Esta fotografía aislada no demuestra una trombosis coronaria ni permite atribuir el daño a un tratamiento.")},1.,0,0},
    {{434.,1358.5,0.,0.,TEXT("Una imagen fija"),TEXT("La distribución de núcleos y fibras describe la estructura del tejido.")},
     {1313.,855.5,0.,0.,TEXT("Una pregunta sobre el tiempo"),TEXT("Para estudiar la actividad eléctrica durante el latido hace falta otro tipo de registro.")},1.,0,0}
};
static_assert(UE_ARRAY_COUNT(Tincion)==15&&UE_ARRAY_COUNT(Cicatriz)==14);

static void VisorHE(P& p,EstadoX& e,Marco hueco,bool lesion,bool reinfarto,int32 i,double u,bool film){
    const PasoHE* serie=reinfarto?Cicatriz:Tincion;
    const PasoHE& ahora=serie[i];
    const PasoHE& antes=serie[FMath::Max(i-1,0)];
    const CampoHE& k=lesion?ahora.Caso:ahora.Control;
    const CampoHE& prev=lesion?antes.Caso:antes.Control;
    const Objetivo centro=Transito({prev.X,prev.Y,antes.Z},{k.X,k.Y,ahora.Z},u);
    if(lesion)e.PosicionLeccion.Derecha=V2(centro.X,centro.Y);
    else e.PosicionLeccion.Principal=V2(centro.X,centro.Y);
    // Los límites excluyen el resto de paneles de la lámina publicada.
    const Marco original{lesion&&reinfarto?883.:4.,lesion?615.:1118.,860.,481.};
    const double x=hueco.X,y=hueco.Y,w=hueco.W,h=hueco.H;
    const uint32 tono=lesion?Oro:Menta;
    const bool activo=!ahora.Lado||ahora.Lado==(lesion?2:1);
    const TCHAR* titulo=lesion?(reinfarto?TEXT("2d    Reinfarto sobre lesión previa"):
        TEXT("2c    Infarto agudo o subagudo")):TEXT("2e    Control sin evidencia de infarto");
    p.Caja(x,y,w,h,Hoja);
    if(activo)p.Caja(x,y,w,34.,Luz);
    p.Caja(x,y,3.5,34.,tono,activo?1.f:.48f);
    p.Txt(x+13.,y+5.,titulo,14.5,activo?tono:Texto,true,w-218.);
    p.Txt(x+w-197.,y+7.,TEXT("H&E    ·    100× original"),12.2,(!reinfarto&&i==1)?Texto:Tenue,true,183.,2);

    const double altoFoto=FMath::Min(w*481./860.,h-140.);
    const Vista cam=Encuadre({x,y+34.,w,altoFoto},original,centro);
    p.Caja(x,y+34.,w,altoFoto,GrisFondo);
    AbrirFoto(p,e.He,cam,1750.,1603.);
    const double entrada=Suave(.10,.50,u);
    if(k.Dx>0.){
        double alfa=entrada;
        if(lesion&&reinfarto&&i==2)alfa=1.-Suave(.33,.78,u);
        DianaEnFoto(p,cam,{k.X,k.Y},k.Dx,k.Dy,tono,alfa,true);
    }
    if(lesion&&reinfarto&&(i==10||i==11)){
        // El mismo panel 2d, sin mezclar el campo de control ni la figura 2c.
        DianaEnFoto(p,cam,{1226.,881.},97.,41.,Oro,i==10?entrada:1.,true);
        DianaEnFoto(p,cam,{1440.,888.},105.,54.,Azul,i==10?entrada:1.,true);
    }
    if(!film&&k.Dx>0.){
        const V2 punto=cam.Plano.AVisor({k.X,k.Y});
        const double rx=k.Dx*cam.Plano.Esc*.5,ry=k.Dy*cam.Plano.Esc*.5;
        const Marco& r=cam.Recorte;
        const double iz=FMath::Max(r.X,punto.X-rx),sup=FMath::Max(r.Y,punto.Y-ry);
        const double an=FMath::Min(r.X+r.W,punto.X+rx)-iz,al=FMath::Min(r.Y+r.H,punto.Y+ry)-sup;
        if(an>2.&&al>2.)p.Hit(iz,sup,an,al,TEXT("ver.xen.mas"));
    }
    p.L.PopClip();
    const double q=y+34.+altoFoto+(h-34.-altoFoto-91.)*.5;
    const double mapa=156.;
    MapaOrigen(p,e.He,cam,{x+12.,q,mapa,91.},original,1750.,1603.,tono);
    const double textoX=x+mapa+29.,textoW=w-mapa-43.;
    p.Txt(textoX,q,k.Titulo,14.75,activo?tono:Texto,true,textoW);
    p.Parrafo(textoX,q+30.,textoW,k.TextoBreve,13.1,Texto,3);
}

static void TejidoHE(P& p,EstadoX& e,Marco marco,bool reinfarto,int32 i,double u,bool film){
    const PasoHE* serie=reinfarto?Cicatriz:Tincion;
    const PasoHE& paso=serie[i];
    const double x=marco.X,y=marco.Y,w=marco.W,h=marco.H;
    const double alto=h-144.,lado=(w-14.)*.5,fin=y+h-85.;
    e.Cicatriz=reinfarto;e.Foco=paso.Foco;e.Marcas=true;
    const double aumento=Transito({0.,0.,serie[FMath::Max(i-1,0)].Z},{0.,0.,paso.Z},u).Z;
    e.Lupa=aumento;e.PosicionLeccion.Activo=true;
    p.Caja(x,y,w,h,Fondo);
    Modos(p,film,x+4.,y+6.,true);
    p.Txt(x+311.,y+11.,TEXT("Hematoxilina y eosina"),13.4,Texto,true,w-1094.);
    const double b=x+w-766.;
    Pestana(p,film,b,y+6.,167.,35.,TEXT("Agudo / subagudo"),TEXT("ver.xen.agudo"),!reinfarto,Oro);
    Pestana(p,film,b+174.,y+6.,122.,35.,TEXT("Reinfarto"),TEXT("ver.xen.reinfarto"),reinfarto,Oro);
    if(film){
        p.Txt(b+313.,y+12.,TEXT("Muestras independientes"),12.4,Tenue,true,213.);
        p.Txt(b+532.,y+10.,TEXT("Lupa digital    ")+Valor(aumento,2)+TEXT("×"),14.2,Menta,true,226.,2);
    }else{
        p.Boton(b+304.,y+6.,129.,35.,TEXT("Ver marcas"),TEXT("ver.xen.marcas"),true,11.9);
        p.Boton(b+446.,y+6.,36.,35.,TEXT("−"),TEXT("ver.xen.menos"),false,14.);
        p.Txt(b+486.,y+12.,TEXT("Lupa ")+Valor(aumento,2)+TEXT("×"),11.9,Texto,true,114.,1);
        p.Boton(b+604.,y+6.,36.,35.,TEXT("+"),TEXT("ver.xen.mas"),false,14.);
        p.Boton(b+648.,y+6.,115.,35.,TEXT("Encuadrar"),TEXT("ver.xen.todo"),false,11.8);
    }
    VisorHE(p,e,{x,y+53.,lado,alto},false,reinfarto,i,u,film);
    VisorHE(p,e,{x+lado+14.,y+53.,lado,alto},true,reinfarto,i,u,film);
    Pestana(p,film,x+3.,fin,227.,34.,TEXT("1   Núcleos e infiltrado"),TEXT("ver.xen.hef.0"),!paso.Foco,Menta);
    Pestana(p,film,x+237.,fin,238.,34.,reinfarto?TEXT("2   Fibras y cicatriz"):TEXT("2   Forma de las fibras"),
        TEXT("ver.xen.hef.1"),paso.Foco==1,Menta);
    const bool doble=reinfarto&&(i==10||i==11);
    if(doble){
        p.Txt(x+506.,fin+5.,TEXT("Dorado   ·   fibrosis junto a la flecha"),12.4,Oro,true,(w-518.)*.49);
        p.Txt(x+506.+(w-518.)*.50,fin+5.,TEXT("Azul   ·   grupo inflamatorio"),12.4,Azul,true,(w-518.)*.50);
    }else{
        const TCHAR* pista=reinfarto&&i>=1&&i<=7?
            TEXT("Flecha negra de la publicación    ·    marcas de color del visor    ·    muestras independientes"):
            TEXT("Las miniaturas ubican el recorte en cada fotografía. Las marcas orientan la lectura de muestras independientes.");
        p.Txt(x+498.,fin+6.,pista,12.3,Tenue,false,w-511.);
    }
    p.Caja(x,y+h-34.,w,1.,Regla);
    p.Txt(x+4.,y+h-28.,TEXT("Barman y cols.    ·    European Radiology Experimental 10, 130 (2026)    ·    Fig. 2    ·    DOI 10.1186/s41747-026-00800-4    ·    CC BY 4.0    ·    Encuadres y marcas de Anatomy Astra"),
          11.,Tenue,false,w-8.);
}


// El mismo reloj gobierna la clase narrada, la pausa, la búsqueda y el cine.
// El lector libre y las demás instancias de Xenium siguen su camino habitual.
static bool Ver(FAstraXenium& lector,EstadoX& e,P& p,double x,double y,double w,double h){
    const auto& d=p.A.Vista;
    if(!d||!d->Libro||!d->Relato||d->Libro->Libre)return false;
    const auto& c=d->Libro->Corazon;
    if(!c||&c->Espacial!=&lector||!c->Nodos.IsValidIndex(c->Actual))return false;
    const int32 nivel=c->N().Nivel,i=c->FraseLocal;
    if(!c->Es(TEXT("xenium"))||nivel<0||nivel>3||i<0||!FMath::IsFinite(c->FraseContinua))return false;
    const TCHAR* ids[]={TEXT("tejido_arn"),TEXT("transcritos"),TEXT("histologia"),TEXT("cicatriz")};
    const int32 longitud[]={17,21,15,14};
    if(c->N().Id!=ids[nivel]||i>=longitud[nivel])return false;
    const double u=FMath::Clamp(c->FraseContinua-double(i),0.,1.);
    const bool film=p.A.Grabador.IsValid()&&!c->Revisar;
    e.Histologia=nivel>=2;
    e.Preparar();
    if(!e.Histologia)return e.Disponible&&CampoX(p,e,{x,y,w,h},nivel==1,i,u,film);
    if(!e.DisponibleHE)return false;
    TejidoHE(p,e,{x,y,w,h},nivel==3,i,u,film);
    return true;
}
} // namespace AstraTejidoGuiado
