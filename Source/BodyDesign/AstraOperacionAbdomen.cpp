#include "AstraOperacionTinta.h"
#include "HAL/PlatformApplicationMisc.h"

using OP=FAstraOperacion;
namespace SalaAbdominal {
using namespace TintaPuente;
namespace AP=AstraPresionAbdominal;
static const TCHAR* const Referencia[]={
    TEXT("https://pmc.ncbi.nlm.nih.gov/articles/PMC7224081/#Tab3"),
    TEXT("https://pmc.ncbi.nlm.nih.gov/articles/PMC7224081/#Tab2"),
    TEXT("https://www.merckmanuals.com/es-us/professional/cuidados-cr%C3%ADticos/insuficiencia-respiratoria-y-ventilaci%C3%B3n-mec%C3%A1nica/generalidades-sobre-la-ventilaci%C3%B3n-mec%C3%A1nica"),
    TEXT("https://www.niddk.nih.gov/health-information/digestive-diseases/dumping-syndrome/symptoms-causes")
};
}

void OP::VisitarAbdomen(A& a){
    if(ClaseAbdomen||Enlace<0||!a.Indice.Contains(TEXT("by_abdomen")))return;
    auto& d=DesdeSala;
    d.Existe=true;d.Explicacion=Demostracion;d.TomaManual=PruebaManual;
    d.Vinculo=ClaseLatido;d.EnMarcha=!a.Pausa;d.Quieto=RedPausa;d.Mantener=MantenerEncuadre;
    d.Indice=a.Actual;d.Plano=Enlace;d.Linea=Frase;d.Fijada=CifraFija;d.RelojAula=a.Tiempo;
    d.Vuelta=VueltaRed;d.Desde=TiempoVuelta;d.Mandos=Previa;d.Inicio=Posicion;
    d.Encuadre=Guardar(a);d.Otra=Alternativa;d.Leyenda=NotaRed;
    d.Actual={Vivo.U,Comparacion.U,Alterado.U,Reloj,RelojRed,Viaje,AntesDeVolver,RedGuardada,FaltaRegistro,SenalAntes,true,CorteRed};
    Derivar(a,TEXT("bypass abdomen"));
}
void OP::RetornarLaboratorio(A& a){
    // La reentrada normal a un capítulo restablece el estado de la guía.
    // Guardamos la copia antes de que Preparar limpie los datos de la visita.
    const auto d=DesdeSala;
    if(!d.Existe||!a.Capitulos.IsValidIndex(d.Indice))return;
    const auto& v=d.Actual;
    const bool sil=a.Silenciar;
    a.Silenciar=true;a.Ver(d.Indice,d.RelojAula);a.Silenciar=sil;
    a.Pausa=!d.EnMarcha;
    Demostracion=d.Explicacion;PruebaManual=d.TomaManual;ClaseLatido=d.Vinculo;
    RedPausa=d.Quieto;Frase=d.Linea;
    Seleccionar(a,d.Plano);CifraFija=d.Fijada;CorteRed=v.Corte;MantenerEncuadre=d.Mantener;
    VueltaRed=d.Vuelta;TiempoVuelta=d.Desde;Previa=d.Mandos;Posicion=d.Inicio;
    Alternativa=d.Otra;NotaRed=d.Leyenda;RedGuardada=v.Comparando;
    FaltaRegistro=v.Sinal;SenalAntes=v.Antes;
    Comparacion=AstraOrganosEnRed::Resolver(v.Copia,ResultadoCiclo);
    Alterado=AstraOrganosEnRed::Resolver(v.Anterior,ResultadoCiclo);
    Recalcular(v.U);Reloj=v.Tiempo;RelojRed=v.Marca;Viaje=v.Viaje;AntesDeVolver=v.Guardado;
    const auto& r=d.Encuadre;
    a.Giro=r.Giro;a.Elevacion=r.Elev;a.Zoom=r.Zoom;Acercar=r.Zoom;
    Pieza=r.Pieza;FocoCM=r.Posicion;Foco=Pieza>=0?1.:0.;Parte=r.Parte;NombreParte=r.NombrePieza;
    a.IniciarVoz();
}
void OP::ProcesarAbdomen(A& a,double dt){
    auto& m=Abdomen;
    const int anterior=m.Vista.Plano;
    if(m.Libre)m.Avanzar(dt);
    else m.Vista=AstraPresionAbdominal::Clase(a.Tiempo,a.Cap().Inicio.GetData(),PlanosAbdomen.GetData(),a.Cap().Duracion);
    if(anterior!=m.Vista.Plano)Seleccionar(a,0);
    Frase=m.Vista.Frase;Reloj=m.Vista.Tiempo;U=m.Vista.Progreso;
    EnRetorno=m.Vista.Regreso;
}
bool OP::MandoAbdomen(A& a,const FString& c,double f){
    auto& m=Abdomen;
    if(c==TEXT("op.volver")||c==TEXT("atras")||c==TEXT("op.red.cerrar")||c==TEXT("op.gas.fuentes")){
        if(m.Fuentes){
            m.Fuentes=false;if(m.VozPrevia&&!m.Libre&&a.Pausa)a.CambiarPausa();
        }else if(c==TEXT("op.gas.fuentes")){
            m.Fuentes=true;m.Copiado=false;if(!m.Libre)m.VozPrevia=!a.Pausa;
            if(!a.Pausa)a.CambiarPausa();
        }else SalirRed(a);
        return true;
    }
    if(m.Fuentes){
        if(c.StartsWith(TEXT("op.gas.enlace."))){
            const int k=FCString::Atoi(*c.Mid(14));
            if(k>=0&&k<4){FPlatformApplicationMisc::ClipboardCopy(SalaAbdominal::Referencia[k]);m.Copiado=true;}
        }
        return true;
    }
    auto explorar=[&](){
        if(!m.Libre){
            m.VozPrevia=!a.Pausa;a.PararVoz();a.Pausa=true;
            m.Anatomia=Frase<7;m.Libre=true;m.Pausa=true;m.TiempoPaso=1.;m.CargaAnterior=m.Vista.Carga;
            m.Vista.Regreso=false;m.Vuelta=-1.;
        }
    };
    auto liberar=[&](){
        const bool seguir=m.VozPrevia;
        m.Libre=false;m.Pausa=false;m.Vuelta=-1.;m.Vista.Regreso=false;
        a.Pausa=!seguir;a.IniciarVoz();
    };
    if(c==TEXT("op.red.tomar")){
        if(m.Libre)liberar();
        else{
            explorar();
            if(Frase==31)m.Repartir(AstraPresionAbdominal::Parte);
        }
    }else if(c==TEXT("op.gas.comparar")||c==TEXT("op.var.mezcla")||c==TEXT("op.gas.aire")||c==TEXT("op.gas.carga")){
        explorar();Seleccionar(a,0);
        m.Repartir(c==TEXT("op.var.mezcla")?f:c==TEXT("op.gas.aire")?0.:c==TEXT("op.gas.carga")?1.:AstraPresionAbdominal::Parte);
    }else if(c.StartsWith(TEXT("op.gas.toma."))){
        explorar();Seleccionar(a,0);m.Elegir(FCString::Atoi(*c.Mid(12)));
    }else if(m.Libre){
        if(c==TEXT("op.red.pausa"))m.Pausa=!m.Pausa;
        else if(c==TEXT("op.red.volver"))m.Rebobinar();
        else if(c==TEXT("op.var.guia")){liberar();a.MoverTiempo(f*a.Cap().Duracion);}
        else if(c==TEXT("op.red.siguiente")||c==TEXT("op.red.anterior")){
            Seleccionar(a,0);m.Elegir((m.Vista.TomaReal+(c==TEXT("op.red.siguiente")?1:3))%4);
        }else return MandoPractica(a,c,f);
    }else return MandoPractica(a,c,f);
    return true;
}



