#include "AstraOperacionTinta.h"
#include "HAL/PlatformApplicationMisc.h"

using OP=FAstraOperacion;

bool OP::AccionEstudio(A& a,const FString& cmd,double valor){
    auto& e=Estudio;
    if(cmd==TEXT("op.estudio.copiar")){
        const TCHAR* doi=e.Grupo==2?TEXT("https://doi.org/10.1016/j.xjtc.2022.05.002"):TEXT("https://doi.org/10.1111/jocs.16103");
        FPlatformApplicationMisc::ClipboardCopy(doi);Estado=TEXT("Enlace copiado");return true;
    }
    if(cmd==TEXT("op.estudio.pausa")){e.Alternar();return true;}
    if(cmd==TEXT("op.estudio.volver")){Estado.Reset();CentrarCaso(a);e.Rebobinar();return true;}
    if(cmd==TEXT("op.estudio.detalle")){e.Sonda=!e.Sonda;CentrarCaso(a);return true;}
    if(cmd==TEXT("op.var.secuencia")){e.Posicion(valor);return true;}
    int g=e.Grupo,v=e.Variante;
    if(cmd==TEXT("op.estudio.anterior"))g=(g+2)%3;
    if(cmd==TEXT("op.estudio.siguiente"))g=(g+1)%3;
    for(int i=0;i<3;i++){
        const auto ind=FString::FromInt(i);
        if(cmd==TEXT("op.estudio.paso.")+ind)g=i;
        if(cmd==TEXT("op.estudio.variante.")+ind)v=i;
        if(cmd==TEXT("op.estudio.medida.")+ind)e.Medida=i;
    }
    if(g!=e.Grupo)Estado.Reset();
    e.Elegir(g,v);
    return true;
}

