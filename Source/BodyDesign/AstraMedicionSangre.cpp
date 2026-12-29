#include "AstraMedicionSangre.h"
#include "AstraCanalCOX.h"
#include "AstraHemostasia.h"

namespace AstraMedicionSangre {
using V=FVector;
using E=FAstraDibujo;
using P=FAstraPintor;
constexpr uint32 Fondo=0x071420,Tinta=0xF0F6F8,Placa=0x12293A,Filo=0x30495D,Gris=0xACC1CC;
constexpr uint32 Cian=0x80E4D7,Azul=0x98C9FF,Oro=0xFFCB85,Rojo=0xFF9084;
constexpr double Ang=UE_DOUBLE_PI*2.;
static double Suave(double t,double a,double b){return FMath::SmoothStep(a,b,t);}
static FColor Vela(uint32 color,double luz=1.){
    const FLinearColor base=AstraColor(color)*float(luz);
    auto c=base.ToFColor(false);c.A=255;return c;
}
// Superficie de revolución con normales del perfil. La columna útil tiene
// sección constante para que el 38,6 % volumétrico ocupe 38,6 % de su largo.
struct Perfil {
    double Radio,Z;
};
static void Torno(E& e,const TArray<Perfil>& linea,uint32 tono,double z0=0.,double inicio=0.,double fin=Ang,int n=120,double brillo=.2,bool corrugado=false){
    auto& g=e.Piel[e.Capa];const int32 base=g.V.Num(),s=n+1;
    for(int j=0;j<linea.Num();++j){
        const auto& eje=linea[j];const auto& ant=linea[FMath::Max(0,j-1)];const auto& sig=linea[FMath::Min(linea.Num()-1,j+1)];
        const double dr=sig.Radio-ant.Radio,dz=sig.Z-ant.Z;
        for(int i=0;i<=n;++i){
            const double a=FMath::Lerp(inicio,fin,double(i)/n),u=FMath::Cos(a),v=FMath::Sin(a);
            const double d=corrugado?.018*FMath::Sin(37.*a):0.;
            const V normal=V(dz*u,dz*v,-dr).GetSafeNormal();
            const double f=.93+.065*FMath::Cos(4.*a+.06*eje.Z)+brillo*FMath::Pow(FMath::Max(0.,FMath::Cos(a+1.16)),138.);
            const auto c=Vela(tono,f);
            g.Vertice(V((eje.Radio+d)*u,(eje.Radio+d)*v,z0+eje.Z),normal,c);
            if(i==0||j==0)continue;
            const int p=base+j*s+i;
            g.Cara(p-s-1,p-s,p);g.Cara(p-s-1,p,p-1);
        }
    }
}
static void Aro(E& e,double z,double r,double alto,uint32 tinta){
    Torno(e,{{r-.018,-alto*.5},{r,-alto*.39},{r,alto*.39},{r-.018,alto*.5}},tinta,z);
}
static void Tubo(E& e,bool suero,double f,double t,V& centro,double& alto,double& giro,double& eleva){
    const double z=suero?2.54:6.*.386;
    const double frente=suero?(-.54+.35*Suave(f,6.,7.75)):(.25-.64*Suave(f,0.,2.9));
    const double grad=frente*10.+FMath::Sin(.42*t)*2.;
    giro=90.+grad;eleva=4.2;
    const double ver=suero?Suave(f,6.67,7.83)*(1.-Suave(f,9.16,10.05)):
                               Suave(f,1.28,2.63)*(1.-Suave(f,5.88,6.83));
    const double destino=suero?4.16:2.77;
    centro=V(0.,0.,FMath::Lerp(3.06,destino,ver));
    alto=FMath::Lerp(9.76,suero?6.64:8.05,ver);
    // Dos vistas distintas. En suero el material inferior es un coágulo esquemático.
    // En hematocrito el indicador y la longitud corresponden a una fracción medida.
    const uint32 oscuro=suero?0x701820:0x89212C,claro=suero?0xDBA650:0xDFB760;
    Torno(e,{{.002,0.},{.623,0.},{.647,.025},{.65,z-.016},{.64,z},{.002,z}},oscuro,0.,0.,Ang,144,.76);
    if(!suero)Aro(e,z+.016,.656,.043,0xF5E6BF);
    const double min=z+(suero?.0:.039);
    Torno(e,{{.002,min},{.641,min},{.65,min+.017},{.65,5.89},{.65,6.},{.62,6.005},{.57,5.961},{.38,5.952},{.002,5.952}},claro,0.,0.,Ang,144,.48);
    Torno(e,{{.003,-.165},{.594,-.165},{.654,-.128},{.713,-.066},{.716,.045},{.65,.045}},0x88B2C9);
    // Solo se deja la pared posterior del recipiente, con bordes pulidos.
    Torno(e,{{.715,.035},{.715,6.291},{.709,6.36},{.68,6.37},{.672,6.292},{.672,.04}},0x89ADBE,0.,-.081,UE_DOUBLE_PI+.081,110,.28);
    for(double a:{-.081,UE_DOUBLE_PI+.081}){
        const V va(.701*FMath::Cos(a),.701*FMath::Sin(a),.04);
        e.Tubo({va,va+V(0.,0.,6.26)},.024,0xA9D1E0,9);
    }
    // La pared delantera aporta reflejos de borde sin tapar la graduación.
    e.Capa=1;
    Torno(e,{{.71,.055},{.71,6.274}},0xACDEEA,0.,UE_DOUBLE_PI+.075,Ang-.075,166,.3);
    e.Capa=0;
    for(double a:{4.016,5.738}){
        const auto veta=[a,&e](double z0,double z1,double ancho){
            Torno(e,{{.714,z0},{.716,z0+.06},{.716,z1-.06},{.714,z1}},0xBDDBE1,0.,a-ancho,a+ancho,5,.12);
        };
        veta(.28,1.84,.014);veta(2.02,5.77,.009);
    }
    Aro(e,6.254,.735,.185,0x9BBACD);
    Torno(e,{{.714,6.28},{.783,6.33},{.786,6.42},{.794,6.94},{.759,7.01}},suero?0xA93228:0x69539A,0.,0.,Ang,222,.1,true);
    Torno(e,{{.75,6.97},{.758,7.03},{.696,7.08},{.56,7.079},{.476,7.028},{.001,7.028}},suero?0xC24B3E:0x775FAA);
    Aro(e,6.32,.798,.085,suero?0xD06150:0xA890C5);
    if(suero){
        for(int j=0;j<6;j++){
            const double a=Ang*j/6.;
            e.Bola(V(.346*FMath::Cos(a),.346*FMath::Sin(a),z-.024),V(.279,.282,.113+.044*FMath::Sin(a)),0x76141C,FRotator(0.,j*60.,0.),12);
        }
        e.Rotulo(V(-.39,-.51,4.89),TEXT("Suero"),1,.32,Oro);
        e.Rotulo(V(.44,-.43,2.46),TEXT("Coágulo"),-1,-.31,Rojo);
        e.Rotulo(V(.305,-.576,3.97),TEXT("Se mide el B2"),-1,.442,Cian);
    }else{
        for(int j=0;j<=20;j++){
            const bool largo=j%2==0;const double alt=.30*j;
            e.Tubo({V(-.639,-.381,alt),V(largo?-.385:-.52,-.601,alt)},largo?.012:.008,0xE9F4ED,6);
        }
        e.Tubo({V(.74,-.087,.0),V(.945,-.087,.0),V(.945,-.087,z),V(.74,-.087,z)},.018,Rojo,7);
        e.Rotulo(V(-.299,-.573,4.8),TEXT("Plasma"),1,.48,Oro);
        e.Rotulo(V(.23,-.607,z+.021),TEXT("Capa leucoplaquetaria"),-1,.64,Azul);
        e.Rotulo(V(-.279,-.577,1.08),TEXT("Glóbulos rojos"),1,-.16,Rojo);
        e.Rotulo(V(.946,-.087,z*.42),TEXT("38,6 %"),-1,-.031,Rojo);
    }
}


// Cizalla entre dos placas. Células de 7,4 µm como trazadores dentro del campo
// de velocidad idealizado. No se infiere reología a partir del hematocrito.
static void Capas(E& e,double f,double t,V& centro,double& alto,double& giro,double& eleva){
    constexpr double u=1.e-4;
    const double fase=1.26*t,dx=9.8*FMath::Sin(fase);
    giro=79.+13.*Suave(f,7.06,8.92);eleva=12.4;
    centro=V(.37*dx,0.,0.)*u;alto=91.*u;
    const auto placa=[&](double z,double x,bool superior){
        e.Caja(V(x,0.,z)*u,V(34.,13.6,1.28)*u,superior?0x568A9F:0x52616D);
        for(int i=-3;i<=3;i++){
            const V inicio=V(x+9.*i,-13.8,z)*u;
            e.Tubo({inicio-V(0.,0.,u),inicio+V(0.,0.,u)},.155*u,superior?Cian:Gris,8);
        }
    };
    placa(-18.28,0.,false);placa(18.28,dx,true);
    for(int j=0;j<4;j++){
        const double z=j*8.-12.;
        const double x=dx*(17.+z)/34.;
        for(int k=0;k<2;k++)for(int i=-3;i<=3;i++){
            const double a=(j+3*k)*3.54+i*7.43;
            const V cr=V(x+i*8.1+.3*FMath::Sin(a),-6.08+11.*k+1.43*FMath::Cos(a),z+.63*FMath::Sin(.31*a))*u;
            e.Hematie(cr,3.67*u,.68,FRotator(25.*FMath::Cos(.5*a)+dx*1.84,31.*FMath::Cos(a),16.+12.*FMath::Sin(a)));
        }
    }
    // Unas motas suspendidas y el contorno siguen la misma transformación
    // que las células para separar el desplazamiento de la rotación de cámara.
    for(int j=0;j<7;++j){
        const double z=-15.+5.*j,x=dx*(17.+z)/34.;
        for(int k=0;k<12;k++){
            const double a=j*13.76+k*.634;
            e.Bola(V(x-24.2+4.36*k+.6*FMath::Cos(a*6.7),-10.75+.52*FMath::Cos(a),z+1.4*FMath::Sin(a*2.8))*u,V(.155*u),0xC39F64,FRotator::ZeroRotator,7);
        }
    }
    e.Capa=1;
    for(double lado:{1.,-1.}){
        const V a0(lado*28.5,-11.,-16.8),a1(lado*28.5+dx,-11.,16.8);
        e.Tubo({a0*u,a1*u},.23*u,0xFEC67D,9);
    }
    e.Capa=0;
    e.Rotulo(V(13.+dx,-13.7,18.28)*u,TEXT("Placa móvil"),-1,.42,Cian);
    e.Rotulo(V(-18.,-13.7,-18.28)*u,TEXT("Placa fija"),1,-.55,Gris);
}
void Construir(E& e,int32 tema,double f,double t,V& centro,double& alto,double& giro,double& eleva){
    if(tema==7&&f>=2.&&f<4.){
        AstraCanalCOX::Construir(e,f,t,centro,alto,giro,eleva);return;
    }
    if(tema==7&&f<6.){
        double instante=0.,bloqueo=0.;
        AstraHemostasia::Guiar(83,f,t,centro,alto,giro,eleva,instante,bloqueo);
        AstraHemostasia::Construir(e,instante,2,bloqueo,alto*1.e4,83,f);
        return;
    }
    if(tema==11&&f>=7.&&f<9.){Capas(e,f,t,centro,alto,giro,eleva);return;}
    Tubo(e,tema==7,f,t,centro,alto,giro,eleva);
}
struct Lamina {
    P& p;
    double x,y,s;
    void caja(double a,double b,double w,double h,uint32 tono)const{p.Caja(x+a*s,y+b*s,w*s,h*s,tono);}
    void txt(double a,double b,double w,const FString& texto,double t,uint32 color=Tinta,bool negrita=false,int32 alin=0)const{
        p.Txt(x+a*s,y+b*s,texto,t*s,color,negrita,w*s,alin);
    }
    void par(double a,double b,double w,const FString& texto,double t,uint32 color=Tinta,int filas=3)const{
        p.Parrafo(x+a*s,y+b*s,w*s,texto,t*s,color,filas);
    }
    void boton(double a,double b,double w,const FString& texto,const FString& orden,bool activo)const{
        p.Boton(x+a*s,y+b*s,w*s,38.*s,texto,TEXT("ver.cli.")+orden,activo,11.5*s);
    }
    void dato(double b,const FString& numero,const FString& etiqueta,const FString& valor,uint32 color,bool elegido)const{
        caja(26.,b,564.,56.,elegido?0x163347:0x0D202F);
        if(elegido)caja(26.,b,3.,56.,color);
        txt(42.,b+16.,32.,numero,12.8,elegido?color:Gris,true);
        txt(85.,b+14.,203.,etiqueta,14.1,elegido?Tinta:Gris,true);
        txt(279.,b+15.,295.,valor,13.4,elegido?color:Tinta,elegido,2);
    }
    void regla(double min,double max,double lo,double hi,double dato,double b,double alpha,const TCHAR* izquierda,const TCHAR* derecha,const TCHAR* centro)const{
        auto pos=[min,max](double val){return 51.+514.*(val-min)/(max-min);};
        const double x0=pos(lo),x1=pos(hi),xm=pos(dato);
        caja(51.,b-1.,514.,2.,Filo);
        caja(x0,b-4.,x1-x0,8.,0x337D7B);
        const uint32 tinta=dato<lo||dato>hi?Oro:Cian;
        caja(x0-1.,b-7.,2.,14.,Cian);caja(x1-1.,b-7.,2.,14.,Cian);
        txt(x0-32.,b+13.,64.,izquierda,11.7,Gris,false,1);txt(x1-32.,b+13.,64.,derecha,11.7,Gris,false,1);
        if(alpha>0.){
            const double mov=26.*alpha;
            caja(xm-1.4,b-mov,2.8,9.+mov,tinta);caja(xm-4.,b-4.,8.,8.,tinta);
            txt(FMath::Clamp(xm-55.,26.,480.),b-23.-mov,110.,centro,14.5,tinta,true,1);
        }
    }
};
static void Plaquetas(const Lamina& l,double f){
    l.txt(25.,16.,566.,TEXT("FARMACOLOGÍA    /    PLAQUETA"),12.3,Cian,true);
    l.txt(25.,42.,565.,TEXT("De la aspirina a una medición"),21.5,Tinta,true);
    const int i=f<4.?0:f<6.?1:2;
    l.dato(93.,TEXT("01"),TEXT("Enzima COX-1"),TEXT("Acetilación irreversible"),Oro,i==0);
    l.dato(154.,TEXT("02"),TEXT("Tromboxano A₂"),TEXT("Se produce menos señal"),Rojo,i==1);
    l.dato(215.,TEXT("03"),TEXT("Tromboxano B₂"),TEXT("Producto más estable"),Cian,i==2);
    if(f<6.){
        const TCHAR* donde=f<2.?TEXT("En la pared de la arteria"):f<3.?TEXT("Cristal humano   ·   6Y3C"):f<4.?TEXT("Cristal ovino   ·   1PTH"):TEXT("En la plaqueta activada");
        const TCHAR* como=f<2.?TEXT("El tromboxano A₂ ayuda a atraer y activar más plaquetas. Los puentes entre ellas y la señal química cumplen funciones distintas."):
          f<3.?TEXT("Seguí la entrada del canal hacia la serina. En esta estructura de COX-1 humana se ve el sitio antes de la modificación."):
          f<4.?TEXT("Un análogo bromado de aspirina dejó un grupo bromoacetilo unido a la serina. El ácido salicílico se ve separado, hacia la entrada."):
          TEXT("La enzima modificada pierde su actividad. Baja la producción de tromboxano A₂ y se debilita una señal que activa a otras plaquetas.");
        l.txt(26.,303.,564.,donde,17.2,Oro,true);
        l.par(26.,349.,552.,como,15.,Tinta,4);
        l.caja(26.,474.,564.,1.,Filo);
        l.par(26.,491.,558.,(f>=2.&&f<4.)?TEXT("Dos estructuras por difracción de rayos X, en especies distintas. El movimiento es de cámara."):TEXT("Las esferas naranjas representan tromboxano A₂. Las azules son otra señal, el ADP."),13.3,Gris);
    }else{
        l.txt(26.,298.,564.,TEXT("Tromboxano B₂ en suero    ·    ng/mL"),15.6,Tinta,true);
        l.txt(26.,328.,564.,TEXT("30 pacientes coronarios tratados con aspirina"),13.4,Gris);
        l.regla(.0,47.5,.15,47.,3.1,417.,Suave(f,7.68,8.25),TEXT("0,15"),TEXT("47"),TEXT("3,1"));
        l.txt(26.,464.,564.,f<7.7?TEXT("Desde el mínimo hasta el máximo observados"):TEXT("Mediana de las 30 mediciones"),13.6,Cian,true);
        const TCHAR* pie=f<9.?TEXT("El intervalo muestra los extremos publicados. El estudio encontró valores distintos entre personas."):f<10.?TEXT("Al ordenar los 30 valores, la mediana queda entre las posiciones 15 y 16. El largo del eje expresa concentración."):TEXT("Es una medida de actividad plaquetaria. Para estudiar la mortalidad hacen falta desenlaces clínicos.");
        l.par(26.,493.,563.,pie,13.5,Tinta,3);
    }
}

static void Hemograma(const Lamina& l,double f){
    const bool cuenta=f>=6.&&f<7.,visco=f>=7.&&f<9.;
    l.txt(25.,16.,566.,TEXT("VENAS ABDOMINALES    /    AL INGRESO"),12.2,Cian,true);
    l.txt(25.,43.,565.,TEXT("Qué midió el hemograma"),21.5,Tinta,true);
    l.txt(43.,94.,251.,TEXT("Determinación"),12.6,Gris,true);
    l.txt(261.,94.,123.,TEXT("Paciente"),12.6,Gris,true,2);
    l.txt(393.,94.,180.,TEXT("Intervalo local"),12.6,Gris,true,2);
    auto fila=[&](double y,const TCHAR* nom,const TCHAR* dato,const TCHAR* rango,bool activa,uint32 color){
        l.caja(26.,y,564.,56.,activa?0x163347:0x0D202F);
        if(activa)l.caja(26.,y,3.,56.,color);
        l.txt(44.,y+15.,216.,nom,13.9,activa?Tinta:Gris,true);
        l.txt(255.,y+14.,129.,dato,15.,activa?color:Tinta,true,2);
        l.txt(389.,y+15.,184.,rango,13.1,Gris,false,2);
    };
    fila(126.,TEXT("Hematocrito"),TEXT("38,6 %"),TEXT("41 a 53 %"),f<6.,Oro);
    fila(187.,TEXT("Plaquetas por µL"),TEXT("255 000"),TEXT("150 000 a 400 000"),cuenta,Cian);
    if(f<7.){
        l.txt(26.,277.,564.,cuenta?TEXT("Plaquetas por microlitro"):TEXT("Volumen de glóbulos rojos   ·   %"),15.6,Tinta,true);
        if(cuenta)l.regla(80000.,460000.,150000.,400000.,255000.,368.,1.,TEXT("150 mil"),TEXT("400 mil"),TEXT("255 mil"));
        else l.regla(32.,56.,41.,53.,38.6,368.,Suave(f,.32,1.25),TEXT("41"),TEXT("53"),TEXT("38,6"));
        l.txt(26.,423.,561.,cuenta?TEXT("Dentro del intervalo local"):f<4.?TEXT("38,6 de cada 100 unidades de volumen"):TEXT("2,4 puntos porcentuales por debajo del límite"),14.8,cuenta?Cian:Oro,true);
        l.par(26.,466.,555.,cuenta?TEXT("El recuento indica cuántas plaquetas hay en un volumen de sangre. Por sí solo no revela si se formó un trombo."):
            TEXT("La franja azul verdosa representa el intervalo del hospital. La marca ámbar indica el valor de esta persona."),14.,Gris,4);
    }else{
        l.txt(26.,281.,561.,visco?TEXT("Viscosidad aparente   ·   Sin medir"):TEXT("Trombofilia   ·   Otra pregunta"),16.,Oro,true);
        l.par(26.,330.,558.,visco?TEXT("Una placa se mueve sobre la otra y arrastra las capas de líquido. Para estimar la viscosidad habría que medir también la fuerza tangencial por unidad de área."):
            TEXT("Para buscar una predisposición hereditaria, los médicos contaban con un estudio genético previo. La variante que describieron afecta al gen F2."),14.5,Tinta,5);
        l.caja(26.,465.,564.,1.,Filo);
        l.par(26.,486.,558.,visco?TEXT("Ejemplo de cizalla. La respuesta de la sangre puede variar con la rapidez del deslizamiento entre capas."):TEXT("Una predisposición y una propiedad física del flujo responden a preguntas distintas."),13.5,Gris);
    }
}
void Panel(P& p,int32 tema,double f,double x,double y,double w,double h,bool cine){
    const bool asa=tema==7;
    p.Caja(x,y,w,h,Fondo,.992f);p.Caja(x,y,1.,h,Filo);
    const double s=FMath::Min(w/616.,h/(cine?616.:652.));
    const Lamina l{p,x+.5*(w-s*616.),y+.5*(h-s*(cine?616.:652.)),s};
    if(asa)Plaquetas(l,f);else Hemograma(l,f);
    l.caja(26.,565.,564.,1.,Filo);
    l.txt(26.,578.,564.,asa?TEXT("RCSB PDB 6Y3C y 1PTH   ·   Estudio PMID 16890573"):TEXT("Ahmad y cols.   ·   Tabla 1   ·   Datos de una persona"),11.9,Gris);
    if(cine)return;
    const TCHAR* nombres[]={TEXT("Plaqueta"),TEXT("Humana"),TEXT("Ovina"),TEXT("Señal"),TEXT("Suero")};
    const TCHAR* filas[]={TEXT("Volumen"),TEXT("Intervalo"),TEXT("Conteo"),TEXT("Flujo"),TEXT("Genética")};
    const int actual=asa?(f<2.?0:f<3.?1:f<4.?2:f<6.?3:4):(f<4.?0:f<6.?1:f<7.?2:f<9.?3:4);
    for(int i=0;i<5;++i)
        l.boton(22.+96.*i,605.,92.,asa?nombres[i]:filas[i],TEXT("modelo.")+FString::FromInt(i),actual==i);
    l.boton(502.,605.,92.,TEXT("Tabla"),TEXT("tabla"),false);
}
void Credito(P& p,int32 tema,double f,double x,double y,double w,double h){
    const bool asa=tema==7,cristal=asa&&f>=2.&&f<4.,flujo=!asa&&f>=7.&&f<9.;
    const TCHAR* texto=cristal?(f<3.?TEXT("COX-1 HUMANA    /    RAYOS X   ·   3,36 Å"):TEXT("COX-1 OVINA    /    RAYOS X   ·   3,40 Å")):
        flujo?TEXT("CIZALLA    /    PRINCIPIO FÍSICO"):asa?(f<6.?TEXT("PARED ARTERIAL    /    PLAQUETAS"):TEXT("COAGULACIÓN    /    SUERO")):TEXT("MUESTRA SEPARADA    /    HEMATOCRITO");
    const TCHAR* nota=cristal?(f<3.?TEXT("Serina 529 humana, numerada como 530 en la estructura."):TEXT("Análogo bromado de aspirina. El ácido salicílico queda aparte.")):
        flujo?TEXT("Movimiento idealizado. El ensayo no se realizó en este caso."):asa?(f<6.?TEXT("Modelo del sitio de lesión. Señal cualitativa."):TEXT("Esquema de la muestra. La altura no mide la concentración.")):TEXT("Tubo ilustrativo. La fracción roja reproduce el 38,6 %.");
    p.Caja(x+4.,y+h-65.,w-139.,61.,Fondo,.97f);
    p.Txt(x+17.,y+h-58.,texto,11.6,Cian,true,w-160.);
    p.Txt(x+17.,y+h-32.,nota,12.,Tinta,false,w-160.);
}
}