namespace SalaAbdominal {
static void Fase(Pintor& p,const AP::Estado& st,double x,double y,double w,double h,bool tapar=false,bool pareja=false){
    const auto presion=st.Valores();
    const double l=x+37.,ancho=w-50.,top=y+37.,alto=h-69.;
    const double fase=st.Fase().Fase;
    const auto at=[&](double v){return l+v*ancho;};
    const auto ht=[&](double valor){return top+alto*(1.-valor/35.);};
    p.Caja(x,y,w,h,0x08141F);
    p.Txt(x+12.,y+9.,TEXT("PRESIÓN    /    cm H₂O"),11.8,papel,true,w*.4);
    p.Txt(x+w*.4,y+9.,TEXT("Una respiración   ·   curva ilustrativa"),11.5,gris,false,w*.6-14.,2);
    p.Caja(at(.42),top,ancho*.17,alto,0x17313E);
    for(int n:{0,10,20,30}){
        const double k=ht(n);
        p.Caja(l,k,ancho,1.,surco,.81f);p.Txt(x,k-8.,FString::FromInt(n),10.8,gris,false,27.,2);
    }
    const bool comp=st.Modelo||st.TomaReal>0;
    auto linea=[&](AP::Punto z,uint32 color,bool ref){
        const int pasos=168;
        for(int i=0;i<pasos;i++){
            if(ref&&i%4>1)continue;
            const double t=i/double(pasos),k=(i+1)/double(pasos);
            if(tapar&&t>.42)continue;
            p.Linea2(at(t)-.25,ht(AP::Curva(z,t)),at(k)+.25,ht(AP::Curva(z,k)),
                t>fase&&!ref?0x5B91A0:color,ref?1.9:2.9,ref?.88f:1.f);
        }
    };
    if(comp&&!pareja)linea(AP::Registro(0),0x8FA5BD,true);
    linea(presion,agua,false);
    // El ejemplo B conserva el pico de A. Superponer la curva de A en lugar
    // del estado basal al pronunciar ambos valores evita depender de memoria.
    const auto primera=AP::Hipotesis(0.);
    if(pareja)linea(primera,azul,true);
    if(!tapar||fase<.42){
        const double x0=at(fase),y0=ht(AP::Curva(presion,fase));
        p.Caja(x0-1.,top,2.,alto,agua,.32f);
        Punto(p,x0,y0,papel,3.9);
    }
    const double pico=ht(presion.Pico),meseta=ht(presion.Meseta);
    Punto(p,at(.42),pico,ambar,3.7);
    p.Txt(l,FMath::Max(top-9.,pico-19.),TEXT("Pico  ")+Num(presion.Pico),13.3,ambar,true,ancho*.395,2);
    if(!tapar){
        p.Linea2(at(.46),meseta,at(.59),meseta,agua,3.1);
        if(pareja){
            const double aY=ht(primera.Meseta);
            Punto(p,at(.519),aY,azul,3.);
            p.Linea2(at(.519),aY,at(.519),ht(14.),azul,1.5);
            p.Linea2(at(.519),ht(14.),at(.482),ht(14.),azul,1.5);
            p.Txt(l,ht(14.)-10.,TEXT("1.ª meseta  ")+Num(primera.Meseta),13.,azul,true,ancho*.47,2);
            p.Txt(at(.615),meseta-10.,TEXT("2.ª meseta  ")+Num(presion.Meseta),13.,agua,true,ancho*.38);
        }else{
            p.Txt(at(.615),meseta-10.,TEXT("Meseta  ")+Num(presion.Meseta),13.2,agua,true,ancho*.38);
            if(comp)p.Txt(at(.666),ht(13.),TEXT("···    Toma inicial"),11.2,gris,true,ancho*.32);
        }
    }else p.Txt(at(.6),ht(22.),TEXT("¿Y en la pausa?"),15.,ambar,true,ancho*.385);
    const double pie=ht(0.)+6.;
    p.Txt(l,pie,TEXT("Entra aire"),11.6,fase<.42?agua:gris,true,ancho*.41,1);
    p.Txt(at(.421),pie,TEXT("Pausa"),11.6,fase>=.42&&fase<.59?agua:gris,true,ancho*.169,1);
    p.Txt(at(.595),pie,TEXT("Sale aire"),11.6,fase>=.59?agua:gris,true,ancho*.405,1);
}

static void Medias(Pintor& p,const AP::Estado& st,double x,double y,double w,double h,bool gas){
    // Distancias iguales solo para comparación de categorías. Sin interpolar medidas.
    p.Caja(x,y,w,h,0x08141F);
    const double l=x+40.,ancho=w-53.,pie=y+h-33.,alto=h-97.;
    const double max=gas?60.:40.;
    const double col=ancho/4.;
    p.Txt(x+12.,y+10.,gas?TEXT("SANGRE ARTERIAL    /    mmHg"):TEXT("VÍA AÉREA    /    cm H₂O"),11.5,papel,true,w*.49);
    p.Txt(x+w*.5,y+10.,TEXT("Media y desviación estándar"),11.4,gris,false,w*.5-15.,2);
    p.Txt(l,y+32.,gas?TEXT("Presión parcial de CO₂"):TEXT("Pico"),12.,ambar,true,ancho*.44);
    if(!gas)p.Txt(l+56.,y+32.,TEXT("Meseta"),12.,agua,true,ancho*.25);
    p.Txt(x+w*.47,y+32.,TEXT("Intervalos de tiempo distintos"),11.1,tenue,false,w*.53-15.,2);
    for(int n=0;n<=4;n++){
        const double a=pie-alto*n*.25;
        p.Caja(l,a,ancho,1.,surco);
        p.Txt(x,a-8.,Num(n*max*.25,0),10.5,gris,false,29.,2);
    }
    for(int i=0;i<4;i++){
        const double c=l+(i+.5)*col;
        const bool marca=st.TomaReal==i;
        if(marca)p.Caja(c-col*.465,y+58.,col*.93,h-64.,0x1A3948,.48f);
        auto dato=[&](AP::Medida m,double abscisa,uint32 color){
            const double a=pie-alto*m.Media/max,d=alto*m.Dispersion/max;
            p.Caja(abscisa-1.15,a-d,2.3,d*2.,color);
            for(double q:{a-d,a+d})p.Caja(abscisa-6.,q-1.,12.,2.,color);
            Punto(p,abscisa,a,color,4.8);
            if(marca)p.Txt(abscisa-24.,a-d-22.,Num(m.Media),11.8,color,true,48.,1);
        };
        const auto& z=AP::Datos[i];
        if(gas)dato(z.CO2,c,ambar);
        else{dato(z.Pico,c-.19*col,ambar);dato(z.Meseta,c+.19*col,agua);}
        const TCHAR* nombre[]={TEXT("Inicial"),TEXT("Con gas"),TEXT("Retiro +5 min"),TEXT("Retiro +15 min")};
        p.Txt(c-col*.5,pie+7.,nombre[i],11.5,marca?papel:gris,true,col,1);
    }
}

static void Lectura(Pintor& p,const AP::Estado& st,double x,double y,double w,bool tapar){
    const auto& z=AP::Datos[st.TomaReal];
    const auto m=st.Valores();
    const double c=(w-16.)/3.;
    auto medir=[&](int n,const TCHAR* k,double valor,double disp,const TCHAR* unidad,uint32 col){
        const double l=x+(c+8.)*n;
        p.Caja(l,y,c,78.,pizarra);p.Caja(l,y,2.,78.,col);
        p.Txt(l+11.,y+8.,k,11.6,col,true,c-19.);
        p.Txt(l+11.,y+27.,tapar&&n>0?FString(TEXT("¿?")):Num(valor),19.6,papel,true,c*.49);
        if(disp>0.&&!(tapar&&n>0))p.Txt(l+11.+c*.46,y+34.,TEXT("± ")+Num(disp),12.4,gris,true,c*.46-14.);
        p.Txt(l+11.,y+55.,unidad,11.,gris,false,c-20.);
    };
    medir(0,TEXT("Pico"),m.Pico,st.Modelo?0.:z.Pico.Dispersion,TEXT("cm H₂O"),ambar);
    medir(1,TEXT("Meseta"),m.Meseta,st.Modelo?0.:z.Meseta.Dispersion,TEXT("cm H₂O"),agua);
    if(st.Modelo||(st.Frase>=12&&st.Frase<=23&&st.Frase!=22&&st.Plano!=4))
        medir(2,TEXT("Pico − meseta"),m.Salto(),0.,TEXT("cm H₂O"),azul);
    else medir(2,TEXT("CO₂ arterial"),z.CO2.Media,z.CO2.Dispersion,TEXT("mmHg"),azul);
}


}