namespace LecturaDelPulso {
using namespace TintaPuente;
using Tabla=AstraCompararCaudal::Comparacion;

static void Curva(Pintor& p,const Tabla& e,double x,double y,double w,double h,bool control=true){
    namespace CP=AstraCircuitoPuente;
    namespace AC=AstraCompararCaudal;
    const auto m=e.Instante();
    const double l=x+40.,an=w-57.,t=y+57.,alto=h-120.,base=t+alto;
    const auto fx=[&](double u){return l+an*u;};
    const auto fy=[&](double q){return t+alto*(60.-q)/72.;};
    p.Txt(x,y,TEXT("FLUJO POR EL INJERTO    /    SIMULACIÓN"),12.1,agua,true,w*.55);
    p.Txt(x+w*.55,y,Num(e.Reloj(),2)+TEXT(" s     ·     ")+Num(m.QPuente)+TEXT(" mL/min"),14.2,m.QPuente<0.?ambar:papel,true,w*.45,2);
    p.Caja(l,t,an,alto,0x071622);
    const double f1=fx(AC::FinLlenado),f2=fx(AC::FinEyeccion);
    p.Caja(f1,t,f2-f1,alto,0x382B32);
    p.Txt(l,y+30.,TEXT("Diástole"),10.9,gris,false,f1-l,1);
    p.Txt(f1,y+30.,TEXT("Sístole"),10.9,ambar,true,f2-f1,1);
    p.Txt(f2,y+30.,TEXT("Diástole"),10.9,gris,false,l+an-f2,1);
    for(int q=-10;q<=60;q+=10){
        if(q>0&&q%20)continue;
        const double z=fy(q);
        p.Linea2(l,z,l+an,z,q==0?0xB5CADD:0x496070,q==0?1.45:1.,q==0?.87f:.5f);
        p.Txt(x,z-8.,Num(q,0),10.5,q==0?papel:gris,q==0,32.,2);
    }
    for(int i=0;i<=4;i++){
        const double u=.25*i,xp=fx(u);
        p.Linea2(xp,t,xp,base,0x7B909C,.9,.31f);
        p.Txt(xp-27.,base+19.,i==4?TEXT("0,95 s"):Num(u*AC::Duracion,2),10.8,gris,false,54.,1);
    }
    for(int i=0;i<CP::N;i++){
        const int k=(i+1)%CP::N;
        const double a=fx(double(i)/CP::N),b=fx(double(i+1)/CP::N);
        if(e.Variante!=1&&i%6<4)p.Linea2(a,fy(e.Referencia.P[i].QPuente),b,fy(e.Referencia.P[k].QPuente),azul,1.95,.83f);
        auto q0=e.Serie.P[i].QPuente,q1=e.Serie.P[k].QPuente;
        if(e.Medida==2&&i%2==0&&(i<double(CP::N)*AC::FinLlenado||i>=double(CP::N)*AC::FinEyeccion)&&q0>0.)
            p.Linea2(a,fy(0.),a,fy(q0),agua,2.5,.18f);
        const double dy=fy(q1)-fy(q0),dx=b-a;
        const double margen=.72/FMath::Max(.01,FMath::Sqrt(dy*dy+dx*dx));
        p.Linea2(a-margen*dx,fy(q0)-margen*dy,b+margen*dx,fy(q1)+margen*dy,q0+q1<0.?ambar:agua,2.6);
    }
    const double xc=fx(e.Fraccion);
    p.Linea2(xc,t-3.,xc,base,papel,1.5);
    Aro(p,xc,fy(m.QPuente),5.6,tinta,5.);
    Aro(p,xc,fy(m.QPuente),5.6,papel,2.4);
    if(control)p.Hit(l,t-8.,an,alto+13.,TEXT("op.var.secuencia"));
    Barra(p,l,base+9.,an,control?TEXT("op.var.secuencia"):TEXT(""),e.Fraccion,agua);
    if(e.Variante==1)p.Txt(x,base+41.,control?TEXT("Arrastrá sobre la curva para seguir un instante en el modelo 3D."):TEXT("Con ajuste de caudal   ·   Vía abierta   ·   66 mmHg y 63 latidos por minuto"),11.3,gris,false,w);
    else{
        p.Txt(x,base+41.,e.Variante==0?TEXT("Continua   /   Sin ajuste"):TEXT("Continua   /   Con compresión"),11.25,agua,true,w*.55);
        p.Txt(x+w*.53,base+41.,TEXT("Discontinua   /   Ajuste de caudal"),11.25,azul,false,w*.47,2);
    }
}


static void Cifras(Pintor& p,const Tabla& e,double x,double y,double w,double h){
    const auto& grupo=e.Publicado();
    const auto& serie=e.Serie;
    const double b=x+.315*w,c=x+.664*w,d=x+.828*w;
    p.Txt(x,y,TEXT("Elegí una medida"),11.4,gris,true,b-x);
    p.Txt(b,y,TEXT("Estudio    ·    n"),11.4,azul,true,c-b);
    p.Txt(c,y,TEXT("Modelo"),11.4,agua,true,d-c,1);
    p.Txt(d,y,TEXT("Diferencia"),11.4,papel,true,x+w-d,2);
    auto fila=[&](int i,const TCHAR* nombre,double q,double sim,const FString& referencia,int precision){
        const double a=y+26.+i*49.;
        const bool marca=e.Medida==i,sobre=Dentro(p,x,a,w,45.);
        p.Caja(x,a,w,45.,marca?0x143742:sobre?0x1B2F41:pizarra);
        if(marca||sobre)p.Caja(x,a,3.,45.,marca?agua:azul);
        p.Txt(x+11.,a+11.,nombre,12.6,marca?agua:papel,marca,b-x-12.);
        p.Txt(b,a+11.,referencia,12.4,azul,true,c-b-3.);
        p.Txt(c,a+11.,Num(sim,precision),14.2,agua,true,d-c,1);
        const double dif=sim-q;
        const FString signo=dif>.005?TEXT("+"):TEXT("");
        p.Txt(d,a+11.,signo+Num(dif,precision),13.6,papel,false,x+w-d-8.,2);
        p.Hit(x,a,w,45.,TEXT("op.estudio.medida.")+FString::FromInt(i));
    };
    const auto mediana=[](double n,double l,double u,int total,int dec){
        return Num(n,dec)+TEXT("  [")+Num(l,dec)+TEXT("–")+Num(u,dec)+TEXT("]   ·   ")+Num(total,0);
    };
    fila(0,TEXT("Caudal  ·  mL/min"),grupo.Q,serie.Media,mediana(grupo.Q,grupo.Q1,grupo.Q3,grupo.Total,0),2);
    fila(1,TEXT("Pulsatilidad  ·  PI"),grupo.PIObs,serie.IndicePI,mediana(grupo.PIObs,grupo.PI1,grupo.PI3,grupo.Total,1),2);
    const FString frac=grupo.MediaDF?Num(grupo.DF,0)+TEXT(" ± ")+Num(grupo.Desvio,1)+TEXT("    ·    ")+Num(grupo.ConFraccion,0):mediana(grupo.DF,grupo.DF1,grupo.DF3,grupo.ConFraccion,0);
    fila(2,TEXT("En diástole  ·  %"),grupo.DF,serie.Diastolica,frac,1);
    p.Txt(x,y+180.,grupo.MediaDF?TEXT("Mediana [mitad central]   ·   En diástole, media ± desviación estándar."):TEXT("Mediana [mitad central]   ·   n indica los injertos con ese dato."),11.4,gris,false,w);
    const TCHAR* nombre[]={TEXT("CAUDAL MEDIO    /    EL PROMEDIO DE UN CICLO"),TEXT("PI    /    QUÉ TAN AMPLIO ES EL PULSO"),TEXT("FRACCIÓN DIASTÓLICA    /    QUÉ PARTE PASA AL RELAJARSE")};
    FString linea;
    if(!e.Medida)linea=TEXT("La media incluye todo el ciclo. El flujo bajo cero resta volumen. La diferencia es el valor del modelo menos el del estudio.");
    if(e.Medida==1)linea=TEXT("Se resta el mínimo al máximo y se divide por la media. En esta curva, (")+Num(serie.Maximo,2)+TEXT(" − (")+Num(serie.Minimo,2)+TEXT(")) / ")+Num(serie.Media,2)+TEXT(" ≈ ")+Num(serie.IndicePI,2)+TEXT(". El PI carece de unidad.");
    if(e.Medida==2)linea=TEXT("Se divide el área turquesa por toda el área sobre cero. La diferencia va en puntos porcentuales. El método del estudio puede variar.");
    Ficha(p,x,y+209.,w,h-209.,nombre[e.Medida],linea,agua,12.55);
}

static void Explicar(Pintor& p,const Tabla& e,double x,double y,double w){
    const TCHAR* txt[]={TEXT("Mantenemos la presión y la frecuencia del ensayo. Para saber cuánto cambia la curva al calibrar, mirá la línea discontinua. Es la del ajuste de caudal."),
        TEXT("Ajustamos dos resistencias a dos medianas de caudal de Halfwerk. Por eso coinciden. Elegí pulsatilidad para comprobar si la misma curva acierta también en esa medida."),
        TEXT("Suponemos que la contracción del músculo expulsa sangre de vasos pequeños. El tramo ámbar bajo cero indica una inversión breve.")};
    const TCHAR* extra[]={TEXT("Sin ajustar las resistencias, el caudal se acerca más al de este registro. La línea discontinua muestra el ajuste que se había hecho con el otro grupo."),
        TEXT("Conservamos el ajuste al cambiar de grupo. El caudal queda 6 mL/min por debajo de la mediana de REQUEST. Comprobá ahora qué cambia al añadir compresión."),
        TEXT("El PI se acerca a la mediana de REQUEST. La fracción diastólica se aleja. Una coincidencia en una de las medidas no confirma el modelo completo.")};
    const TCHAR* pregunta[]={TEXT("¿Qué usamos como punto de partida?"),TEXT("¿Un buen ajuste predice otra medida?"),TEXT("¿Qué pasa si el músculo exprime los vasos?")};
    p.Txt(x,y,pregunta[e.Variante],14.7,agua,true,w);
    p.Parrafo(x,y+29.,w,e.Grupo==2?extra[e.Variante]:txt[e.Variante],13.25,papel,3);
}
} // LecturaDelPulso


