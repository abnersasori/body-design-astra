#include "AstraOperacionTinta.h"
#include "AstraPistaVisual.h"
#include "AstraSensorACT.h"
#include "AstraSenalesOperacion.h"
using OP=FAstraOperacion;

void OP::Curvas(P& p,double x,double y,double w,double h){
    using namespace TintaPuente;
    namespace C=AstraCircuitoPuente;
    const bool cine=Cine(p),dos=Es(TEXT("dos_vias"));
    const auto ahora=Serie.En(Reloj);
    const bool hueco=Manual?FaltaRegistro:Oculto;
    const bool pasado=(Comparar&&(Manual||Caso>0))||(!Manual&&Caso&&Evaluacion<.48&&Frase>3);
    const bool moviendo=!Manual&&Caso&&Evaluacion>.005;
    const Medida& testigo=pasado?Traza:Base;
    const bool superponer=!hueco&&(pasado||moviendo);
    const bool sist=Pulso>=C::CierreMitral&&Pulso<C::CierreAortica;
    Franja(p,x,y,w,dos?TEXT("DOS CAMINOS   /   MODELO"):TEXT("CAUDAL DEL INJERTO   /   SIMULACIÓN"),TEXT("75 latidos/min"),agua);
    const double arriba=y+119.;
    const double bajo=y+h-(cine?217.:297.);
    const double alto=bajo-arriba;
    const double l=x+59.,an=w-81.;
    auto valor=[&](double z){return hueco?FString(TEXT("Sin dato")):Num(z);};
    Dato(p,x,y+41.,w*.33,TEXT("Media injerto · mL/min"),valor(Serie.Media),agua,18.);
    Dato(p,x+.344*w,y+41.,w*.29,TEXT("Nativa · mL/min"),Num(Serie.MediaNativa),ambar,18.);
    Dato(p,x+.678*w,y+41.,w*.32,TEXT("Región · mL/min"),Num(Serie.MediaLecho),papel,18.);
    p.Caja(x,arriba-16.,w,alto+57.,0x05101B);
    const double yMax=FMath::Max(85.,FMath::Max(Serie.Maximo,superponer?testigo.Maximo:0.)*1.08);
    const double yMin=FMath::Min(-33.,FMath::Min(Serie.Minimo,superponer?testigo.Minimo:0.)*1.08);
    const double paso=(yMax-yMin)<=150.?25.:(yMax-yMin)<=300.?50.:100.;
    const double maximo=FMath::CeilToDouble(yMax/paso)*paso,minimo=FMath::FloorToDouble(yMin/paso)*paso;
    auto yy=[&](double n){return arriba+alto*(maximo-n)/(maximo-minimo);};
    auto xx=[&](double t){return l+an*t/.8;};
    p.Caja(xx(C::CierreMitral),arriba,xx(C::CierreAortica)-xx(C::CierreMitral),alto,0x72413B,.27f);
    for(int j=0;j<=4;j++){
        const double xj=xx(.2*j);
        p.Linea2(xj,arriba,xj,bajo,surco,1.,.76f);
        p.Txt(xj-40.,bajo+11.,Num(.2*j)+TEXT(" s"),10.5,gris,false,70.,1);
    }
    for(double t=minimo;t<=maximo+.01;t+=paso){
        p.Linea2(l,yy(t),l+an,yy(t),t==0.?gris:surco,t==0.?1.7:1.);
        p.Txt(x,yy(t)-8.,Num(t,0),10.4,t==0.?papel:gris,false,48.,2);
    }
    auto pintar=[&](const Medida& s,uint32 col,bool previa){
        for(int j=1;j<=C::N;j++){
            if(previa&&j%6<2)continue;
            if(hueco&&j>C::N*.32&&j<C::N*.69)continue;
            const auto& a0=s.P[j-1];const auto& a1=s.P[j%C::N];
            p.Linea2(xx((j-1)*C::Paso),yy(a0.QPuente),xx(j*C::Paso),yy(a1.QPuente),col,previa?1.9:2.75,previa?.95f:1.f);
        }
    };
    if(superponer)pintar(testigo,ambar,true);
    if(!hueco){
        pintar(Serie,agua,false);
        const double px=xx(Pulso),py=yy(ahora.QPuente);
        p.Linea2(px,arriba,px,bajo,papel,1.3,.83f);
        Punto(p,px,py,agua,5.);
        if(!cine)p.Hit(l,arriba,an,alto,TEXT("op.var.fase"));
    }else{
        pintar(Serie,agua,false);
        const double tramo=l+an*.32;
        p.Caja(tramo,arriba,an*.365,alto,0x34252C,.97f);
        p.Txt(tramo+7.,arriba+alto*.5-27.,TEXT("Sin señal"),15.,ambar,true,an*.365-14.,1);
        p.Txt(tramo+7.,arriba+alto*.5+4.,TEXT("El valor es desconocido"),11.4,papel,false,an*.365-14.,1);
    }
    const double info=bajo+53.;
    p.Txt(x,info,hueco?TEXT("Señal ausente"):Num(ahora.QPuente)+TEXT(" mL/min"),13.25,agua,true,w*.26);
    p.Txt(x+.27*w,info,sist?TEXT("Sístole"):TEXT("Diástole"),12.8,sist?sangre:azul,true,w*.21);
    const bool pi=Serie.PIValido&&Serie.Media>=1.&&Serie.Media>=.025*FMath::Max(FMath::Abs(Serie.Minimo),FMath::Abs(Serie.Maximo));
    const FString ind=hueco?TEXT("PI   —"):pi?TEXT("PI   ")+Num(Serie.IndicePI,2):TEXT("PI    sin calcular");
    p.Txt(x+.48*w,info,ind,12.8,papel,true,w*.25);
    p.Txt(x+.73*w,info,superponer?(pasado?TEXT("Traza guardada"):TEXT("Referencia")):TEXT("Un latido"),12.1,superponer?ambar:gris,true,w*.27,2);
    const double pie=y+h;
    if(cine){
        p.Caja(x,info+34.,w,1.,surco);
        if(Caso){
            Dato(p,x,info+49.,w*.33,TEXT("Presión de origen"),Num(Ajuste.Presion,0)+TEXT(" mmHg"),Caso==1?ambar:gris,16.);
            Dato(p,x+.345*w,info+49.,w*.32,TEXT("Conductancia nativa"),Num(Ajuste.Nativa,2),Caso==2?ambar:gris,16.);
            Dato(p,x+.68*w,info+49.,w*.32,TEXT("Conductancia injerto"),Num(Ajuste.Puente,2),Caso==3?ambar:gris,16.);
            p.Txt(x,pie-33.,TEXT("Las conductancias son relativas. No expresan porcentajes de estrechez."),11.2,gris,false,w);
        }else{
            FString nota=Frase<5?N().Resultado:N().Limite;
            if(hueco)nota=TEXT("Se perdieron muestras del sensor. El modelo sigue calculando el aporte de la arteria nativa y el total regional.");
            if(Es(TEXT("lectura"))&&Frase>=7)nota=pi?TEXT("PI = (máximo − mínimo) / media.    (")+Num(Serie.Maximo)+TEXT(" − ")+Num(Serie.Minimo)+TEXT(") / ")+Num(Serie.Media)+TEXT(" = ")+Num(Serie.IndicePI,2)+TEXT("   ·   Modelo"):TEXT("La media es demasiado pequeña o su signo se invirtió.");
            if(dos)nota=TEXT("Aporte medio a la región = injerto + vía nativa. Los dos flujos se encuentran después de la placa.");
            p.Parrafo(x,info+50.,w,nota,14.,papel,4);
        }
        return;
    }
    const double inicio=info+43.;
    const double a0=x+206.,a1=x+w-132.;
    auto mando=[&](int j,FString nombre,FString cmd,double f,FString n,uint32 color){
        const double t=inicio+37.*j;
        p.Txt(x,t,nombre,11.5,gris,true,190.);
        Barra(p,a0,t+10.,a1-a0,TEXT("op.var.")+cmd,f,color);
        p.Txt(a1+13.,t,n,12.55,color,true,118.,2);
    };
    mando(0,TEXT("Presión de origen"),TEXT("presion"),(Ajuste.Presion-50.)/75.,Num(Ajuste.Presion,0)+TEXT(" mmHg"),azul);
    mando(1,TEXT("Conductancia nativa"),TEXT("nativa"),Ajuste.Nativa,Num(Ajuste.Nativa,2),ambar);
    mando(2,TEXT("Conductancia injerto"),TEXT("puente"),Ajuste.Puente,Num(Ajuste.Puente,2),agua);
    p.Txt(x,pie-89.,TEXT("Arrastrá la curva para elegir un instante."),11.6,gris,false,w-206.);
    p.Boton(x+w-186.,pie-100.,186.,35.,hueco?TEXT("Recuperar señal"):TEXT("Perder señal"),TEXT("op.senal"),false,11.5,ambar);
    const double col=(w-18.)/4.;
    for(int j=0;j<3;j++)p.Boton(x+(col+6.)*j,pie-54.,col,44.,j==0?TEXT("Referencia"):j==1?TEXT("Guardar traza"):TEXT("Superponer"),j==0?TEXT("op.caso.0"):j==1?TEXT("op.memoria"):TEXT("op.comparar"),j==2&&Comparar,11.65);
    p.Boton(x+(col+6.)*3,pie-54.,col,44.,dos?TEXT("Leer la curva"):TEXT("Otros casos"),TEXT("op.desvios"),false,11.6,ambar);
}