namespace SalaAula {
using namespace TintaPuente;
namespace AP=AstraPresionAbdominal;

static void Situar(Pintor& p,const AP::Estado& z,double x,double y,double w,double h){
    const int foco=z.Frase<=1?0:z.Frase==2?1:z.Frase<=4?2:z.Frase==5?1:3;
    const double a=FMath::Min(w*.425,h*.64);
    const double l=x+8.,base=y+20.,alto=FMath::Min(h-35.,a*1.42);
    const double b=base+.54*alto;
    const double iz=l+.5*a;
    const double xx=x+a+16.,ww=w-a-17.;
    p.Caja(x,y,a+8.,h,0x071420);
    p.Txt(l,y+13.,TEXT("PERFIL ESQUEMÁTICO"),11.3,tenue,true,a-10.,1);
    const double pulso=z.Fase().Expansion;
    auto cupula=[&](double u,double carga,double f){return b+alto*(.184*(u*u)-.125*carga+.06*f);};
    // Esquema de un solo lado. Se comparte la fase de la toma 3D para
    // distinguir el ciclo respiratorio del desplazamiento de la cúpula.
    constexpr int n=100;
    const double paso=a*.68/n;
    for(int i=0;i<n;i++){
        const double u=-1.+2.*(i+.5)/n;
        const double abscisa=iz+.34*a*u;
        const double techo=base+alto*(.141+.172*u*u+.018*FMath::Sin(u*4.));
        const double dl=cupula(u,z.Carga,pulso);
        const double limite=FMath::Max(0.,1.-FMath::Pow(FMath::Abs(u),2.45));
        const double k=FMath::Sqrt(limite);
        const double y0=techo+(1.-k)*(dl-techo)*.51;
        const double y1=dl-7.-(dl-techo)*(1.-k)*.49;
        if(y1>y0)p.Caja(abscisa,y0,paso+1.,y1-y0,foco==3?0x4E938E:0x245967);
        const double gas=FMath::Max(0.,.162*alto*z.Carga*k);
        if(gas>.01)p.Caja(abscisa,dl+4.,paso+.3,gas,0x4C6179,.96f);
    }
    for(int i=0;i<48;i++){
        const double u=i/24.-1.,t=(i+1)/24.-1.;
        const double a0=iz+.34*a*u,a1=iz+.34*a*t;
        if(i%4<2&&z.Carga>.07)p.Linea2(a0,cupula(u,0.,pulso),a1,cupula(t,0.,pulso),gris,1.8,.76f);
        p.Linea2(a0-.34,cupula(u,z.Carga,pulso),a1+.34,cupula(t,z.Carga,pulso),ambar,4.7);
    }
    // Contorno gástrico en perfil a modo de localizador, sin escala cuantitativa.
    for(int i=0;i<66;i++){
        const double f=double(i)/65.,d=2.*f-1.;
        const double radio=.183*a*FMath::Sqrt(FMath::Max(0.,1.-d*d))*(.89+.16*d);
        const double c=iz+a*(.066-.043*d+.025*FMath::Cos(4.*d));
        const double yy=b+alto*(.109+.22*f);
        p.Caja(c-radio,yy,2.*radio,alto*.22/65.+.7,foco==0?0xBF6353:0x87483E);
    }
    p.Txt(l,base+.287*alto,TEXT("Pulmón"),13.6,papel,true,a,1);
    p.Txt(l,b+.199*alto,TEXT("Estómago"),12.5,papel,true,a,1);
    if(z.Carga>.11){
        Flecha(p,V2(iz-.267*a,b+.104*alto),V2(iz-.267*a,cupula(-.78,z.Carga,pulso)+7.),ambar,2.6,7.);
        p.Txt(l+4.,y+h-36.,TEXT("···    Posición sin gas"),11.6,gris,true,a-8.,1);
    }else p.Txt(l+4.,y+h-36.,TEXT("Una cúpula del diafragma"),11.5,ambar,true,a-8.,1);
    const TCHAR* rot[]={TEXT("Estómago"),TEXT("Diafragma"),TEXT("Cavidad peritoneal"),TEXT("Base del pulmón")};
    const TCHAR* detalle[]={
        TEXT("Está bajo la cúpula izquierda. El esófago la cruza para llegar a él."),
        TEXT("Separa el tórax del abdomen. Su forma cambia al respirar."),
        TEXT("El gas crea espacio de trabajo por fuera de los órganos."),
        TEXT("Una carga en el abdomen cambia las condiciones de expansión del tórax.")};
    static constexpr int orden[]={3,1,2,0};
    const double pasoY=h/4.;
    for(int k=0;k<4;k++){
        const int j=orden[k];const bool activo=j==foco;
        const double t=y+pasoY*k;
        p.Caja(xx,t,ww,pasoY-5.,activo?0x173345:pizarra);
        p.Caja(xx,t,activo?4.:2.,pasoY-5.,activo?ambar:surco);
        p.Txt(xx+14.,t+12.,rot[j],14.7,activo?ambar:papel,true,ww-23.);
        p.Parrafo(xx+14.,t+37.,ww-28.,detalle[j],13.1,activo?papel:gris,3);
    }
}

static void CompararForma(Pintor& p,double x,double y,double w,double h,bool reducido,double t){
    p.Caja(x,y,w,h,0x08141F);
    const double a=FMath::Min((h-93.)/1.36,w*.86);
    const double iz=x+(w-a)*.5,b=y+49.+(h-93.-1.36*a)*.5;
    const uint32 col=reducido?ambar:agua;
    p.Txt(x+8.,y+14.,reducido?TEXT("Después de la manga"):TEXT("Referencia anatómica"),14.,col,true,w-16.,1);
    // Silueta conceptual propia. Trayecto común esófago, bolsa y duodeno.
    auto centro=[&](double u){
        const double s=FMath::Sin(u*UE_DOUBLE_PI);
        return V2(iz+a*(.52+.127*s-.225*u*u),b+a*(.17+.87*u));
    };
    auto radio=[&](double u){
        const double volumen=FMath::Pow(FMath::Max(0.,FMath::Sin(UE_DOUBLE_PI*FMath::Pow(u,.715))),.7);
        return a*(.073+volumen*(reducido?.026:.195));
    };

    auto organo=[&](uint32 capa,double adicional){
        const V2 entrada=centro(0.),salida=centro(1.);
        p.Linea2(entrada.X,b,entrada.X,entrada.Y+4.,capa,2.*(a*.073+adicional));
        V2 v=salida;
        for(int i=1;i<=18;i++){
            const double f=i/18.;
            const V2 sig=salida+V2(a*(-.16*FMath::Sin(f*2.59)),a*(.24*f));
            p.Linea2(v.X,v.Y,sig.X,sig.Y,capa,2.*(a*.071+adicional));v=sig;
        }
        for(int i=0;i<=104;i++){
            const double f=i/104.;const V2 c=centro(f);const double r=radio(f)+adicional;
            p.Caja(c.X-r,c.Y-a*.005,2.*r,a*.012,capa);
        }
    };
    organo(0xC4745A,a*.011);organo(0x6C302B,0.);
    for(int i=0;i<3;i++){
        const double u=t/5.+.283*i,f=u-std::floor(u);
        const V2 c=centro(f);
        Punto(p,c.X,c.Y,col,FMath::Min(4.,a*.032));
    }
    p.Txt(x+6.,y+h-36.,reducido?TEXT("Trayecto más estrecho"):TEXT("Reservorio gástrico"),12.,papel,true,w-12.,1);
}
static void Despues(Pintor& p,double x,double y,double w,double h,double t){
    Franja(p,x,y,w,TEXT("DESPUÉS DE LA OPERACIÓN"),TEXT("Otro momento"));
    CompararForma(p,x,y+42.,w*.5-4.,h-101.,false,t);
    CompararForma(p,x+w*.5+4.,y+42.,w*.5-4.,h-101.,true,t);
    p.Parrafo(x+3.,y+h-46.,w-6.,TEXT("Esquema de forma. Las marcas indican la dirección del alimento. No expresan velocidad ni predicen síntomas."),12.8,gris,2);
}
}


