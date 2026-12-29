#include "AstraPepsina.h"

namespace AstraLecturaGastrica {
constexpr uint32 Aqua=0x6AE2CD,Cielo=0x92C1FF,Miel=0xFFD081,Rojo=0xFF987D,Lila=0xC6A6FF,Gris=0xAEC3D0;
using D=FAstraProteinas;
using P=FAstraPintor;
static void Cinta(D& d,P& p,const FString& texto,const FString& tipo,uint32 c=Aqua){
    const auto& a=d.Lienzo;
    p.Caja(a.X,a.Y,a.W,47.,0x0D1B28,.91f);
    p.Caja(a.X+16,a.Y+14,3.,20.,c);
    p.Txt(a.X+32,a.Y+11,texto,16.,p.Blanco,true,a.W*.62);
    p.Txt(a.X+a.W*.655,a.Y+15,tipo,12.,c,true,a.W*.345-22.,2);
}
static void Pie(D& d,P& p,const FString& texto,uint32 color=Gris){
    const auto& a=d.Lienzo;
    double ancho=a.W-52.;
    if(FAstraPepsina::TresD(d)&&!(p.A.Grabador.IsValid()||d.Ejercicio))ancho-=219.;
    p.Caja(a.X+14.,a.Y+a.H-43.,ancho+18.,32.,0x0C1B29,.93f);
    p.Txt(a.X+23.,a.Y+a.H-37.,texto,12.,color,false,ancho,0);
}
static void Grupo(D& d,P& p,bool botones){
    const double fraccion=FAstraPepsina::Fraccion(d.PH);
    const int cuantas=FMath::RoundToInt(fraccion*100.);
    Cinta(d,p,TEXT("Una copia en detalle"),TEXT("EQUILIBRIO  /  pKa 4"),Miel);
    d.Ficha(p,TEXT("pH DEL EJEMPLO"),D::Num(d.PH,1),TEXT("CON UN PROTÓN UNIDO"),
        D::Num(100.*fraccion,1)+TEXT(" %"),TEXT("Cada marca representa un grupo de cada cien. La selección muestra dos estados posibles. El valor de pKa cambia según el entorno."),Miel);
    const auto& a=d.Panel;
    const double m=a.X+24.,y=a.Y+a.H-151.;
    const double h=(a.W-50.)/50.;
    for(int i=0;i<100;i++)p.Caja(m+(i%50)*h,y+11.*(i/50),h-1.55,8.,i<cuantas?Miel:0x4B7497);
    p.Txt(m,y+23.,TEXT("COOH   ")+FString::FromInt(cuantas),12.,Miel,true,133.);
    p.Txt(m+151.,y+23.,TEXT("COO−   ")+FString::FromInt(100-cuantas),12.,Cielo,true,a.W-202.,2);
    if(botones)d.Regular(p,1,TEXT("Cambiar el pH"),D::Num(d.PH,1),(d.PH-1.)/6.,TEXT("equilibrio"),Miel);
    else p.Txt(m,y+61.,TEXT("Fracción de HA = 1 / (1 + 10^(pH − pKa))"),12.5,p.Blanco,true,a.W-48.);
    Pie(d,p,TEXT("Modelo de un grupo carboxilo. El azul de la escala cuenta grupos negativos."),Cielo);
}
static void Cristales(D& d,P& p,bool botones){
    const auto& k=d.PasoActual().Id;
    const bool con=FAstraPepsina::Ocupada(d),regla=FAstraPepsina::Reglas(d);
    const bool registro=d.PasoActual().Modo==TEXT("registro");
    const FString id=con?TEXT("1PSO"):TEXT("1PSN");
    const FString titulo=con?TEXT("Pepsina humana con pepstatina"):TEXT("Pepsina humana sin inhibidor");
    Cinta(d,p,titulo,TEXT("RAYOS X   /   ")+id+(con?TEXT("   /   2,0 Å"):TEXT("   /   2,2 Å")),con?Miel:Aqua);
    if(regla){
        d.Ficha(p,TEXT("HASTA ASP 32   /   OD1"),con?TEXT("2,68 Å"):TEXT("2,97 Å"),TEXT("HASTA ASP 215   /   OD2"),con?TEXT("2,69 Å"):TEXT("2,96 Å"),
        con?TEXT("El punto de partida es el oxígeno del hidroxilo de la pepstatina. La regla mide de centro a centro en el modelo tridimensional."):
            TEXT("La regla parte del oxígeno del agua 363 y llega a un oxígeno de cada aspartato. Cada ångström equivale a una décima de nanómetro."),Miel);
    }else if(registro&&!d.Ajuste){
        d.Ficha(p,TEXT("PUNTOS COMUNES"),TEXT("317 carbonos alfa"),TEXT("DESVIACIÓN TRAS EL AJUSTE"),TEXT("0,319 Å"),
            TEXT("Se gira y desplaza un modelo entero hasta alinear los puntos comunes. La diferencia residual mide cuánto se separan en promedio cuadrático."),Aqua);
    }else if(k==TEXT("identidad")||k==TEXT("cristal")||k==TEXT("resolucion")){
        d.Ficha(p,TEXT("PEPSINA 3a   /   PDB"),id,TEXT("RESOLUCIÓN DEL CRISTAL"),con?TEXT("2,0 Å"):TEXT("2,2 Å"),
            k==TEXT("cristal")?TEXT("Un detector registra intensidades. Con una estimación de las fases se calcula un mapa de densidad y se ajusta un modelo atómico."):
            TEXT("Los puntos son carbonos alfa. La cinta sigue su traza. El tono separa dos regiones de la misma cadena y las interrupciones conservan los huecos del registro."),Aqua);
    }else if(con){
        d.Ficha(p,TEXT("MOLÉCULA EN LA HENDIDURA"),TEXT("Pepstatina"),TEXT("GRUPO DESTACADO"),TEXT("Hidroxilo  ·  OH"),
            TEXT("Buscá el oxígeno dorado entre los dos aspartatos. La molécula que lo contiene dificulta que otra ocupe el sitio."),Miel);
    }else{
        d.Ficha(p,TEXT("DOS ASPARTATOS"),TEXT("Posiciones 32 y 215"),TEXT("ENTRE LOS DOS GRUPOS"),TEXT("Agua 363"),
            TEXT("Los dos grupos quedan cerca al plegarse la proteína. La esfera celeste representa el oxígeno de un agua asignada en el modelo."),Aqua);
    }
    const auto& a=d.Panel;
    if(botones){
        const double w=(a.W-54.)*.5,x=a.X+23.,y=a.Y+a.H-148.;
        p.Boton(x,y,w,36.,TEXT("1PSN   ·   Libre"),TEXT("pr.pep.libre"),!con,12.,Aqua);
        p.Boton(x+w+8.,y,w,36.,TEXT("1PSO   ·   Unido"),TEXT("pr.pep.complejo"),con,12.,Miel);
        p.Boton(x,y+45.,a.W-46.,36.,regla?TEXT("Quitar la regla"):TEXT("Medir los dos contactos"),TEXT("pr.pep.regla"),false,12.,p.Blanco);
    }
    Pie(d,p,registro?TEXT("Comparación de dos modelos alineados. No se filmó la unión."):
        d.Vista.R>18.?TEXT("Cinta de la cadena principal. El color distingue las regiones."):TEXT("Se ocultan átomos para que puedas seguir el centro de la hendidura."));
}
static void Lipasa(D& d,P& p,bool botones){
    bool abierta=FAstraPepsina::SinTapa(d);
    Cinta(d,p,TEXT("Lipasa gástrica humana"),TEXT("RAYOS X   /   1HLG   /   3,0 Å"),Miel);
    d.Ficha(p,TEXT("TAPA   /   RESIDUOS 215 A 244"),abierta?TEXT("Oculta en el visor"):TEXT("Visible en dorado"),
        TEXT("TRÍADA CATALÍTICA"),TEXT("Ser 153  ·  His 353  ·  Asp 324"),
        abierta?TEXT("Seguí los contactos punteados. Los tres grupos vienen de lugares distintos de la cadena. Las posiciones proceden del mismo cristal."):
            TEXT("En este modelo una parte de la proteína cubre el sitio donde se rompe un enlace de la grasa. Seguí la cinta hasta la tapa dorada."),Miel);
    const auto& a=d.Panel;
    if(botones)p.Boton(a.X+23.,a.Y+a.H-107.,a.W-46.,38.,abierta?TEXT("Volver a mostrar la tapa"):TEXT("Ocultar la tapa"),TEXT("pr.pep.tapa"),false,12.,Miel);
    Pie(d,p,TEXT("Ocultar la tapa permite ver el interior. Su posición real de apertura queda sin determinar."));
}
}