void OP::Sistemas(P& p,double x,double y,double w,double h){
    using namespace TintaPuente;
    const bool cine=Cine(p),ox=Es(TEXT("aporte")),pul=Es(TEXT("pulmon"));
    const double f=EstadoOrgano;
    const double entrada=ox?70.-26.*f:pul?8.+10.*f:5.+13.*f;
    const double oxi=1.34*15.*.967+.0031*94.;
    const double constante=ox?75.:pul?5.:85.;
    const double eslabon=ox?constante*entrada/1000.:pul?constante*1.5:constante;
    const double salida=ox?eslabon*oxi*10.:pul?entrada+eslabon:eslabon-entrada;
    const double ref=ox?5.25*oxi*10.:pul?15.5:80.;
    const double tope=ox?1150.:pul?30.:100.;
    const FString unidad=ox?TEXT(" mL O₂/min"):TEXT(" mmHg");
    const FString entradaNombre=ox?TEXT("Volumen por latido"):pul?TEXT("Presión en la aurícula izquierda"):TEXT("Presión venosa central");
    const FString salidaNombre=ox?TEXT("Aporte de oxígeno al cuerpo"):pul?TEXT("Presión arterial pulmonar media"):TEXT("Diferencia de presiones");
    const FString factor=ox?TEXT("75 latidos/min   ·   ")+Num(oxi,2)+TEXT(" mL O₂/dL"):pul?TEXT("Flujo   5 L/min   ·   Resistencia   1,5 UW"):TEXT("Presión arterial media   85 mmHg");
    Franja(p,x,y,w,TEXT("INTERDEPENDENCIAS   /   MODELO"),TEXT("Valores simulados"));
    p.Txt(x,y+47.,TEXT("SE MANTIENE FIJO"),10.9,tenue,true);
    p.Txt(x,y+69.,factor,15.4,papel,true,w);
    const double w0=w*.465;
    const double top=y+123.;
    CajaActiva(p,x,top,w0,97.,TEXT(""),ambar);
    Dato(p,x+13.,top+16.,w0-23.,entradaNombre,Num(entrada)+(ox?TEXT(" mL"):TEXT(" mmHg")),ambar);
    Flecha(p,V2(x+w0+9.,top+49.),V2(x+w-w0-7.,top+49.),gris);
    CajaActiva(p,x+w-w0,top,w0,97.,TEXT(""),agua);
    Dato(p,x+w-w0+13.,top+16.,w0-23.,ox?TEXT("Gasto cardíaco"):salidaNombre,ox?Num(eslabon,2)+TEXT(" L/min"):Num(salida)+unidad,agua);
    const FString cuenta=ox?Num(eslabon,2)+TEXT(" L/min × 10 dL/L × ")+Num(oxi,2)+TEXT(" mL O₂/dL"):pul?Num(entrada)+TEXT(" + (5 × 1,5) = ")+Num(salida)+TEXT(" mmHg"):TEXT("85 − ")+Num(entrada)+TEXT(" = ")+Num(salida)+TEXT(" mmHg");
    const double yy=y+254.;
    p.Txt(x,yy,salidaNombre,16.9,papel,true,w);
    p.Txt(x,yy+33.,cuenta,13.,gris,false,w);
    const double izq=x+117.,an=w-izq+x-179.;
    for(int k=0;k<2;k++){
        const double valor=k?salida:ref,iy=yy+84.+k*47.;
        p.Txt(x,iy,k?TEXT("Ensayo"):TEXT("Referencia"),12.1,k?agua:azul,true,106.);
        p.Caja(izq,iy+3.,an,12.,surco);p.Caja(izq,iy+3.,an*valor/tope,12.,k?agua:azul);
        p.Txt(izq+an+12.,iy-3.,Num(valor,ox?0:1)+unidad,13.4,k?agua:azul,true,167.,2);
    }
    if(!cine){
        p.Txt(x,y+h-151.,entradaNombre,11.6,ambar,true,w*.41);
        Barra(p,x+w*.425,y+h-140.,w*.56,TEXT("op.var.sistema"),f,ambar);
    }
    Ficha(p,x,y+h-(cine?164.:108.),w,cine?164.:108.,ox?TEXT("APORTE Y CONSUMO DE OXÍGENO"):pul?TEXT("DOS ESTADOS ESTACIONARIOS"):TEXT("UNA APROXIMACIÓN A LA PERFUSIÓN"),
        Frase<4?N().Resultado:N().Limite,agua,cine?14.8:12.35);
    if(cine)p.Txt(x,y+h-37.,ox?TEXT("Hb 15 g/dL    ·    Saturación 96,7 %    ·    Presión arterial de O₂ 94 mmHg"):pul?TEXT("UW   /   Unidades Wood. Se usa la presión auricular como presión de salida."):TEXT("La presión en la vena central aproxima la presión de salida del órgano."),11.6,gris,false,w,1);
}
void OP::Datos(P& p,double x,double y,double w,double h){
    using namespace TintaPuente;
    const bool ext=Es(TEXT("externa")),cine=Cine(p);
    Cabecera(p,x,y,w,ext?TEXT("LEVINER Y COLS.   /   REQUEST   ·   TABLA 3"):TEXT("HALFWERK Y COLS.    /    MEDICIONES PAREADAS"),ext?TEXT("Otra población, el mismo ajuste"):TEXT("¿Qué acertó el circuito?"));
    p.Txt(x,y+65.,ext?TEXT("212 injertos simples   ·   Sin bomba"):TEXT("50 personas   ·   14 injertos secuenciales"),13.5,gris,false,cine?w:w-233.);
    if(!cine&&HabilitaCaso())p.Boton(x+w-222.,y+55.,222.,41.,TEXT("Comparar modelos    C"),TEXT("op.estudio.abrir"),true,12.5);
    if((ext&&Frase>=2)||(!ext&&Frase>=5)){GraficaNarrada(p,x,y+111.,w,h-111.);return;}
    const double t=y+126.,a=x+w*.39,b=x+w*.756;
    p.Txt(x,t,TEXT("Flujo en mL/min"),12.2,gris,true,w*.36);
    p.Txt(a,t,TEXT("Mediana [Q1–Q3]"),12.2,azul,true,w*.35);
    p.Txt(b,t,TEXT("Modelo"),12.2,agua,true,w*.22,2);
    auto fila=[&](int j,const TCHAR* titulo,const TCHAR* dato,const TCHAR* sim,double val,double bajo,double alto,double pred,bool pi){
        const double yj=t+32.+j*87.;
        const double max=pi?5.:45.,izq=x+12.,an=w-24.;
        p.Caja(x,yj,w,73.,pizarra);
        p.Txt(x+11.,yj+9.,titulo,12.,papel,true,w*.35);
        p.Txt(a,yj+9.,dato,13.7,azul,true,w*.355);
        p.Txt(b,yj+9.,sim,13.7,agua,true,w*.22,2);
        const double yb=yj+51.;
        p.Caja(izq,yb-1.,an,2.,surco);
        p.Caja(izq+an*bajo/max,yb-4.,an*(alto-bajo)/max,8.,0x476B8F);
        p.Caja(izq+an*val/max-1.7,yb-12.,3.4,22.,azul);
        Aro(p,izq+an*pred/max,yb,6.2,agua,2.6);
    };
    if(ext){
        fila(0,TEXT("Vía abierta"),TEXT("26  [17–36]"),TEXT("20"),26.,17.,36.,20.,false);
        fila(1,TEXT("Sin recalibrar"),TEXT("26  [17–36]"),TEXT("23,99"),26.,17.,36.,23.99,false);
        fila(2,TEXT("Pulsatilidad"),TEXT("2,4  [2,0–3,1]"),TEXT("1,39"),2.4,2.,3.1,1.39,true);
    }else{
        const bool indice=Frase>=5;
        fila(0,TEXT("Vía interrumpida"),TEXT("30  [22–41]"),TEXT("30"),30.,22.,41.,30.,false);
        fila(1,TEXT("Vía abierta"),TEXT("20  [14–30]"),TEXT("20"),20.,14.,30.,20.,false);
        if(indice)fila(2,TEXT("PI con vía abierta"),TEXT("3,0  [2,2–4,0]"),TEXT("1,39"),3.,2.2,4.,1.39,true);
        else fila(2,TEXT("PI sin vía nativa"),TEXT("2,1  [1,7–2,5]"),TEXT("1,29"),2.1,1.7,2.5,1.29,true);
    }
    p.Txt(x,y+423.,TEXT("Azul   /   Mitad central y mediana      Turquesa   /   Valor calculado"),11.8,gris,false,w);
    p.Txt(x,y+451.,TEXT("Escalas desde cero   ·   Caudal hasta 45 mL/min   ·   PI hasta 5, sin unidad"),11.8,gris,false,w);
    Ficha(p,x,y+h-(cine?155.:113.),w,cine?155.:113.,ext?TEXT("DIFERENCIA DE 6 mL/min"):TEXT("AJUSTAMOS EL FLUJO MEDIO"),Frase>=5?N().Limite:N().Resultado,ambar,cine?14.5:12.6);
}