namespace SalaAbdominal {
static const TCHAR* Nombres[]={TEXT("Inicio"),TEXT("Con gas"),TEXT("Retiro +5 min"),TEXT("Retiro +15 min")};
static const TCHAR* Momento[]={
    TEXT("10 minutos después de la inducción anestésica"),
    TEXT("10 minutos después de crear el neumoperitoneo"),
    TEXT("5 minutos después de retirar el gas del abdomen"),
    TEXT("15 minutos después de retirar el gas del abdomen")
};
static void Navegar(Pintor& p,const AP::Estado& z,double x,double y,double w,bool cine){
    const double c=(w-24.)*.25;
    for(int j=0;j<4;j++){
        const bool activo=!z.Modelo&&z.TomaReal==j;
        const double a=x+(c+8.)*j;
        p.Caja(a,y,c,37.,activo?0x174041:pizarra);
        if(activo)p.Caja(a,y+34.,c,3.,agua);
        p.Txt(a+4.,y+9.,Nombres[j],12.3,activo?agua:gris,true,c-8.,1);
        if(!cine)p.Hit(a,y,c,37.,TEXT("op.gas.toma.")+FString::FromInt(j));
    }
}

static void Fuentes(Pintor& p,double ancho,double alto,bool copiado){
    p.A.Areas.Reset();
    p.Caja(0.,0.,ancho,alto,0x01060D,.84f);
    p.Hit(0.,0.,ancho,alto,TEXT("op.gas.fuentes"));
    constexpr double w=1060.,h=646.;
    const double x=.5*(ancho-w),y=.5*(alto-h);
    p.Caja(x,y,w,h,panel);p.Caja(x,y,4.,h,agua);
    Cabecera(p,x+37.,y+31.,w-312.,TEXT("ABDOMEN Y RESPIRACIÓN    /    QUÉ SE MIDIÓ"),TEXT("Cuatro momentos durante una gastrectomía en manga"));
    p.Boton(x+w-215.,y+28.,178.,44.,TEXT("Volver    Esc"),TEXT("op.gas.fuentes"),true,13.);
    const TCHAR* nom[]={
        TEXT("01    /    Estudio de Sümer y colaboradores   ·   Obesity Surgery   ·   Tabla 3"),
        TEXT("02    /    Mismo estudio   ·   Tabla 2"),
        TEXT("03    /    Manual Merck para profesionales   ·   Ventilación mecánica"),
        TEXT("04    /    NIDDK   ·   Vaciamiento gástrico rápido")};
    const TCHAR* nota[]={
        TEXT("Pico y meseta del grupo de control. Las barras muestran una desviación estándar a cada lado de la media. No son límites individuales ni objetivos de ventilación."),
        TEXT("Presión arterial de CO₂. Se comparan las mismas cuatro tomas. No se infiere absorción solo de este valor. La quinta toma, ya en recuperación, queda fuera de este panel."),
        TEXT("El ejemplo separa la presión que aparece durante el flujo y la presión de meseta. Supone ventilación pasiva, igual flujo, igual volumen e igual presión total al final de la espiración."),
        TEXT("Después de comer pueden aparecer síntomas en algunas personas operadas del estómago. Este ejemplo de otro momento no forma parte de los resultados del estudio.")};
    for(int i=0;i<4;i++){
        const double t=y+94.+i*116.;
        p.Caja(x+37.,t,w-74.,1.,surco);
        p.Txt(x+38.,t+14.,nom[i],14.6,agua,true,w-275.);
        p.Parrafo(x+38.,t+43.,w-275.,nota[i],13.6,papel,3);
        p.Boton(x+w-199.,t+31.,161.,44.,TEXT("Copiar enlace"),TEXT("op.gas.enlace.")+FString::FromInt(i),false,12.6,azul);
    }
    p.Txt(x+37.,y+h-65.,TEXT("Atlas    /    BodyParts3D, DBCLS   ·   CC BY 4.0    /    Adaptación gráfica de Anatomy Astra"),12.2,gris,false,w-90.);
    p.Txt(x+37.,y+h-38.,copiado?TEXT("Enlace copiado"):TEXT("La posición de la cúpula y la curva por ciclo son ilustraciones. Los promedios proceden del estudio."),12.5,ambar,true,w-86.);
}

static void Ensayar(Pintor& p,const AP::Estado& st,double x,double y,double w,bool manual){
    const auto r=st.Valores();
    const double columna=(w-16.)/3.;
    if(manual){
        p.Boton(x,y,columna,33.,TEXT("Solo resistencia"),TEXT("op.gas.aire"),st.Mezcla<.001&&st.Aumento>.999,12.1,azul);
        p.Boton(x+columna+8.,y,columna,33.,TEXT("Como las medias"),TEXT("op.gas.comparar"),FMath::Abs(st.Mezcla-AP::Parte)<.002&&st.Aumento>.999,12.1,gris);
        p.Boton(x+2.*columna+16.,y,columna,33.,TEXT("Solo carga elástica"),TEXT("op.gas.carga"),st.Mezcla>.999&&st.Aumento>.999,12.1,ambar);
        Barra(p,x+7.,y+54.,w-14.,TEXT("op.var.mezcla"),st.Mezcla,agua);
    }else{
        p.Txt(x,y+1.,TEXT("CÓMO SE REPARTE EL AUMENTO DEL PICO"),11.5,gris,true,w);
        const double z=st.Aumento*(w-2.);
        p.Caja(x,y+36.,w,9.,surco);
        if(z>0.){
            if(st.Mezcla<1.)p.Caja(x,y+36.,z*(1.-st.Mezcla),9.,azul);
            if(st.Mezcla>0.)p.Caja(x+w-z*st.Mezcla,y+36.,z*st.Mezcla,9.,ambar);
        }
    }
    p.Txt(x,y+70.,TEXT("Por flujo   +")+Num(r.Salto()-AP::Registro(0).Salto())+TEXT(" cm H₂O"),12.6,azul,true,w*.49);
    p.Txt(x+w*.45,y+70.,TEXT("Por carga elástica   +")+Num(r.Meseta-AP::Registro(0).Meseta)+TEXT(" cm H₂O"),12.6,ambar,true,w*.55,2);
}
}