void FAstraPepsina::Dibujar(L& d,P& p){
    using namespace AstraLecturaGastrica;
    const auto& k=d.PasoActual().Id;
    const auto& m=d.PasoActual().Modo;
    const bool botones=!p.A.Grabador.IsValid()&&!d.Ejercicio;
    if(!TresD(d)){Instrumentos(d,p);return;}
    if(m==TEXT("carga")){Grupo(d,p,botones);return;}
    if(m==TEXT("lipasa")){Lipasa(d,p,botones);return;}
    if(m==TEXT("libre")||m==TEXT("complejo")||m==TEXT("registro")){Cristales(d,p,botones);return;}
    if(m==TEXT("organo")){
        Cinta(d,p,TEXT("Del esófago a la cavidad del estómago"),TEXT("ANATOMÍA   /   TC   /   s0667"));
        d.Ficha(p,TEXT("ESTRUCTURA"),TEXT("Estómago"),TEXT("DESTINO DEL ALIMENTO"),TEXT("Cavidad o luz gástrica"),
            TEXT("Seguí el conducto que desciende por el tórax. La entrada se une a la parte superior del estómago. Dentro de la cavidad se mezclan el alimento y el jugo gástrico."),Aqua);
        Pie(d,p,TEXT("Anatomía segmentada en una tomografía. El recorrido del alimento es una ilustración."));
    }else if(k==TEXT("activacion")){
        const bool separada=d.Fase>.61;
        Cinta(d,p,TEXT("El segmento que cubre el sitio"),TEXT("ESQUEMA   /   ACTIVACIÓN"),Miel);
        d.Ficha(p,TEXT("FORMA DE LA ENZIMA"),separada?TEXT("Pepsina"):TEXT("Pepsinógeno"),TEXT("ACCESO A LA HENDIDURA"),
            separada?TEXT("Disponible"):TEXT("Restringido"),
            TEXT("El medio ácido favorece el cambio y la separación del segmento. La enzima activa también ayuda a procesar más precursor."),Miel);
        Pie(d,p,TEXT("Se muestra la función del segmento. El recorrido exacto se simplificó."));
    }else if(m==TEXT("pared")){
        const bool un=k==TEXT("precursor"),dos=k==TEXT("moco");
        Cinta(d,p,dos?TEXT("Una barrera en la superficie"):TEXT("Dentro de la pared gástrica"),TEXT("ESQUEMA   /   GLÁNDULA"));
        if(dos)d.Ficha(p,TEXT("CERCA DE LAS CÉLULAS"),TEXT("Moco y bicarbonato"),TEXT("FUNCIÓN"),TEXT("Protección de la pared"),
            TEXT("El bicarbonato ayuda a neutralizar parte del ácido junto a las células. El líquido del centro puede seguir siendo muy ácido."),Aqua);
        else if(un)d.Ficha(p,TEXT("CÉLULA PRINCIPAL"),TEXT("Pepsinógeno"),TEXT("DÓNDE SE ACTIVA"),TEXT("En el medio ácido"),
            TEXT("La célula fabrica una proteína precursora. En la ampliación siguiente vas a ver qué impide el acceso a su sitio de trabajo."),Aqua);
        else d.Ficha(p,TEXT("CÉLULA PARIETAL"),TEXT("Bomba de protones"),TEXT("FUENTE DE ENERGÍA"),TEXT("Hidrólisis de ATP"),
            TEXT("En la membrana que mira a la cavidad, la bomba intercambia protones y potasio. Las dos caras de esa membrana tienen funciones diferentes."),Aqua);
        Pie(d,p,TEXT("La glándula es un modelo ampliado. Las células no se distinguen en la TC de partida."));
    }else if(m==TEXT("cadena")){
        const bool rota=k==TEXT("corte")&&d.Fase>.48;
        Cinta(d,p,TEXT("De un extremo de la cadena al otro"),TEXT("ESQUEMA   /   PLEGAMIENTO"),Miel);
        if(k==TEXT("contactos"))d.Ficha(p,TEXT("EN EL INTERIOR"),TEXT("Contacto entre cargas"),TEXT("QUÉ PUEDE CAMBIAR"),TEXT("La atracción"),
            TEXT("Seguí el grupo rojo y el azul. Si uno pierde su carga, el contacto deja de ayudar tanto a sostener la forma. Otros contactos también importan."),Miel);
        else d.Ficha(p,TEXT("CONTINUIDAD"),rota?TEXT("Dos fragmentos"):TEXT("Una cadena"),TEXT("EXTREMOS NUEVOS"),rota?TEXT("Dos"):TEXT("Ninguno"),
            rota?TEXT("El corte de un enlace de la cadena principal deja un extremo nuevo en cada fragmento. A continuación veremos la enzima que facilita la reacción."):
                TEXT("Seguí la ruta desde un extremo hasta el otro. La proteína puede perder su forma funcional y conservar los enlaces de su cadena."),Miel);
        Pie(d,p,TEXT("Cadena de ejemplo. Desplegar cambia los contactos. Cortar rompe un enlace peptídico."));
    }else if(m==TEXT("plegado")){
        Cinta(d,p,TEXT("Dos regiones de una misma proteína"),TEXT("PEPSINA PORCINA   /   ESQUEMA"),Lila);
        d.Ficha(p,TEXT("PREGUNTA"),TEXT("¿Qué conserva su forma?"),TEXT("MÉTODO   /   pH 8"),TEXT("RMN en solución"),
            TEXT("Las señales de los núcleos dependen de los átomos vecinos. Se combinaron varias mediciones para investigar un estado parcialmente desplegado."),Lila);
        Pie(d,p,TEXT("Esquema basado en otro estudio y otra especie. La forma de la pepsina humana a pH 7 queda abierta."));
    }else if(m==TEXT("hidro")){
        Cinta(d,p,TEXT("Hidrólisis de un enlace peptídico"),TEXT("ESQUEMA   /   REACCIÓN"),Miel);
        if(k==TEXT("sustrato"))d.Ficha(p,TEXT("SUSTRATO"),TEXT("Un péptido"),TEXT("ENLACE QUE SE ROMPE"),TEXT("Carbono y nitrógeno"),
            TEXT("La parte que se va a cortar queda cerca de un agua y de dos aspartatos. Amarillo indica el sitio de interés."),Miel);
        else if(k==TEXT("reaccion"))d.Ficha(p,TEXT("EL AGUA APORTA"),TEXT("Un oxígeno"),TEXT("CENTRO DE LA REACCIÓN"),TEXT("Carbono del carbonilo"),
            TEXT("Los grupos del sitio ayudan a transferir protones. El oxígeno del agua se une al carbono, que queda unido temporalmente a cuatro grupos."),Miel);
        else d.Ficha(p,TEXT("BALANCE GLOBAL"),TEXT("Péptido y agua"),TEXT("PRODUCTOS"),TEXT("Dos fragmentos"),
            TEXT("El oxígeno del agua queda en el extremo carboxilo. Se muestran extremos sin carga para seguir el balance. La carga real depende del medio."),Miel);
        Pie(d,p,TEXT("Se simplifica el intercambio de protones. El movimiento ilustra la reacción propuesta."));
    }else if(m==TEXT("reflujo")){
        Cinta(d,p,TEXT("Del estómago hacia el esófago"),TEXT("PATOLOGÍA   /   REFLUJO"),Rojo);
        if(k==TEXT("tejido"))d.Ficha(p,TEXT("QUÉ ASCIENDE"),TEXT("Contenido gástrico"),TEXT("TEJIDO EXPUESTO"),TEXT("Mucosa del esófago"),
            TEXT("Los efectos dependen de la composición, la duración de la exposición y la respuesta del tejido. Un episodio aislado no basta para diagnosticar una enfermedad."),Rojo);
        else d.Ficha(p,TEXT("PEPSTATINA"),TEXT("Actúa sobre la pepsina"),TEXT("OMEPRAZOL"),TEXT("Actúa sobre la bomba"),
            TEXT("La primera molécula nos permitió estudiar el sitio de una enzima. El medicamento reduce la producción de ácido desde una célula de la pared."),Rojo);
        Pie(d,p,TEXT("La dirección del flujo es ilustrativa. La TC aporta la forma de los órganos."));
    }else if(m==TEXT("bomba")){
        Cinta(d,p,TEXT("Célula parietal y secreción de ácido"),TEXT("FARMACOLOGÍA   /   ESQUEMA"),Lila);
        d.Ficha(p,TEXT("BLANCO DEL OMEPRAZOL"),TEXT("Bomba de protones"),TEXT("EFECTO"),TEXT("Menor secreción de ácido"),
            TEXT("Tras absorberse, el fármaco llega a la célula por la sangre. En el medio ácido del canalículo se transforma y puede unirse a la bomba."),Lila);
        Pie(d,p,TEXT("La menor acidez y la cantidad de episodios de reflujo se miden por separado."));
    }else{
        Cinta(d,p,TEXT("Mediciones a lo largo del esófago"),TEXT("INSTRUMENTO   /   SONDA"),Cielo);
        d.Ficha(p,TEXT("IMPEDANCIA"),TEXT("Paso del contenido"),TEXT("SENSOR DE pH"),TEXT("Acidez"),
            TEXT("Varios pares de electrodos registran una señal eléctrica. El orden de los cambios ayuda a reconocer si el contenido sube o baja. Un sensor aparte mide el pH."),Cielo);
        Pie(d,p,TEXT("La ubicación de los sensores se ilustra sobre la anatomía del atlas."));
    }
}
namespace AstraLecturaGastrica {
constexpr uint32 Tinta=0x122737,Fondo=0x0B1823,Palido=0xE6F5FC,Regla=0x32506A;
static double Progreso(double t){return FMath::SmoothStep(.03,.78,t);}
static void Flecha(P& p,double x,double y,double z,uint32 c,double h=3.){
    p.Linea2(x,y,z,y,c,h);
    p.Linea2(z-10.,y-7.,z,y,c,h);p.Linea2(z-10.,y+7.,z,y,c,h);
}
static void Circulo(P& p,double x,double y,double r,uint32 c,bool lleno=true){
    if(lleno){
        const int n=FMath::CeilToInt(r);
        for(int j=-n;j<=n;j++){
            double h=FMath::Sqrt(FMath::Max(.0,r*r-j*j));
            if(h>.1)p.Caja(x-h,y+j,2.*h,1.4,c);
        }
    }else for(int j=0;j<36;j++){
        const double t=j*PI/18.,u=(j+1.)*PI/18.;
        p.Linea2(x+r*FMath::Cos(t),y+r*FMath::Sin(t),x+r*FMath::Cos(u),y+r*FMath::Sin(u),c,2.3);
    }
}
static void Marco(P& p,double x,double y,double w,double h,uint32 c){
    p.Caja(x,y,w,h,Tinta);
    p.Caja(x,y,4.,h,c);
}
static void Envase(P& p,double x,double y,double w,double h,uint32 c){
    p.Caja(x+3,y+.29*h,w-6,h*.71,c,.18f);
    p.Caja(x+3,y+.29*h,w-6,2.,c,.95f);
    p.Caja(x,y,3,h,Gris);p.Caja(x+w-3,y,3,h,Gris);p.Caja(x,y+h-3,w,3,Gris);
    for(int i=1;i<=6;i++)p.Caja(x+3,y+h*.135*i,i%2?7.:13.,1.7,Gris);
}
// No se interpolan velocidades publicadas. Los ejemplos de pendiente llevan
// el aviso dentro del propio dibujo aun al ocultar la narración.
static void Optica(D& d,P& p){
    const auto& a=d.Lienzo;
    const auto& k=d.PasoActual().Id;
    const bool inicio=k==TEXT("otra"),doble=k==TEXT("pendiente");
    const double x=a.X+34.,y=a.Y+75.,w=a.W-68.,h=a.H-136.;
    const double uv=.55*w,uz=.59*w,u=Progreso(d.Fase);
    Cinta(d,p,TEXT("Cómo se mide una reacción"),TEXT("PEPSINA 3b   /   ESQUEMA"),Lila);
    Marco(p,x,y,uv,h,Lila);Marco(p,x+uz,y,w-uz,h,Cielo);
    p.Txt(x+24.,y+17.,TEXT("1     Espectrofotómetro"),17.,Palido,true,uv-48.);
    p.Txt(x+uz+23.,y+17.,TEXT("2     Registro de la señal"),17.,Palido,true,w-uz-46.);
    const double v=y+h*.54,centro=x+.51*uv;
    const double diam=uv*.232,borde=centro-.5*diam;
    Envase(p,borde,v-h*.269,diam,h*.458,Cielo);
    double ox=x+uv*.11,det=x+uv*.88;
    p.Caja(ox-23.,v-41.,46.,82.,0x44356B);p.Caja(ox-12.,v-30.,24.,60.,Lila);
    p.Caja(det-26.,v-42.,52.,84.,0x315271);p.Caja(det-19.,v-29.,6.,58.,Cielo);
    p.Caja(ox+23.,v-8.,borde-ox-23.,16.,Lila,.60f);p.Caja(borde,v-8.,diam,16.,Lila,.33f);
    double intensidad=(k==TEXT("absorbancia")?.28+.57*u:.49);
    p.Caja(borde+diam,v-8.,det-26.-borde-diam,16.,Lila,float(intensidad*.82));
    for(int i=0;i<9;i++){
        double t=FMath::Frac(d.Fase*3.1+i/9.);
        p.Caja(ox+27.+t*(det-57.-ox),v-1.5,4.,3.,Palido,float(t>.56?intensidad:1.));
    }
    for(int i=0;i<7;i++){
        double t=(i+1.)*1.724+d.Fase;
        double px=centro+.276*diam*FMath::Sin(t),py=v+.119*h*FMath::Cos(1.8*t);
        Circulo(p,px,py,4.,Aqua);
        p.Linea2(px,py,px+6.,py-4.,Aqua,2.);
        Circulo(p,px+8.,py-6.,3.,Miel);
    }
    p.Txt(x+14.,y+.151*h,TEXT("Ultravioleta   /   300 nm"),14.,Lila,true,uv-28.,1);
    p.Txt(ox+24.,v-48.,TEXT("P₀"),17.,Lila,true,borde-ox-25.,1);
    p.Txt(borde+diam,v-48.,TEXT("P"),17.,Lila,true,det-26.-borde-diam,1);
    p.Txt(ox-56.,v+58.,TEXT("Emisor"),13.,Gris,false,112.,1);
    p.Txt(det-66.,v+58.,TEXT("Detector"),13.,Gris,false,132.,1);
    p.Txt(centro-104.,v+.208*h,TEXT("Péptido y enzima"),13.,Aqua,true,208.,1);
    p.Txt(x+12.,y+h-54.,TEXT("Absorbancia  =  log₁₀ ( P₀ / P )"),16.,Palido,true,uv-24.,1);
    const double gx=x+uz+62.,gy=y+h*.69,gw=w-uz-102.,gh=h*.40;
    p.Txt(gx-12.,gy-gh-38.,TEXT("Absorbancia"),13.,Gris,true,gw);
    p.Linea2(gx,gy,gx+gw,gy,Gris,1.5);p.Linea2(gx,gy,gx,gy-gh,Gris,1.5);
    for(int j=1;j<4;j++)p.Linea2(gx+1.,gy-gh*j/4.,gx+gw,gy-gh*j/4.,Regla,1.);
    double hasta=doble||k==TEXT("absorbancia")?FMath::Max(.025,u):inicio?.15:.32;
    for(int i=0;i<(doble?2:1);i++){
        double a0=gy-gh*.89,b0=gx+.9*gw*hasta,b1=a0+(i?.28:.71)*gh*hasta;
        p.Linea2(gx+1.,a0,b0,b1,i?Miel:Aqua,3.5);Circulo(p,b0,b1,5.,i?Miel:Aqua);
        if(doble&&hasta>.75)p.Txt(gx+4.,b1+6.,i?TEXT("Menor caída"):TEXT("Mayor caída"),12.,i?Miel:Aqua,true,gw-25.,2);
    }
    p.Txt(gx,gy+31.,TEXT("Tiempo"),13.,Gris,false,gw,2);
    p.Txt(x+uz+17.,y+h-44.,TEXT("Ejemplo de lectura sin valores medidos"),12.,Gris,false,w-uz-34.,1);
    Pie(d,p,TEXT("Johnston y cols.   /   2007   ·   El violeta hace visible el trayecto de la radiación ultravioleta."));
    if(inicio)d.Ficha(p,TEXT("CRISTALES ANTERIORES"),TEXT("Pepsina humana 3a"),TEXT("NUEVA PREPARACIÓN"),TEXT("Pepsina humana 3b"),
        TEXT("El modelo sitúa los grupos en el espacio. El siguiente experimento mide la velocidad con que se transforma un péptido."),Lila);
    else if(doble)d.Ficha(p,TEXT("EJE HORIZONTAL"),TEXT("Mismo intervalo"),TEXT("EJE VERTICAL"),TEXT("Caída de absorbancia"),
        TEXT("Tomá el cambio de la señal y dividilo por el tiempo transcurrido. Para comparar dos velocidades también hay que mantener la calibración y las demás condiciones."),Aqua);
    else d.Ficha(p,TEXT("REFERENCIA   /   P₀"),TEXT("Luz incidente"),TEXT("MUESTRA   /   P"),TEXT("Luz transmitida"),
        TEXT("Cuando pasa más luz, la absorbancia baja. Si pasa una décima parte de la luz de referencia, la absorbancia vale uno. El péptido utilizado da una señal que disminuye al cortarse."),Lila);
}
static void Actividad(D& d,P& p){
    const auto& a=d.Lienzo;
    const auto& k=d.PasoActual().Id;
    const double x=a.X+38.,y=a.Y+74.,w=a.W-76.,h=a.H-143.,u=Progreso(d.Fase);
    bool directa=k==TEXT("maximo")||k==TEXT("ninguna");
    if(directa){
        bool silente=k==TEXT("ninguna");
        Cinta(d,p,TEXT("¿A qué pH trabaja la pepsina?"),TEXT("ACTIVIDAD   /   FIGURA 2"));
        double l=x+52.,an=w-104.,base=y+.71*h;
        Marco(p,x,y,w,h,Aqua);
        p.Txt(x+33.,y+22.,TEXT("Medición inmediata con el mismo péptido"),17.,Palido,true,w-66.);
        p.Txt(x+33.,y+60.,TEXT("Se indican los dos resultados destacados. No se estiman valores entre ellos."),14.,Gris,false,w-66.);
        p.Linea2(l,base,l+an,base,Gris,2.);
        for(int i=1;i<=8;i++){
            const double xx=l+(i-1)*an/7.;
            p.Linea2(xx,base-6.,xx,base+8.,Gris,1.6);p.Txt(xx-33.,base+15.,FString::FromInt(i),14.,Palido,true,66.,1);
        }
        p.Txt(l+an-140.,base+49.,TEXT("pH de la prueba"),13.,Gris,false,140.,2);
        const double dos=l+an/7.,seis=l+5.5*an/7.;
        const double y1=base-.29*h;
        p.Linea2(dos,base,dos,y1+42.,Aqua,2.);Circulo(p,dos,base,7.,Aqua);
        p.Txt(dos-100.,y1-20.,TEXT("pH 2"),22.,Aqua,true,200.,1);
        p.Txt(dos-130.,y1+16.,TEXT("Máximo observado"),15.,Palido,true,260.,1);
        if(silente){
            p.Caja(seis,base-7.,(l+an-seis)*u,14.,Rojo,.83f);
            p.Linea2(seis,base,seis,y1+42.,Rojo,2.);Circulo(p,seis,base,7.,Rojo);
            p.Txt(seis-150.,y1-20.,TEXT("Desde pH 6,5"),22.,Rojo,true,300.,1);
            p.Txt(seis-170.,y1+16.,TEXT("Sin actividad detectable"),15.,Palido,true,340.,1);
        }
        d.Ficha(p,TEXT("PREGUNTA"),TEXT("¿Corta el péptido ahora?"),TEXT("RESULTADO"),
            silente?TEXT("Sin señal desde pH 6,5"):TEXT("Máximo a pH 2"),
            silente?TEXT("Hay un límite para detectar la reacción. La falta de señal deja abierta otra pregunta. ¿Qué pasará si se devuelve la enzima a un medio ácido?"):
                    TEXT("Se cambió el pH durante la propia reacción. Este resultado corresponde al péptido y a la preparación del estudio."),silente?Rojo:Aqua);
        Pie(d,p,TEXT("Johnston y cols.   /   2007   ·   Las alturas de los rótulos no representan velocidades."));
    }else{
        Cinta(d,p,TEXT("¿Vuelve a trabajar en un medio ácido?"),TEXT("ACTIVIDAD RESIDUAL   /   FIGURA 3"),Miel);
        const double ancho=w*.425,dx=w-ancho;
        for(int i=0;i<2;i++){
            double ox=x+dx*i,px=ox+.5*ancho;
            uint32 c=i?Aqua:Miel;
            Marco(p,ox,y,ancho,h,c);
            p.Txt(ox+24.,y+19.,i?TEXT("2    Medir la reacción"):TEXT("1    Exponer la enzima"),17.,Palido,true,ancho-48.);
            Envase(p,px-68.,y+.244*h,136.,.431*h,c);
            for(int j=0;j<10;j++){
                double t=j*2.41+.51*d.Fase;
                Circulo(p,px+42.*FMath::Sin(t),y+h*(.531+.11*FMath::Cos(j*.49+t)),4.,c);
            }
            p.Txt(ox+27.,y+h*.74,i?TEXT("pH 3"):TEXT("pH 7"),22.,c,true,ancho-54.,1);
            p.Txt(ox+27.,y+h*.86,i?TEXT("Comparar con la referencia"):TEXT("24 horas   /   37 °C"),14.,Palido,true,ancho-54.,1);
        }
        Flecha(p,x+ancho+17.,y+h*.49,x+dx-17.,Gris);
        Circulo(p,x+ancho+17.+(dx-ancho-34.)*u,y+.49*h,7.,Aqua);
        d.Ficha(p,TEXT("EXPOSICIÓN PREVIA"),TEXT("pH 7  ·  24 h  ·  37 °C"),TEXT("PRUEBA POSTERIOR"),TEXT("pH 3"),
            TEXT("El primer valor describe el medio donde estuvo la proteína. El segundo indica dónde se comprobó si podía volver a trabajar."),Miel);
        Pie(d,p,TEXT("Johnston y cols.   /   2007   ·   Los recipientes ilustran dos condiciones sucesivas del ensayo."));
    }
}

static void Resultado(D& d,P& p){
    const auto& a=d.Lienzo;
    const auto& k=d.PasoActual().Id;
    const double x=a.X+34.,y=a.Y+65.,w=a.W-68.,h=a.H-122.;
    const double base=y+h-65.,tope=y+85.,px=x+.34*w,py=x+.63*w;
    auto nivel=[&](double valor){return base-(base-tope)*valor/120.;};
    bool primera=k==TEXT("recuperada");
    double t=primera?Progreso(d.Fase):1.;
    Cinta(d,p,TEXT("Velocidad recuperada al volver a pH 3"),TEXT("ENSAYO   /   ACTIVIDAD RELATIVA"));
    Marco(p,x,y,w,h,Aqua);
    p.Txt(x+28.,y+15.,TEXT("Actividad relativa   /   referencia = 100"),16.,Palido,true,w*.59);
    p.Txt(x+.64*w,y+18.,TEXT("pH 7   ·   24 h   ·   37 °C"),14.,Miel,true,w*.36-30.,2);
    for(int i=0;i<=120;i+=20){
        const double yy=nivel(i);
        p.Linea2(x+85.,yy,x+w-41.,yy,i==100?0x568275:Regla,i%100==0?2.:1.);
        p.Txt(x+14.,yy-10.,FString::FromInt(i),12.,Gris,false,55.,2);
    }
    double z=nivel(79.*t);
    p.Caja(px-w*.083,nivel(100),w*.166,base-nivel(100),0x517DB0);
    p.Caja(py-w*.083,z,w*.166,base-z,0x37897F);
    p.Txt(px-71.,nivel(100)+15.,TEXT("100"),22.,Palido,true,142.,1);
    p.Txt(px-132.,base+16.,TEXT("Referencia"),14.,Gris,true,264.,1);
    p.Txt(py-152.,base+16.,TEXT("Tras la exposición"),14.,Gris,true,304.,1);
    if(t>.97){
        p.Txt(py-71.,nivel(79)+30.,TEXT("79"),22.,Palido,true,142.,1);
        double arriba=nivel(90.),abajo=nivel(68.);
        p.Linea2(py,arriba,py,abajo,Miel,3.);
        for(double yy:{arriba,abajo})p.Linea2(py-17.,yy,py+17.,yy,Miel,3.);
        p.Linea2(py+19.,arriba,py+.092*w,arriba,Miel,1.6);
        p.Txt(py+.10*w,arriba-16.,TEXT("± 11"),19.,Miel,true,.14*w);
        p.Txt(py+.10*w,arriba+16.,TEXT("Error estándar"),13.,Miel,true,.22*w);
        p.Txt(py+.10*w,arriba+39.,TEXT("de la media"),13.,Miel,true,.22*w);
    }
    d.Ficha(p,TEXT("MEDIA   /   n = 3"),TEXT("79 % de la referencia"),TEXT("ERROR ESTÁNDAR"),TEXT("11 puntos porcentuales"),
        k==TEXT("error")?TEXT("La línea describe la precisión de la media. Si restás y sumás once obtenés 68 y 90. Esos límites no son el menor y el mayor valor de las muestras."):
        TEXT("La prueba mide la velocidad de una reacción. No determina qué porcentaje de moléculas permaneció intacto ni cuáles cambiaron de forma."),Aqua);
    Pie(d,p,TEXT("Johnston y cols.   /   2007   ·   Figura 3   ·   Media y error estándar publicados. Referencia normalizada."));
}
static void TituloBase(D& d,P& p){
    const auto& a=d.Lienzo;
    const bool segundo=d.PasoActual().Id==TEXT("constante");
    const double x=a.X+30.,y=a.Y+66.,w=a.W-60.,h=a.H-125.;
    Cinta(d,p,TEXT("Cómo medir la hidrólisis de una grasa"),TEXT("pH-STAT   /   ESQUEMA"),Miel);
    Marco(p,x,y,w,h,Miel);
    const double cu=x+.329*w,yy=y+h*.52,an=w*.377;
    Envase(p,cu-an*.5,yy-h*.126,an,h*.502,Aqua);
    const double ph=cu+.239*an,base=cu-.208*an;
    double t=d.Fase*5.;
    for(int i=0;i<24;++i){
        double z=2.4*i+1.19*d.Fase;
        const double px=cu+.367*an*FMath::Sin(z),py=yy+h*(.213+.12*FMath::Cos(i*2.75+.68*t));
        Circulo(p,px,py,5.+.98*(i%6),i%3?0xCB8B50:Miel);
        if(i%4==2){
            Circulo(p,px+11.,py-10.,4.,Rojo);
            p.Linea2(px+11.,py-10.,px+23.,py-16.,Rojo,2.);
        }
    }
    p.Caja(cu-47.,yy+.325*h,94.,9.,0x6E9AAE);
    p.Caja(ph-8.,y+.18*h,16.,h*.523,0x7295AB);
    p.Caja(ph-6.,y+.655*h,12.,h*.04,Palido);
    p.Caja(base-13.,y+.175*h,26.,.18*h,0x5178A2);
    p.Caja(base-5.,y+.35*h,10.,.063*h,Cielo);
    for(int j=0;j<6;j++)p.Caja(base-12.,y+(.181+.028*j)*h,9.,2.,Cielo);
    p.Txt(base-75.,y+.065*h,TEXT("Base"),15.,Cielo,true,150.,1);
    p.Txt(ph-75.,y+.065*h,TEXT("Sensor de pH"),15.,Palido,true,150.,1);
    if(segundo)Circulo(p,base,y+(.42+.133*FMath::Frac(t))*h,5.,Cielo);
    const double l=x+.597*w;
    p.Linea2(ph+8.,y+.21*h,l-14.,y+.21*h,Gris,2.);
    p.Caja(l-14.,y+.21*h-3.,6.,6.,Gris);
    p.Txt(l,y+.17*h,TEXT("Control del medio"),17.,Palido,true,w*.365);
    p.Parrafo(l,y+.30*h,w*.36,segundo?
       TEXT("El equipo agrega base para compensar el ácido. Así mantiene el pH elegido."):
       TEXT("La lipasa libera ácidos grasos. Una parte cede protones al agua."),15.,Gris,4);
    p.Caja(l,y+.592*h,w*.36,.224*h,Fondo);
    p.Txt(l+17.,y+.631*h,segundo?TEXT("SEÑAL DE ACTIVIDAD"):TEXT("SIN COMPENSACIÓN"),12.,Miel,true,w*.36-32.);
    p.Txt(l+17.,y+.71*h,segundo?TEXT("Base por minuto"):TEXT("El pH tiende a bajar"),17.,Palido,true,w*.36-32.);
    p.Txt(cu-an*.6,y+h*.91,TEXT("Grasa dispersa en agua"),12.,Aqua,true,an*1.2,1);
    d.Ficha(p,TEXT("ENZIMA"),TEXT("Lipasa gástrica"),TEXT("PRODUCTOS DE INTERÉS"),TEXT("Ácidos grasos"),
        TEXT("Una misma cantidad de ácidos grasos puede liberar distintas cantidades de protones según el medio. Hay que conocer esa fracción para interpretar la base consumida."),Miel);
    Pie(d,p,TEXT("Principio del método. El número de gotas y de partículas en el dibujo es ilustrativo."));
}
static void Estabilidad(D& d,P& p){
    const auto& a=d.Lienzo;
    const auto& k=d.PasoActual().Id;
    const double x=a.X+32.,y=a.Y+71.,w=a.W-64.,h=a.H-130.;
    const double g=x+w*.166,r=w*.501;
    Cinta(d,p,TEXT("Tiempo hasta conservar la mitad de la actividad"),TEXT("LIPASA   /   JUGO GÁSTRICO"));
    Marco(p,x,y,w,h,Aqua);
    p.Txt(x+25.,y+17.,TEXT("Dos resultados en minutos"),16.,Palido,true,.57*w);
    p.Txt(x+w*.635,y+19.,TEXT("Estimación y variación publicada"),13.,Gris,false,.365*w-26.,2);
    double z=y+.51*h;
    for(int i=0;i<=60;i+=10){
        double xx=g+i*r/60.;
        p.Linea2(xx,y+.188*h,xx,z,Regla,1.3);
        p.Txt(xx-32.,z+5.,FString::FromInt(i),12.,Gris,false,64.,1);
    }
    p.Txt(g+r+27.,z+5.,TEXT("minutos"),12.,Gris,false,156.);
    for(int i=0;i<2;i++){
        double media=i?24.:43.,error=i?18.:9.,cy=y+(.247+.177*i)*h;
        uint32 color=i?Cielo:Miel;
        p.Txt(x+26.,cy-13.,i?TEXT("pH 8"):TEXT("pH 1"),16.,Palido,true,w*.126);
        double m=g+r*media/60.,ex=r*error/60.;
        p.Linea2(m-ex,cy,m+ex,cy,color,3.);
        for(double xx:{m-ex,m+ex})p.Linea2(xx,cy-9.,xx,cy+9.,color,2.);
        Circulo(p,m,cy,7.,color);
        p.Txt(x+.733*w,cy-16.,i?TEXT("24 ± 18 min"):TEXT("43 ± 9 min"),19.,color,true,w*.256);
    }
    const bool horas=k==TEXT("masde");
    p.Caja(x+18.,y+.636*h,w-36.,.30*h,Fondo);
    p.Txt(x+32.,y+.67*h,TEXT("OTRO INTERVALO   /   HORAS"),12.,Aqua,true,w*.525);
    p.Txt(x+32.,y+.77*h,TEXT("pH 3 a 5"),17.,Palido,true,w*.18);
    if(horas){
        p.Txt(x+.235*w,y+.756*h,TEXT("Más de 24 h"),20.,Aqua,true,w*.24);
        const double gx=x+.52*w,gy=y+.807*h;
        p.Linea2(gx,gy-14.,gx,gy+14.,Aqua,2.);
        Flecha(p,gx+4.,gy,gx+w*(.12+.28*Progreso(d.Fase)),Aqua);
        p.Txt(gx-106.,gy+17.,TEXT("24 h"),11.,Aqua,true,212.,1);
    }else p.Txt(x+.235*w,y+.772*h,TEXT("¿Alcanzaron 24 horas para llegar a la mitad?"),15.,Gris,false,w*.706);
    d.Ficha(p,TEXT("QUÉ SE MIDIÓ"),TEXT("Pérdida de actividad"),TEXT("MUESTRA"),TEXT("Jugo gástrico humano"),
        horas?TEXT("Solo conocemos un límite inferior. La mitad se alcanzaría después de 1 440 minutos. No hay un valor exacto para dibujar un punto."):
        TEXT("Los dos puntos se leen en minutos. Las líneas muestran el término ± comunicado en el resumen. Ahí no se especifica el tipo de dispersión."),Aqua);
    Pie(d,p,TEXT("Ville y cols.   /   2002   ·   Estudio fuera del organismo. El resultado en horas tiene su propia escala."));
}

static void Bandas(D& d,P& p){
    const auto& a=d.Lienzo;
    const auto& k=d.PasoActual().Id;
    const double x=a.X+33.,y=a.Y+70.,w=a.W-66.,h=a.H-129.;
    Cinta(d,p,TEXT("Buscar fragmentos de la lipasa"),TEXT("INMUNOTRANSFERENCIA   /   ESQUEMA"),Lila);
    Marco(p,x,y,w*.47,h,Lila);
    Marco(p,x+.50*w,y,w*.50,h,Miel);
    const double gx=x+.105*w,gy=y+.21*h,an=.309*w,al=.578*h;
    p.Txt(x+24.,y+16.,TEXT("Lectura de dos patrones posibles"),16.,Palido,true,.46*w-48.);
    p.Txt(x+24.,y+51.,TEXT("Ejemplos dibujados para aprender a leer bandas"),12.,Gris,false,.46*w-38.);
    p.Caja(gx,gy,an,al,0x1A364D);
    p.Caja(gx+an*.5,gy,1.5,al,0x28445A);
    p.Txt(x+10.,gy+10.,TEXT("Mayor"),12.,Cielo,false,.09*w,1);
    p.Txt(x+10.,gy+al-25.,TEXT("Menor"),12.,Cielo,false,.09*w,1);
    p.Linea2(x+.057*w,gy+34.,x+.057*w,gy+al-37.,Cielo,1.5);
    for(double m:{-.006,.006})p.Linea2(x+w*(.057+m),gy+al-47.,x+.057*w,gy+al-37.,Cielo,1.5);
    double u=k==TEXT("integridad")?Progreso(d.Fase):1.;
    for(int i=0;i<2;i++){
        const double m=gx+(i?.75:.25)*an,b=gy+al*(i?.73:.285)*u;
        p.Caja(m-.123*an,b-6.,an*.246,12.,Lila,.25f);
        p.Caja(m-.123*an,b-3.,an*.246,6.,Lila);
        p.Txt(m-an*.245,gy+al+5.,i?TEXT("Fragmento"):TEXT("Completa"),12.,Lila,true,an*.49,1);
    }
    p.Txt(x+14.,y+h-45.,TEXT("La flecha indica masa aparente decreciente"),12.,Cielo,false,w*.47-28.,1);
    const double z=x+w*.50+26.,pw=w*.50-52.;
    p.Txt(z,y+16.,TEXT("Cómo interpretar la señal"),16.,Palido,true,pw);
    const TCHAR* q[]={TEXT("Separar"),TEXT("Reconocer"),TEXT("Comparar con la actividad")};
    const TCHAR* t[]={TEXT("Las proteínas migran en un gel según sus propiedades."),TEXT("Un anticuerpo permite localizar material procedente de la lipasa."),TEXT("Se contrasta ese patrón con cuánto trabajo catalítico queda.")};
    for(int i=0;i<3;i++){
        double py=y+h*(.187+i*.259);
        p.Txt(z,py,FString::FromInt(i+1)+TEXT("     ")+q[i],15.,Miel,true,pw);
        p.Parrafo(z+30.,py+31.,pw-30.,t[i],14.,Gris,3);
    }
    if(k==TEXT("integridad"))d.Ficha(p,TEXT("SEPARACIÓN"),TEXT("Electroforesis"),TEXT("IDENTIFICACIÓN"),TEXT("Anticuerpos"),
        TEXT("Una banda a menor masa puede corresponder a un fragmento que conserva la región reconocida. Para identificarlo hay que contrastarlo con los controles."),Lila);
    else if(k==TEXT("resultados"))d.Ficha(p,TEXT("ACTIVIDAD"),TEXT("Puede perderse primero"),TEXT("MUCHA ACIDEZ"),TEXT("Degradación por pepsina"),
        TEXT("En algunas condiciones se perdió actividad sin un corte previo detectable. Con mucha acidez los autores también observaron degradación."),Miel);
    else d.Ficha(p,TEXT("HIPÓTESIS"),TEXT("Más sitios accesibles"),TEXT("POR COMPROBAR"),TEXT("Ubicación de cada corte"),
        TEXT("Un cambio de forma podría dejar expuestas regiones antes protegidas de la pepsina. Una banda por sí sola no identifica los enlaces que se rompieron."),Miel);
    Pie(d,p,TEXT("Ville y cols.   /   2002   ·   El dibujo enseña a leer el método. Las bandas originales no se reproducen."),Lila);
}
static void Episodios(D& d,P& p){
    const auto& a=d.Lienzo;
    const bool total=d.PasoActual().Id==TEXT("limite");
    const double x=a.X+35.,y=a.Y+74.,w=a.W-70.,h=a.H-141.;
    const double l=x+w*.21,an=w*.596;
    Cinta(d,p,total?TEXT("Cantidad total de episodios"):TEXT("Qué fracción de los episodios fue ácida"),TEXT("VELA   /   12 PARTICIPANTES"),Rojo);
    Marco(p,x,y,w,h,Rojo);
    p.Txt(x+24.,y+20.,total?TEXT("Se cuentan todos los episodios registrados"):TEXT("Cada barra equivale al total de su período"),17.,Palido,true,w*.74);
    p.Caja(x+w*.77,y+24.,12.,12.,Rojo);
    p.Txt(x+w*.77+22.,y+18.,TEXT("Ácidos"),13.,Rojo,false,w*.18);
    p.Caja(x+w*.77,y+50.,12.,12.,0x638DC3);
    p.Txt(x+w*.77+22.,y+44.,TEXT("No ácidos"),13.,Cielo,false,w*.18);
    int top=total?300:100;
    for(int j=0;j<=5;j++){
        const double xx=l+j*an/5.;
        p.Linea2(xx,y+.26*h,xx,y+.826*h,Regla,1.4);
        p.Txt(xx-50.,y+.84*h,FString::FromInt(j*top/5)+(total?TEXT(""):TEXT(" %")),13.,Gris,false,100.,1);
    }
    for(int i=0;i<2;i++){
        const int n=i?261:217,ac=i?7:98;
        double cy=y+h*(.371+i*.283),factor=total?an/300.:an/n;
        p.Txt(x+21.,cy-25.,i?TEXT("Durante"):TEXT("Antes"),16.,Palido,true,w*.18);
        p.Txt(x+21.,cy+3.,i?TEXT("Con omeprazol"):TEXT("Sin omeprazol"),12.,Gris,false,w*.18);
        if(i&&d.Fase<.22&&!total)continue;
        p.Caja(l,cy-21.,n*factor,42.,0x638DC3);
        p.Caja(l,cy-21.,ac*factor,42.,Rojo);
        p.Txt(l,cy+24.,i?TEXT("7 ácidos de 261"):TEXT("98 ácidos de 217"),13.,Palido,true,an);
        p.Txt(l+an+20.,cy-20.,total?FString::FromInt(n):i?TEXT("3 %"):TEXT("45 %"),23.,total?Palido:Rojo,true,w*.161);
    }
    if(total)d.Ficha(p,TEXT("TOTAL   /   ANTES Y DURANTE"),TEXT("217 y 261 episodios"),TEXT("DIFERENCIA TOTAL"),TEXT("No significativa"),
        TEXT("La comparación del total no demostró un cambio con significación estadística. Los números tampoco prueban que la cantidad sea idéntica."),Cielo);
    else d.Ficha(p,TEXT("PORCENTAJE ÁCIDO   /   ANTES"),TEXT("98 de 217  ·  45 %"),TEXT("DURANTE EL TRATAMIENTO"),TEXT("7 de 261  ·  3 %"),
        TEXT("Se cuentan episodios. Una persona puede aportar varios. Los porcentajes se redondean al entero más cercano. Para ver la cantidad total hay que cambiar la escala."),Rojo);
    Pie(d,p,TEXT("Vela y cols.   /   2001   ·   Figura 5   ·   Impedancia y pH tras la comida. Las barras agrupan episodios."));
}
static void Sintesis(D& d,P& p){
    const auto& a=d.Lienzo;
    const double x=a.X+32.,y=a.Y+66.,w=a.W-64.,h=a.H-125.;
    const bool regreso=d.PasoActual().Id==TEXT("cierre");
    Cinta(d,p,TEXT("La pregunta determina la medición"),TEXT("DEL ENLACE AL ÓRGANO"),Aqua);
    const TCHAR* escala[]={TEXT("Estructura"),TEXT("Función"),TEXT("Integridad"),TEXT("Órgano")};
    const TCHAR* pregunta[]={TEXT("¿Dónde se une?"),TEXT("¿Trabaja la enzima?"),TEXT("¿Hay fragmentos?"),TEXT("¿Qué vuelve a subir?")};
    const TCHAR* dato[]={TEXT("Posiciones en el cristal"),TEXT("Velocidad de la reacción"),TEXT("Bandas identificadas"),TEXT("Movimiento y acidez")};
    const TCHAR* tecnica[]={TEXT("Difracción de rayos X"),TEXT("Absorbancia o pH-stat"),TEXT("Inmunotransferencia"),TEXT("Impedancia y pH")};
    const uint32 c[]={Miel,Aqua,Lila,Rojo};
    int elegida=regreso?3:FMath::Min(2,FMath::FloorToInt(3.*d.Fase));
    const double sep=h*.222;
    p.Txt(x+20.,y+8.,TEXT("ESCALA"),12.,Gris,true,w*.15);
    p.Txt(x+w*.183,y+8.,TEXT("PREGUNTA"),12.,Gris,true,w*.242);
    p.Txt(x+w*.452,y+8.,TEXT("TÉCNICA"),12.,Gris,true,w*.237);
    p.Txt(x+w*.719,y+8.,TEXT("OBSERVACIÓN"),12.,Gris,true,w*.263);
    for(int j=0;j<4;j++){
        const double yy=y+.10*h+sep*j;
        p.Caja(x,yy,w,sep-8.,j==elegida?0x1A3746:0x122636);
        p.Caja(x,yy,4.,sep-8.,c[j]);
        const double ty=yy+sep*.5-15.;
        p.Txt(x+20.,ty,escala[j],15.,c[j],true,w*.173-23.);
        p.Txt(x+w*.183,ty,pregunta[j],14.,Palido,j==elegida,w*.253);
        p.Txt(x+w*.452,ty,tecnica[j],14.,Palido,j==elegida,w*.251);
        p.Txt(x+w*.719,ty,dato[j],14.,Palido,j==elegida,w*.266);
    }
    if(regreso)d.Ficha(p,TEXT("SÍNTOMAS"),TEXT("Los relata la persona"),TEXT("REGISTRO INSTRUMENTAL"),TEXT("Episodios y acidez"),
        TEXT("La sonda ayuda a relacionar los episodios con los síntomas que refiere la persona. La forma de las proteínas se investiga con otros métodos."),Rojo);
    else d.Ficha(p,TEXT("QUÉ SE ESTUDIA"),escala[elegida],TEXT("QUÉ SE OBSERVA"),dato[elegida],
        TEXT("La pérdida de actividad puede aparecer sin detectar fragmentos. Para relacionar los dos hechos se necesitan mediciones diferentes."),c[elegida]);
    Pie(d,p,TEXT("Cada fila responde una pregunta. Los datos proceden de experimentos y participantes distintos."));
}
}
void FAstraPepsina::Instrumentos(L& d,P& p){
    using namespace AstraLecturaGastrica;
    const FString& m=d.PasoActual().Modo;
    if(m==TEXT("optica"))Optica(d,p);
    else if(m==TEXT("actividad"))Actividad(d,p);
    else if(m==TEXT("resultado"))Resultado(d,p);
    else if(m==TEXT("phstat"))TituloBase(d,p);
    else if(m==TEXT("lipmed"))Estabilidad(d,p);
    else if(m==TEXT("integridad"))Bandas(d,p);
    else if(m==TEXT("sonda"))Episodios(d,p);
    else Sintesis(d,p);
}