namespace TintaPuente {
struct LecturaPaso{
    const TCHAR* Id;
    const TCHAR* Pista;
    const TCHAR* Nombres[3];
};
static const LecturaPaso PasosVisibles[]={
    {TEXT("cuerpo"),TEXT("DE FRENTE AL PACIENTE"),{TEXT("Tórax"),TEXT("Corazón"),TEXT("Coronarias")}},
    {TEXT("territorio"),TEXT("SEGUÍ LA SANGRE"),{TEXT("Descendente anterior"),TEXT("Estrechez"),TEXT("Miocardio")}},
    {TEXT("preparacion"),TEXT("SEÑALES DE REFERENCIA"),{TEXT("Tórax"),TEXT("Señales"),TEXT("Oxigenación")}},
    {TEXT("linea"),TEXT("REFERENCIAS DE LA PARED ANTERIOR"),{TEXT("Escotadura"),TEXT("Esternón"),TEXT("Extremo inferior")}},
    {TEXT("incision"),TEXT("DE LA SUPERFICIE AL PLANO ÓSEO"),{TEXT("Piel"),TEXT("Tejido subcutáneo"),TEXT("Esternón")}},
    {TEXT("esternon"),TEXT("PLANOS DEL ACCESO"),{TEXT("Esternón"),TEXT("Plano profundo"),TEXT("Pericardio")}},
    {TEXT("separador"),TEXT("EXPOSICIÓN DEL CAMPO"),{TEXT("Borde derecho"),TEXT("Pericardio"),TEXT("Borde izquierdo")}},
    {TEXT("mamaria"),TEXT("TRAYECTO DEL VASO"),{TEXT("Subclavia"),TEXT("Torácica interna"),TEXT("Pared costal")}},
    {TEXT("pericardio"),TEXT("POR DEBAJO DEL ESTERNÓN"),{TEXT("Pericardio"),TEXT("Superficie cardíaca"),TEXT("Coronarias")}},
    {TEXT("conducto"),TEXT("UNA NUEVA VÍA"),{TEXT("Subclavia"),TEXT("Injerto"),TEXT("Destino coronario")}},
    {TEXT("heparina"),TEXT("EFECTO Y MEDICIÓN"),{TEXT("Heparina"),TEXT("Coagulación"),TEXT("Tiempo en segundos")}},
    {TEXT("estabilizador"),TEXT("MOVIMIENTO LOCAL Y GLOBAL"),{TEXT("Latido"),TEXT("Apoyo local"),TEXT("Zona de trabajo")}},
    {TEXT("encuentro"),TEXT("BORDES EN CONTACTO"),{TEXT("Torácica interna"),TEXT("Unión"),TEXT("Descendente anterior")}},
    {TEXT("union"),TEXT("LA ANASTOMOSIS"),{TEXT("Extremo del injerto"),TEXT("Sutura"),TEXT("Pared coronaria")}},
    {TEXT("sensor"),TEXT("TIEMPO DE TRÁNSITO"),{TEXT("Ultrasonido"),TEXT("Diferencia de tiempo"),TEXT("Caudal")}},
    {TEXT("balance"),TEXT("COMPROBACIONES"),{TEXT("Perfusión"),TEXT("Coagulación"),TEXT("Sangrado")}},
    {TEXT("cierre"),TEXT("PROTECCIÓN Y SOPORTE"),{TEXT("Drenajes"),TEXT("Fijación esternal"),TEXT("Cierre por planos")}},
    {TEXT("vigilancia"),TEXT("SEGUIMIENTO"),{TEXT("Señal"),TEXT("Comparación"),TEXT("Evolución")}},
    {TEXT("capa_media"),TEXT("ACERCAMIENTO"),{TEXT("Pared arterial"),TEXT("Capa media"),TEXT("Músculo liso")}},
    {TEXT("moleculas"),TEXT("UNA VÍA DE RELAJACIÓN"),{TEXT("ALDH2"),TEXT("Guanilato ciclasa"),TEXT("PKG")}},
    {TEXT("distension"),TEXT("MENOR TENSIÓN MUSCULAR"),{TEXT("Célula"),TEXT("Pared arterial"),TEXT("Luz del vaso")}},
    {TEXT("recuperacion"),TEXT("DESPUÉS DE LA INTERVENCIÓN"),{TEXT("Hospital"),TEXT("Alta y seguimiento"),TEXT("Rehabilitación")}}
};
}
void OP::Lectura(P& p,double x,double y,double w,double h){
    using namespace TintaPuente;
    const auto& n=N();
    if(Es(TEXT("heparina"))&&AstraSensorACT::Grupo(Local))return AstraSensorACT::Panel(p,x,y,w,h,Local);
    if(Grafica())return Curvas(p,x,y,w,h);
    if(EsSistema())return Sistemas(p,x,y,w,h);
    if(Es(TEXT("mediciones"))||Es(TEXT("externa")))return Datos(p,x,y,w,h);
    if(n.Panel.StartsWith(TEXT("gong"))||n.Panel.StartsWith(TEXT("vyas")))return Placas(p,x,y,w,h);
    if(n.Modelo==TEXT("via")||Es(TEXT("plano"))||Es(TEXT("latido"))||Es(TEXT("control"))||Es(TEXT("segmento")))return Instrumentos(p,x,y,w,h);
    const bool cine=Cine(p);
    const double abajo=y+h;
    const auto* zona=&PasosVisibles[0];
    for(const auto& k:PasosVisibles)if(n.Id==k.Id){zona=&k;break;}
    const double u=Local/FMath::Max(1,p.A.Cap().Frases.Num());
    const bool molecular=Es(TEXT("moleculas"));
    const auto pista=AstraPistaVisual::Leer(n.Id,Frase);
    const int act=molecular?(U<.24?0:U<.72?1:2):pista.Zona>=0?pista.Zona:(u<.313?0:u<.626?1:2);
    const double yy=y+38.;
    Franja(p,x,y,w,zona->Pista,n.Principal()?TEXT("PASO ")+Dig(n.Local+1):n.Rama);
    p.Parrafo(x,yy+6.,w,n.Pregunta,18.6,papel,2,false,true);
    const double base=y+(cine?148.:132.);
    const double salto=w/3.,radio=15.;
    for(int i=0;i<3;i++){
        const double xc=x+salto*(i+.5);
        const bool ahora=act==i;
        if(i<2){
            p.Linea2(xc+radio+4.,base,xc+salto-radio-4.,base,surco,2.);
            const double j=i<act?1.:0.;
            p.Linea2(xc+radio+4.,base,xc+radio+4.+(salto-2.*radio-8.)*j,base,agua,2.);
        }
        Aro(p,xc,base,radio,ahora?agua:i<act?0x548A87:0x395564,ahora?2.25:1.6);
        p.Txt(xc-13.,base-10.,FString::FromInt(i+1),12.,ahora?agua:gris,true,26.,1);
        p.Txt(xc-salto*.5+4.,base+30.,zona->Nombres[i],12.8,ahora?agua:papel,true,salto-8.,1);
    }
    const double alto=(h-(base-y)-88.)/3.;
    const double t=base+77.;
    auto fila=[&](int j,const TCHAR* etiqueta,const FString& dato,uint32 color){
        const double yj=t+j*alto;
        const bool actual=molecular?j==1:pista.Zona>=0?j==2:act==j;
        if(actual)p.Caja(x,yj,w,alto-8.,pizarra);
        p.Caja(x,yj,actual?3.:1.,alto-8.,actual?color:surco);
        p.Txt(x+17.,yj+13.,etiqueta,11.3,color,true,w-34.);
        p.Parrafo(x+17.,yj+41.,w-34.,dato,cine?15.3:13.65,actual?papel:gris,3);
    };
    if(molecular){
        const bool sitio=U>=.52;
        const TCHAR* captura[]={
            TEXT("Difracción de rayos X  ·  2,20 Å. Un cristal de una variante humana de ALDH2 permitió situar la nitroglicerina en el sitio activo."),
            TEXT("Criomicroscopía electrónica  ·  3,80 Å. Al combinar proyecciones de muchas partículas se reconstruyó la enzima humana activada."),
            TEXT("Difracción de rayos X  ·  2,50 Å. El modelo incluye el fragmento regulador de PKG con dos moléculas de GMP cíclico.")
        };
        fila(0,act==0?TEXT("CÓMO SE OBTUVO    /    4FR8"):act==1?TEXT("CÓMO SE OBTUVO    /    6JT2"):TEXT("CÓMO SE OBTUVO    /    4Z07"),captura[act],azul);
        if(act==0)fila(1,TEXT("MIRÁ EL BOLSILLO DE LA ENZIMA"),TEXT("Las cintas son la proteína. Las esferas muestran los átomos del fármaco. Su posición permite estudiar qué partes quedan cerca."),agua);
        else if(act==1&&!sitio)fila(1,TEXT("SEÑAL    /    EL HIERRO DEL HEMO"),TEXT("El movimiento del óxido nítrico hacia el hierro ilustra el mecanismo. El archivo experimental identifica el hemo y el hierro."),agua);
        else if(act==1)fila(1,TEXT("FUNCIÓN    /    EL SITIO CATALÍTICO"),TEXT("Esta misma proteína convierte GTP en GMP cíclico. La molécula que ves aquí es un análogo de GTP que ayuda a localizar el sitio."),agua);
        else fila(1,TEXT("RESPUESTA    /    UN SEGUNDO MENSAJERO"),TEXT("Al unirse a PKG, el GMP cíclico participa en la señal que favorece la relajación del músculo liso de la pared vascular."),agua);
        fila(2,TEXT("LÍMITE DE LA EVIDENCIA"),act==1?TEXT("Las coordenadas de 6JT2 no incluyen la posición del óxido nítrico. El par de esferas que se acerca al hierro se añadió para explicarlo."):TEXT("Un ángstrom (Å) equivale a una décima de nanómetro. La resolución describe el detalle del estudio. Las transiciones son didácticas."),ambar);
        return;
    }
    if(!AstraSenalesOperacion::Dibujar(*this,p,x,t,w,2.*alto-8.)){
        if(u<.49){
            fila(0,TEXT("PUNTO DE PARTIDA"),n.Entrada,azul);
            fila(1,TEXT("INSTRUMENTO O REFERENCIA"),n.Instrumento,agua);
        }else{
            fila(0,TEXT("QUÉ SE OBSERVA"),n.Resultado,azul);
            fila(1,TEXT("QUÉ FALTA COMPROBAR"),n.Limite,ambar);
        }
    }
    if(pista.Zona>=0)fila(2,TEXT("DÓNDE MIRAR"),pista.Fijate,agua);
    else fila(2,TEXT("QUÉ OBSERVAR"),n.Resultado,agua);
    if(cine&&abajo>t+3.*alto+36.)p.Txt(x,abajo-22.,TEXT("Modelo de estudio"),11.,gris);
}