void OP::PintarAbdomen(P& p){
    using namespace TintaPuente;
    namespace SA=SalaAbdominal;
    const bool cine=Cine(p);
    auto& a=p.A;
    const auto& m=Abdomen;const auto& z=m.Vista;
    if(!cine&&Meseta.Activa()){MesetaEnPantalla(p);return;}
    const auto& cap=a.Cap();
    const bool manual=m.Libre,sim=z.Modelo;
    const bool primer=manual?m.Anatomia:Frase<7,final=!manual&&Frase==30;
    const bool gas=!manual&&(Frase==25||Frase==26);
    const bool medias=!sim&&(manual||gas||Frase>=27||Frase==7||Frase==24);
    const uint32 color=sim?ambar:agua;
    const double arriba=PY-.5*PH,abajo=PY+.5*PH,x=PW+21.,y=arriba+16.,w=An-PW-42.;
    const FString titulo=manual&&!primer?(sim?FString(TEXT("Un pico, dos explicaciones")):FString(SA::Momento[z.TomaReal])):TituloAbdominal[Frase];
    p.Caja(0.,0.,An,arriba,tinta);
    p.Txt(22.,10.,TEXT("OPERACIÓN    /    CONEXIONES    /    ESTÓMAGO Y PULMÓN"),11.4,agua,true,PW-40.);
    p.Txt(22.,33.,titulo,20.4,papel,true,PW-40.);
    p.Txt(x,11.,manual?FString(TEXT("EXPLORACIÓN LIBRE")):TEXT("CIRUGÍA GÁSTRICA    /    ")+Dig(Frase+1)+TEXT("    DE    ")+Dig(cap.Frases.Num()),11.5,color,true,w-186.);
    if(!cine&&!Q.Nodos.IsEmpty())p.Boton(PW-216.,4.,192.,35.,Q.Regreso>=0.?TEXT("Volver a la clase    Q"):TEXT("Ver el quirófano    Q"),TEXT("op.quirofano"),false,12.,ambar);
    if(!cine)p.Boton(x+w-180.,4.,180.,30.,TEXT("Practicar    F8"),TEXT("op.meseta"),false,12.,ambar);
    else p.Txt(x+w-180.,11.,TEXT("ANATOMY    /    ASTRA"),11.,tenue,true,180.,2);
    p.Txt(x,34.,sim?TEXT("Hipótesis mecánica   ·   sin paciente individual"):primer?TEXT("Atlas 3D   ·   relaciones anatómicas"):final?TEXT("Una pregunta para el seguimiento"):TEXT("Sümer y cols.   ·   Grupo de control   ·   30 personas"),13.,gris,false,w);
    Modelo(p);
    p.Caja(PW,arriba,An-PW,PH,panel);p.Caja(PW,arriba,1.,PH,surco);
    p.Caja(0.,arriba-1.,An,1.,surco);
    const double fichaY=abajo-(cine?132.:119.);
    const double pie=fichaY-17.;
    if(primer){
        Franja(p,x,y,w,TEXT("DE ABAJO HACIA ARRIBA"),TEXT("Relaciones"));
        SalaAula::Situar(p,z,x,y+42.,w,pie-y-42.);
    }else if(final){
        SalaAula::Despues(p,x,y,w,pie-y,z.Tiempo);
    }else{
        const bool pasando=!manual&&((Frase==10&&z.TomaReal==0)||(Frase==27&&z.TomaReal==1)||(Frase==15&&z.Carga>.001));
        const TCHAR* etapa=Frase==27?TEXT("Retiro del gas   /   aún se muestra T2"):Frase==15?TEXT("Volvemos a la primera medición"):TEXT("Insuflación   /   aún se muestra T1");
        Franja(p,x,y,w,sim?FString(TEXT("ENSAYO  /  MISMO VOLUMEN Y MISMO FLUJO")):pasando?FString(etapa):FString(SA::Momento[z.TomaReal]),
            sim?FString(TEXT("Aumento  +"))+Num(z.Aumento*AstraPresionAbdominal::Cambio)+TEXT(" cm H₂O"):FString(TEXT("Media ± DE")),color);
        SA::Navegar(p,z,x,y+38.,w,cine);
        const bool tapar=!manual&&Frase==11;
        SA::Lectura(p,z,x,y+88.,w,tapar);
        const double grafY=y+179.,grafH=pie-grafY-(sim?104.:59.);
        if(medias)SA::Medias(p,z,x,grafY,w,grafH,gas);
        else SA::Fase(p,z,x,grafY,w,grafH,tapar,!manual&&sim&&Frase==21);
        const double base=grafY+grafH+11.;
        if(sim)SA::Ensayar(p,z,x,base,w,manual);
        else{
            const FString nota=gas?FString(TEXT("La presión del CO₂ en la sangre y la presión del aire son señales distintas.")):
                Frase<=11&&!manual?FString(TEXT("La referencia se obtuvo con ventilación mecánica.")):FString(TEXT("Los puntos corresponden al grupo de control publicado."));
            if(cine)p.Parrafo(x+1.,base+7.,w-2.,nota,13.3,gris,2);
            else{
                p.Parrafo(x,base+1.,w-220.,TEXT("Compará las cuatro tomas o probá dos causas posibles para un mismo pico."),12.2,gris,2);
                p.Boton(x+w-209.,base,209.,39.,TEXT("Ensayar el mismo pico"),TEXT("op.gas.comparar"),false,12.6,ambar);
            }
        }
    }
    const FString pista=manual&&!primer?(sim?FString(TEXT("DISEÑÁ UNA COMPARACIÓN")):FString(TEXT("LEER UNA MEDICIÓN"))):TituloAbdominal[Frase].ToUpper();
    const FString detalle=manual&&!primer?(sim?(z.Aumento<.999?
        FString(TEXT("Volvimos al punto de partida. Mové el control para crear dos situaciones con el mismo pico y distinta presión de meseta.")):
        FString(TEXT("Al mover el control, el pico permanece en 30,3. Observá cuánto cambia la meseta y cuánto cambia la separación entre las dos presiones."))):
        FString(TEXT("Cada barra va desde una desviación estándar por debajo de la media hasta una por encima. Es variación entre personas en ese momento."))):TextoAbdominal[Frase];
    Ficha(p,x,fichaY,w,abajo-fichaY-14.,pista,detalle,color,cine?16.:14.8);
    p.Caja(0.,abajo,An,Al-abajo,tinta);p.Caja(0.,abajo,An,1.,surco);
    const FString s=manual&&primer?FString(TEXT("Activá la respiración o girá el modelo. Al elegir una toma podés revisar las mediciones del estudio.")):manual?(z.Regreso?FString(TEXT("Recuperamos el punto de partida.")):
        sim?FString(TEXT("Las hipótesis suponen ventilación pasiva e igual presión de partida. Las cifras del ensayo no son valores objetivo.")):
        FString(TEXT("Medias de grupo. La recreación anatómica muestra la dirección de la carga, sin estimar una distancia."))):cap.Frases[Frase];
    const double tam=cine?17.:15.8,ancho=An-104.;
    const bool dos=p.Mide(s,tam)>ancho-8.;
    p.Parrafo(52.,abajo+(cine?(dos?13.:28.):(dos?9.:21.)),ancho,s,tam,papel,2,true);
    const double pos=FMath::Clamp(a.Tiempo/cap.Duracion,0.,1.);
    if(cine){p.Caja(0.,Al-3.,An*pos,3.,color);return;}
    p.Txt(23.,Al-95.,Tiempo(a.Tiempo),12.,papel,true);
    p.Txt(An-88.,Al-95.,Tiempo(cap.Duracion),12.,gris,true,66.,2);
    Barra(p,95.,Al-83.,An-190.,TEXT("op.var.guia"),pos,color);
    for(double t0:cap.Inicio)if(t0>0.&&FMath::Abs(t0/cap.Duracion-pos)>.009)p.Caja(94.+(An-190.)*t0/cap.Duracion,Al-88.,2.,10.,gris);
    const double k=(An-44.-5.*9.)/6.;
    auto tecla=[&](int j,const FString& et,const FString& id,bool act=false,uint32 col=papel){
        p.Boton(22.+(k+9.)*j,Al-61.,k,43.,et,TEXT("op.red.")+id,act,12.5,col);
    };
    tecla(0,TEXT("Volver    F7"),TEXT("cerrar"));
    tecla(1,manual?TEXT("Toma anterior"):TEXT("Frase anterior"),TEXT("anterior"));
    tecla(2,manual?(m.Pausa?TEXT("Ver respiración"):TEXT("Pausar respiración")):(a.Pausa?TEXT("Continuar"):TEXT("Pausa")),TEXT("pausa"));
    tecla(3,manual?TEXT("Toma siguiente"):TEXT("Frase siguiente"),TEXT("siguiente"));
    tecla(4,manual?TEXT("Rebobinar    R"):TEXT("Repetir    R"),TEXT("volver"),false,ambar);
    tecla(5,manual?TEXT("Volver a la frase"):TEXT("Explorar este instante"),TEXT("tomar"),true);
    if(m.Fuentes)SA::Fuentes(p,An,Al,m.Copiado);
}