void OP::MostrarEstudio(P& p){
    using namespace TintaPuente;
    const auto& e=Estudio;
    const double x=PW+23.,y=PY-PH*.5,w=An-PW-46.,abajo=y+PH;
    const double paso=(w-18.)/3.;
    const bool ext=e.Grupo==2;
    p.Caja(0.,0.,An,y,tinta);
    p.Txt(22.,9.,TEXT("OPERACIÓN    /    INJERTO CORONARIO    ·    COMPARACIÓN DE GRUPOS"),11.7,agua,true,PW-43.);
    p.Txt(22.,36.,ext?TEXT("¿El ajuste sirve en otra población?"):TEXT("¿Puede coincidir la media y fallar la curva?"),20.7,papel,true,PW-43.);
    p.Txt(x,10.,ext?TEXT("LEVINER Y COLS.   /   TABLA 3"):TEXT("HALFWERK Y COLS.   /   TABLA 2"),11.45,azul,true,w-346.);
    p.Boton(x+w-336.,4.,144.,30.,Estado.IsEmpty()?TEXT("Copiar fuente"):Estado,TEXT("op.estudio.copiar"),false,11.3,azul);
    p.Boton(x+w-185.,4.,185.,30.,TEXT("Volver al paso    C"),TEXT("op.estudio.salir"),true,11.9);
    const TCHAR* estados[]={TEXT("Vía interrumpida"),TEXT("Vía abierta"),TEXT("Otro grupo  ·  REQUEST")};
    const TCHAR* variantes[]={TEXT("1    Sin ajuste"),TEXT("2    Ajuste de caudal"),TEXT("3    Con compresión")};
    for(int i=0;i<3;i++){
        p.Boton(x+(paso+9.)*i,39.,paso,38.,estados[i],TEXT("op.estudio.paso.")+FString::FromInt(i),i==e.Grupo,12.3,azul);
    }
    p.Caja(0.,y-1.,An,1.,surco);
    Modelo(p);
    p.Caja(PW,y,An-PW,PH,panel);
    p.Caja(PW,y,1.,PH,surco);
    const double altoCurva=257.+(PH-649.)*.7;
    const double menu=y+altoCurva+22.;
    LecturaDelPulso::Curva(p,e,x,y+13.,w,altoCurva);
    for(int i=0;i<3;i++){
        p.Boton(x+(paso+9.)*i,menu,paso,38.,variantes[i],TEXT("op.estudio.variante.")+FString::FromInt(i),i==e.Variante,12.3);
    }
    LecturaDelPulso::Cifras(p,e,x,menu+56.,w,abajo-menu-65.);
    p.Caja(0.,abajo,An,Al-abajo,tinta);
    p.Caja(0.,abajo,An,1.,surco);
    LecturaDelPulso::Explicar(p,e,22.,abajo+9.,PW-47.);
    const TCHAR* quien[]={TEXT("50 personas   ·   14 recibieron un injerto secuencial"),TEXT("Las mismas 50 personas   ·   Segundo registro"),TEXT("212 injertos simples   ·   193 con fracción diastólica")};
    const TCHAR* detalle[]={TEXT("El aporte nativo se detuvo antes de la unión. En esta fase del modelo toda la sangre llega por el injerto."),
        TEXT("Dos vías alimentan la misma zona. La diferencia entre las medianas del grupo no dice cuánto cambió cada persona."),
        TEXT("Cambia el grupo de referencia. Mantenemos abierta la vía nativa del modelo y conservamos el cálculo anterior.")};
    p.Txt(x,abajo+10.,quien[e.Grupo],13.7,azul,true,w);
    p.Parrafo(x,abajo+38.,w,detalle[e.Grupo],12.95,papel,3);
    const double pie=Al-57.,btn=(PW-65.)*.25;
    auto boton=[&](double a,double ancho,const FString& texto,const FString& cmd,bool sel=false,uint32 color=papel){
        p.Boton(a,pie,ancho,40.,texto,TEXT("op.estudio.")+cmd,sel,12.,color);
    };
    boton(22.,btn,e.Sonda?TEXT("Dos vías    D"):TEXT("Ver sonda    D"),TEXT("detalle"),true);
    boton(29.+btn,btn,e.Pausa?TEXT("Continuar"):TEXT("Pausar"),TEXT("pausa"));
    boton(36.+btn*2.,btn,e.Retroceso>0.?TEXT("Rebobinando"):TEXT("Rebobinar    R"),TEXT("volver"),false,ambar);
    boton(43.+btn*3.,btn,TEXT("Simular aparte    F5"),TEXT("red"),false,azul);
    p.Txt(x,pie+1.,TEXT("Condiciones del modelo    ·    Presión media 66 mmHg    ·    63 latidos/min"),11.8,gris,false,w);
    p.Txt(x,pie+24.,TEXT("Los datos de grupo sirven para estudiar el modelo. No predicen un caso individual."),11.5,ambar,false,w);
}