// Una vista de estudio sobre la misma geometría y la misma curva. Se ocultan
// las lecturas de la pausa hasta que el estudiante elige una hipótesis.
bool OP::PreguntarEnAbdomen(A& a,const FString& accion){
    auto& m=Abdomen;
    if(m.Fuentes)return false;
    auto preparar=[&](int caso){
        Seleccionar(a,0);
        Meseta.Caso=caso;Meseta.Eleccion=-1;
        m.Repartir(double(caso));m.Pausa=false;m.Vista.Tiempo=0.;
    };
    if(accion==TEXT("op.meseta")&&!Meseta.Activa()){
        Meseta.Anterior=m;Meseta.Encuadre=Guardar(a);Meseta.Mantener=MantenerEncuadre;
        if(!m.Libre)MandoAbdomen(a,TEXT("op.red.tomar"),0.);
        preparar(0);
        return true;
    }
    if(!Meseta.Activa())return false;
    if(accion==TEXT("op.meseta")||accion==TEXT("op.red.cerrar")||accion==TEXT("op.volver")||accion==TEXT("atras")){
        const auto& r=Meseta.Encuadre;
        m=Meseta.Anterior;
        Seleccionar(a,0);MantenerEncuadre=Meseta.Mantener;
        a.Giro=r.Giro;a.Elevacion=r.Elev;a.Zoom=r.Zoom;Acercar=r.Zoom;
        Pieza=r.Pieza;FocoCM=r.Posicion;Foco=Pieza>=0?1.:0.;Parte=r.Parte;NombreParte=r.NombrePieza;
        Frase=m.Vista.Frase;Reloj=m.Vista.Tiempo;U=m.Vista.Progreso;EnRetorno=m.Vista.Regreso;
        a.Pausa=r.Pausa;
        if(!m.Libre&&!a.Pausa)a.IniciarVoz();
        Meseta={};
        return true;
    }
    if(accion==TEXT("op.gas.fuentes")||accion==TEXT("op.rotulos")||accion==TEXT("op.centrar")||
       accion==TEXT("zoom+")||accion==TEXT("zoom-")||accion.StartsWith(TEXT("op.pieza.")))return false;
    if(accion==TEXT("op.meseta.otra")||accion==TEXT("op.red.siguiente")||accion==TEXT("op.red.anterior")){
        preparar(1-Meseta.Caso);return true;
    }
    if(m.Vuelta>=0.)return true;
    if(accion==TEXT("op.meseta.repetir"))preparar(Meseta.Caso);
    else if(accion==TEXT("op.red.volver")){
        if(m.Vista.Aumento>.99){m.Rebobinar();Meseta.Eleccion=-1;}
        else preparar(Meseta.Caso);
    }else if(accion==TEXT("op.red.pausa"))m.Pausa=!m.Pausa;
    else if(!Meseta.Respondida()&&m.Vista.Aumento>.99&&(accion==TEXT("op.meseta.0")||accion==TEXT("op.meseta.1"))){
        Meseta.Eleccion=accion.EndsWith(TEXT("1"))?1:0;
        // Al revelar el dato, dejamos la marca dentro de la pausa para que
        // ambas hipótesis se comparen en la misma fase de la respiración.
        m.Vista.Tiempo=4.5*.51;m.Pausa=true;
    }
    return true;
}
void OP::MesetaEnPantalla(P& p){
    using namespace TintaPuente;
    namespace SA=SalaAbdominal;
    namespace G=AstraPresionAbdominal;
    const auto& m=Abdomen;const auto& z=m.Vista;
    const auto base=G::Registro(0),h0=G::Hipotesis(0.),h1=G::Hipotesis(1.),valor=z.Valores();
    const bool retorno=m.Vuelta>=0.,inicial=!retorno&&z.Aumento<.001;
    const bool responde=Meseta.Respondida(),ocultar=!inicial&&!retorno&&!responde;
    const bool coincide=Meseta.Eleccion==(valor.Meseta>base.Meseta+.01?1:0);
    const bool carga=Meseta.Caso==1;
    const double arriba=PY-.5*PH,abajo=PY+.5*PH,x=PW+21.,y=arriba+16.,w=An-PW-42.;
    p.Caja(0.,0.,An,arriba,tinta);
    p.Txt(22.,10.,TEXT("OPERACIÓN    /    ESTÓMAGO Y PULMÓN     ·     SIMULACIÓN"),11.4,agua,true,PW-40.);
    p.Txt(22.,33.,TEXT("¿Cuánto queda al detenerse el flujo?"),20.1,papel,true,PW-40.);
    p.Txt(x,10.,carga?TEXT("PRÁCTICA    02 / 02"):TEXT("PRÁCTICA    01 / 02"),12.,ambar,true,w-210.);
    p.Boton(x+w-201.,6.,201.,31.,TEXT("Volver al instante    F8"),TEXT("op.meseta"),true,12.3,agua);
    p.Txt(x,39.,carga?TEXT("Cuesta más expandir el tórax y el pulmón"):TEXT("El aire encuentra más resistencia al pasar"),15.,papel,true,w);
    Modelo(p);
    p.Caja(PW,arriba,An-PW,PH,panel);p.Caja(PW,arriba,1.,PH,surco);p.Caja(0.,arriba-1.,An,1.,surco);
    Franja(p,x,y,w,TEXT("MISMO VOLUMEN Y FLUJO DE ENTRADA"),TEXT("Presión en cm H₂O"),ambar);
    p.Txt(x+1.,y+42.,TEXT("Antes del cambio     ·     pico  ")+Num(base.Pico)+TEXT("     ·     meseta  ")+Num(base.Meseta)+TEXT("     ·     diferencia  ")+Num(base.Salto()),12.7,gris,true,w-1.);
    SA::Lectura(p,z,x,y+71.,w,ocultar);
    const double yGraf=y+163.,fin=abajo-213.;
    SA::Fase(p,z,x,yGraf,w,fin-yGraf-12.,ocultar);
    if(ocultar){
        p.Txt(x,fin,TEXT("Elegí la meseta que esperás durante la pausa"),14.3,agua,true,w);
        const double col=(w-11.)*.5;
        p.Boton(x,fin+29.,col,46.,TEXT("1    ·    ")+Num(h0.Meseta)+TEXT("    Se mantiene"),TEXT("op.meseta.0"),false,13.7,azul);
        p.Boton(x+col+11.,fin+29.,col,46.,TEXT("2    ·    ")+Num(h1.Meseta)+TEXT("    Aumenta"),TEXT("op.meseta.1"),false,13.7,ambar);
        Ficha(p,x,fin+91.,w,106.,TEXT("ANTES DE REVELAR LA CURVA"),
            carga?TEXT("La resistencia al paso del aire sigue igual. Pensá cuánta presión haría falta para sostener el mismo volumen si cuesta más expandir el conjunto."):
                  TEXT("Suponé que solo aumenta la resistencia al paso del aire. ¿Qué parte de la presión deja de ser necesaria cuando ya no hay flujo?"),agua,13.9);
    }else if(responde){
        const double eleccion=Meseta.Eleccion?h1.Meseta:h0.Meseta;
        p.Txt(x,fin+3.,TEXT("Tu respuesta    ")+Num(eleccion)+TEXT("      ·      En el modelo    ")+Num(valor.Meseta),15.5,papel,true,w);
        p.Txt(x,fin+38.,TEXT("Pico − meseta    ")+Num(valor.Pico)+TEXT(" − ")+Num(valor.Meseta)+TEXT(" = ")+Num(valor.Salto())+TEXT(" cm H₂O"),14.2,azul,true,w);
        Ficha(p,x,fin+77.,w,119.,coincide?TEXT("COINCIDE CON EL MODELO"):TEXT("REVISÁ LA PAUSA EN LA CURVA"),
            carga?TEXT("La meseta subió tanto como el pico. La diferencia entre ambos se conserva porque mantuvimos la resistencia y el flujo de entrada."):
                  TEXT("Al detenerse el flujo desaparece la parte resistiva. La meseta queda igual y la distancia hasta el pico aumenta."),coincide?agua:ambar,13.9);
    }else{
        Ficha(p,x,fin+14.,w,148.,retorno?TEXT("RECUPERANDO LA REFERENCIA"):TEXT("ANTES DEL CAMBIO"),
            retorno?TEXT("El diafragma y la curva vuelven al punto de partida."):TEXT("Ya podés repetir esta hipótesis o pasar a la otra. Compará las dos mesetas con la misma referencia."),azul,14.7);
    }
    p.Caja(0.,abajo,An,Al-abajo,tinta);p.Caja(0.,abajo,An,1.,surco);
    p.Parrafo(32.,abajo+14.,An-64.,TEXT("Dos escenarios ideales, distintos de las medias del estudio. Suponemos ventilación pasiva, igual volumen, igual flujo de entrada y la misma presión total al final de la espiración."),14.2,papel,2,true);
    const double k=(An-44.-5.*9.)/6.;
    auto boton=[&](int j,const FString& et,const FString& cmd,bool act=false,uint32 col=papel,bool habilitar=true){
        const double u=22.+(k+9.)*j;
        if(habilitar)p.Boton(u,Al-61.,k,43.,et,TEXT("op.")+cmd,act,12.6,col);
        else p.Txt(u,Al-49.,et,12.2,tenue,true,k,1);
    };
    boton(0,TEXT("Volver    Esc"),TEXT("meseta"));
    boton(1,m.Pausa?TEXT("Ver respiración"):TEXT("Pausar"),TEXT("red.pausa"),false,papel,!retorno);
    boton(2,TEXT("Rebobinar    R"),TEXT("red.volver"),false,ambar,!retorno&&!inicial);
    boton(3,TEXT("Repetir hipótesis"),TEXT("meseta.repetir"),false,papel,!retorno);
    boton(4,TEXT("Fuentes"),TEXT("gas.fuentes"),false,azul);
    boton(5,carga?TEXT("Ver resistencia"):TEXT("Ver carga elástica"),TEXT("meseta.otra"),true);
    if(m.Fuentes)SA::Fuentes(p,An,Al,m.Copiado);
}