// La película y la explicación interactiva emplean la misma variante que la lectura libre.
// Conservamos las medianas ya publicadas por el estudio y el reloj de la clase. El alumno
// que abra C recibe una copia sin interferir con la posición reproducible de la narración.
void OP::SincronizarEstudio(double t){
    const bool ext=Es(TEXT("externa"));
    auto& e=Narrado;
    if(!e.Serie.PIValido)e.Empezar(ext);
    const int grupo=ext?2:Local<1.70?0:1;
    const int variante=ext&&Frase==4?0:1;
    e.Elegir(grupo,variante);
    e.Medida=ext?(Frase==3?1:0):(Frase>=5?1:0);
    e.Sonda=ext?Frase<4:Frase>=5;
    const double fase=t*AstraCompararCaudal::Lectura/AstraCompararCaudal::Duracion;
    e.Vueltas=FMath::FloorToDouble(fase);
    e.Fraccion=fase-e.Vueltas;
}

void OP::GraficaNarrada(P& p,double x,double y,double w,double h){
    using namespace TintaPuente;
    const auto& e=Narrado;
    const auto& g=e.Publicado();
    const bool pi=e.Medida==1;
    const bool ext=e.Grupo==2;
    const double alto=h-221.;
    LecturaDelPulso::Curva(p,e,x,y,w,alto,false);
    const double a=y+alto+8.,col=w/3.;
    const FString u=pi?FString():FString(TEXT(" mL/min"));
    const double observado=pi?g.PIObs:g.Q,dato=pi?e.Serie.IndicePI:e.Serie.Media;
    p.Caja(x,a,w,78.,pizarra);
    Dato(p,x+15.,a+10.,col-15.,pi?TEXT("PI   /   Mediana"):TEXT("Caudal   /   Mediana"),Num(observado,pi?1:0)+u,azul,18.2);
    Dato(p,x+col+8.,a+10.,col-8.,pi?TEXT("PI   /   Modelo"):TEXT("Caudal   /   Modelo"),Num(dato,2)+u,agua,18.2);
    Dato(p,x+2.*col,a+10.,col,TEXT("Modelo menos grupo"),Num(dato-observado,2)+u,papel,18.2);
    const TCHAR* rotulo=pi?TEXT("PI    /    DIFERENCIA ENTRE EL MÁXIMO Y EL MÍNIMO, DIVIDIDA POR LA MEDIA"):
        e.Variante==0?TEXT("SE RECUPERAN LAS RESISTENCIAS ORIGINALES"):TEXT("EL MISMO AJUSTE, OTRO GRUPO");
    const FString detalle=pi?(ext?TEXT("El índice mide cuánto varía el caudal respecto a la media. Queda por debajo de la mediana de los injertos sin bomba de este registro."):
        TEXT("Los dos caudales usados para ajustar el modelo concuerdan con sus medianas. La amplitud relativa de la onda sigue siendo menor que la observada. El estudio aporta un resumen de grupo.")):
        e.Variante==0?TEXT("El caudal queda más cerca de 26 al recuperar las resistencias de partida. La línea discontinua conserva el cálculo anterior y los dos trazos comparten escala."):
        TEXT("La calibración previa se hizo con otro grupo de personas. Con la vía abierta, el modelo sigue dando 20. Estas cifras de grupo no predicen la evolución de una persona.");
    Ficha(p,x,a+90.,w,h-alto-98.,rotulo,detalle,ambar,Cine(p)?14.:12.6);
}