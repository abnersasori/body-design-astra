// Anatomy Astra · La respiración celular
// Animación UE por frases, reversible incluso durante las transiciones. Sin cronómetro
// propio. El grafo aporta el flujo y la fracción de demanda oxidativa que puede cubrir.
// Las posiciones moleculares de los esquemas son didácticas. Sólo k_crio usa coordenadas
// experimentales, de una estructura de criomicroscopía (8H9S). Fuentes en krebs.json.
#include "AstraEscena.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace AstraRespiracionCelular
{
using V = FVector;
using Escena = FAstraEscena;
using Color = uint32;
constexpr double Tau = 6.2831853071795864769;
constexpr Color Oro=0xFFBD53, Azul=0x63C8F0, Verde=0x59E6BA, Cobre=0xD98763,
    Blanco=0xF3F4E4, Acero=0x719CB1, Rojo=0xF0544D, Violeta=0xBD94FA,
    Crema=0xFBD89F, Electrones=0xFFE84A, Rosa=0xF79CA2, Proton=0x67FFAE;
constexpr Color Membrana=0xBB674F, Interior=0xEFA87F, Sombra=0x723440;
static const FRotator R0 = FRotator::ZeroRotator;

static double Clamp01(double x){return FMath::Clamp(x,0.0,1.0);}
static double Fase(double x){return x-FMath::FloorToDouble(x);}
static double Suave(double x){const double u=Clamp01(x);return u*u*(3.0-2.0*u);}
static double Paso(const Escena& e,double i,double f)
{
    return Suave((double(e.Frase)+e.Fase-i)/(f-i));
}
static V Radio(double r){return V(r,r,r);}
static V Mezcla(const V& a,const V& b,double f){return a+(b-a)*f;}
static double Onda(double x){return FMath::Sin(Tau*x);}
static double Cose(double x){return FMath::Cos(Tau*x);}
static V Arco(const V& a,const V& b,double u,double alto=.0)
{
    return Mezcla(a,b,u)+V(0,0,alto*4.0*u*(1.0-u));
}
static void Esfera(Escena& e,const V& p,double r,Color col,int n=12)
{
    if(r>.008)e.Bola(p,Radio(r),col,R0,n);
}
static void Barra(Escena& e,const V& a,const V& b,double r,Color c,int n=8)
{
    if(r>.004&&(a-b).SizeSquared()>.00001)e.Tubo({a,b},r,c,n);
}
static void Rotulo(Escena& e,const V& p,const TCHAR* s,int lado,double z,Color c=Verde)
{
    e.Rotulo(p,FString(s),lado,z,c);
}
static double Cobertura(const Escena& e){return Clamp01(e.Flujo.FraccionATP);}
static void CoberturaDato(Escena& e)
{
    e.Dato(TEXT("Demanda cubierta"),FString::Printf(TEXT("%.0f %%"),100.0*Cobertura(e)),Cobertura(e)>.85?Verde:Oro);
}
static void Gases(Escena& e)
{
    e.Dato(TEXT("Aporte muscular"),FString::Printf(TEXT("%.0f ml O₂/min"),e.Flujo.OfertaMusculo),Azul);
    e.Dato(TEXT("Consumo muscular"),FString::Printf(TEXT("%.0f ml O₂/min"),e.Flujo.VO2Musculo),Crema);
    CoberturaDato(e);
}
static void Par(Escena& e,const V& p,double r=.16)
{
    Esfera(e,p+V(-r*.98,0,r*.63),r,Electrones,10);
    Esfera(e,p+V(r*.98,0,-r*.63),r,Electrones,10);
}
static void Agua(Escena& e,const V& p,double s)
{
    Esfera(e,p,.31*s,Rojo);
    Esfera(e,p+V(.3,.02,-.24)*s,.19*s,Blanco);
    Esfera(e,p+V(-.3,.02,-.24)*s,.19*s,Blanco);
}
static void Oxigeno(Escena& e,const V& p,double s)
{
    Esfera(e,p+V(.22,0,.08)*s,.29*s,Rojo);
    Esfera(e,p-V(.22,0,.08)*s,.29*s,Rojo);
}
static void Carbonico(Escena& e,const V& p,double s,Color c)
{
    Esfera(e,p,.35*s,c);
    Esfera(e,p+V(.53,0,0)*s,.27*s,Rojo);
    Esfera(e,p-V(.53,0,0)*s,.27*s,Rojo);
}
static void Coa(Escena& e,const V& p,double s)
{
    if(s<.01)return;
    e.Bola(p,V(.5,.41,.63)*s,Violeta,R0,12);
    e.Bola(p+V(.51,0,.35)*s,V(.53,.4,.32)*s,0x9775DB,R0,12);
    Esfera(e,p+V(.47,.04,-.34)*s,.37*s,0xB594F9);
}
static void Moneda(Escena& e,const V& p,double s,int n)
{
    if(s<.01)return;
    e.Bola(p,V(.48,.2,.38)*s,0x77C6C2,R0,10);
    for(int i=0;i<n;++i)Esfera(e,p+V(.4+.36*i,0,0)*s,.201*s,Oro,9);
}
static void Bilamina(Escena& e,const V& p,double semilargo,double alto,bool vertical=false,double hueco=0)
{
    // Sección de bicapa. Los dos haces de colas se enfrentan en el interior.
    const int m=int(FMath::RoundToInt(semilargo/.44));
    for(int i=-m;i<=m;i++)
    {
        const double u=i*.44;
        if(FMath::Abs(u)<hueco)continue;
        const double h=.055*Onda(.04*e.T+u*.19);
        for(int j=-1;j<=1;j+=2)
        {
            const V a=p+(vertical?V(h+j*alto,0,u):V(u,0,h+j*alto));
            const V b=p+(vertical?V(h+j*.035,0,u):V(u,0,h+j*.035));
            Esfera(e,a,.245,j<0?0xCC785F:0xED9F73,8);
            const V delta=vertical?V(0,0,.099):V(.099,0,0);
            Barra(e,a+delta,b+delta,.063,0xBA6C5C,5);
            Barra(e,a-delta,b-delta,.062,0xAB605A,5);
        }
    }
}
static void MembranaVertical(Escena& e,double x)
{
    for(int i=-1;i<=1;i+=2)
    {
        const double f=x+i*.88;
        Bilamina(e,V(f,-.25,0),6.0,.4,true,1.68);
        for(int j=-1;j<=1;j+=2)e.Bola(V(f,-.22,j*1.64),V(.8,.55,.56),Acero,R0,12);
    }
    e.Tubo({V(x-1.45,-.19,1.2),V(x,-.22,1.36),V(x+1.45,-.19,1.2)},.091,Azul);
    e.Tubo({V(x-1.45,-.19,-1.2),V(x,-.22,-1.36),V(x+1.45,-.19,-1.2)},.091,Azul);
}
static void Fibra(Escena& e,const V& p,double semilargo,double radio,Color col)
{
    const V mitad(semilargo,0,0);
    Barra(e,p-mitad,p+mitad,radio*.95,col,20);
    // La estriación solo se ve en la periferia de cada cilindro. Anillos con
    // espesor constante evitan el punteado que producen los discos superpuestos.
    for(int i=0;i<18;i++)
    {
        const V centro=p+V(0,Cose(i/18.),Onda(i/18.))*(radio*.86);
        Barra(e,centro-mitad,centro+mitad,.151*radio,i%2?col:0xA74953,8);
    }
    const int n=semilargo>4?6:2;
    const double mitadBanda=semilargo/(n*2.+1.);
    for(int i=-n;i<=n;++i)
    {
        const V base=p+V(2*mitadBanda*i,0,0);
        const V zona(mitadBanda*.27,0,0);
        Barra(e,base-zona,base+zona,radio*1.038,0x642532,20);
        const V zdisco(mitadBanda*.067,0,0);
        const V disco=base+V(.77*mitadBanda,0,0);
        Barra(e,disco-zdisco,disco+zdisco,radio*1.067,0xCA6B65,20);
    }
}
static void Corte(Escena& e,const V& p,const V& radio,double apertura,Color c,bool interior,double semilla)
{
    // Envolvente elipsoidal abierta en +Y. Dos superficies distintas anidan la matriz.
    constexpr int n=40,m=24;
    TArray<V> v;TArray<int32> t;
    v.Reserve((m+1)*(n+1));t.Reserve(n*m*6);
    const double a0=.012+apertura*1.40;
    for(int j=0;j<=m;j++)
    {
        const double u=.2485*(2.0*j/m-1.0);
        const double f=Onda(u);
        for(int i=0;i<=n;i++)
        {
            const double theta=a0+(Tau-2*a0)*i/n;
            const double bulbo=Cose(u)*(1+.025*Onda(.88*f+semilla)+.041*FMath::Cos(3*theta+f));
            v.Add(p+V(radio.X*f,radio.Y*bulbo*FMath::Cos(theta),radio.Z*bulbo*FMath::Sin(theta)+.09*radio.Z*f*f));
            if(j>0&&i>0)
            {
                const int q=j*(n+1)+i;
                if(!interior)t.Append({q-n-2,q-n-1,q,q-n-2,q,q-1});
                else t.Append({q-n-2,q,q-n-1,q-n-2,q-1,q});
            }
        }
    }
    e.Malla(v,t,c);
    for(int i=0;i<=n;i+=n)
    {
        TArray<V> borde;
        for(int j=0;j<=m;j++)borde.Add(v[j*(n+1)+i]);
        e.Tubo(borde,radio.Z*.04,interior?Crema:Cobre,8);
    }
}
static void Organelo(Escena& e,const V& p,double s,double apertura,int detalle)
{
    if(s<.01)return;
    Corte(e,p,V(7,3.3,3.93)*s,apertura,Membrana,false,0);
    Corte(e,p,V(6.5,2.93,3.43)*s,apertura,Sombra,true,0);
    // Las crestas son láminas con boca angosta y extremo redondeado.
    for(int i=-4;i<=4;++i)
    {
        const double x=i*1.29;
        const double altura=3.39*FMath::Sqrt(1-x*x/42.25);
        const int signo=(i%2==0)?1:-1;
        const double base=signo*altura,extremo=base-(1.25+.14*Onda(.35*i+.021*e.T))*base;
        const double desvio=.21*Onda(.39*i+.022*e.T);
        TArray<V> labio,v;
        TArray<int32> t;
        for(int j=0;j<=22;++j)
        {
            const double u=j/22.0;
            const double z=base+(extremo-base)*FMath::Sin(.5*Tau*u);
            const double a=.16+.26*FMath::Sin(.5*Tau*u);
            const double xx=x-a*FMath::Cos(.5*Tau*u)+desvio*(z-base)*.6;
            const V punta=p+V(xx,.32+.085*Onda(.7*u+i*.1),z)*s;
            labio.Add(punta);
            v.Add(punta);v.Add(punta+V(-.16,-1.64,.13)*s);
            if(j>0)
            {
                const int k=j*2;
                t.Append({k-2,k-1,k,k-1,k+1,k});
            }
        }
        e.Malla(v,t,0xBD5B43);
        e.Tubo(labio,.122*s,Interior,8);
        if(detalle>0&&i==-2&&e.Frase>=2&&e.Frase!=3)
            Rotulo(e,labio[11],TEXT("Cresta"),-1,-2.75,Crema);
        if(detalle>0&&apertura>.75)
        {
            for(int j=7;j<=15;j+=2)Esfera(e,labio[j]+V(0,.08,-.09*signo)*s,.098*s,Crema,8);
        }
    }
    if(detalle>0)
    {
        for(int i=0;i<38;++i)
        {
            const double x=5.46*Onda(.39*i+.004*e.T);
            const double h=FMath::Sqrt(1.0-x*x/42.25);
            const V q=p+V(x,.69+.22*Cose(.22*i),2.4*h*Onda(.371*i+.02*e.T))*s;
            Esfera(e,q,(.045+.03*Fase(.48*i))*s,i%3?Oro:Verde,7);
        }
    }
}
static void Matriz(Escena& e)
{
    const double abrir=Paso(e,1.15,2.64);
    const double escala=.54+.48*abrir;
    const double respiracion=.032*Onda(.13*e.T);
    for(int i=-1;i<=1;i+=2)
    {
        Fibra(e,V(0,-3.59,i*(3.63+1.65*abrir)+respiracion),9.42,1.06,0x762F39);
        Fibra(e,V(0,-4.14,i*(1.83+2.97*abrir)+respiracion),9.3,.79,0x46212D);
    }
    Organelo(e,V(0,.12,0),escala,abrir,1);
    if(e.Frase<2)
    {
        Rotulo(e,V(-2.9,.34,3.47),TEXT("Miofibrilla"),-1,4.4,Rosa);
        Rotulo(e,V(2,1.3,.58),TEXT("Mitocondria"),1,1.7,Oro);
        for(int i=0;i<4;i++)
        {
            const double u=Fase(.13*e.T+i*.25);
            Oxigeno(e,V(-8.2+5*u,1.5,.6*Onda(u)),.87*(1-Suave((u-.83)/.17)));
        }
        Gases(e);
    }
    else
    {
        Rotulo(e,V(-4.6,.54,3.07),TEXT("Membrana externa"),-1,4.3,Rosa);
        Rotulo(e,V(4.15,.45,2.9),TEXT("Membrana interna"),1,4.4,Crema);
        if(e.Frase==3)Rotulo(e,V(0,.8,3.68),TEXT("Espacio intermedio"),-1,1.2,Azul);
        if(e.Frase>=4)Rotulo(e,V(2.02,.8,-1.66),TEXT("Matriz"),1,-2.84,Verde);
        e.Dato(TEXT("Plano"),TEXT("Corte celular"),Crema);
        e.Dato(TEXT("Reacciones en matriz"),TEXT("7 de 8"),Azul);
        e.Dato(TEXT("En la membrana"),TEXT("Complejo II"),Oro);
    }
}

static void Carbonos(Escena& e,const TArray<V>& nodos,const TArray<Color>& colores,double s)
{
    for(int i=1;i<nodos.Num();++i)Barra(e,nodos[i-1],nodos[i],.128*s,Acero);
    for(int i=0;i<nodos.Num();++i)Esfera(e,nodos[i],.49*s,colores[i],16);
}
static void Portador(Escena& e,const V& p,double s,double carga,Color c=Azul)
{
    if(s<.01)return;
    e.Bola(p+V(-.35,0,.07)*s,V(.54,.28,.5)*s,c,R0,12);
    e.Bola(p+V(.43,0,0)*s,V(.52,.28,.44)*s,c,R0,12);
    Barra(e,p-V(.33,0,0)*s,p+V(.43,0,0)*s,.16*s,Acero);
    if(carga>.01)Par(e,p+V(.39,.33,0)*s,.161*s*carga);
}
static void Piruvato(Escena& e)
{
    e.Anatomia({},V(0.,0.,0.),24.5+8.8*Paso(e,.85,1.92)+7.2*Paso(e,3.5,4.04));
    const double partir=Paso(e,1.22,2.02);
    const double entrar=Paso(e,4.08,4.94);
    const double quitar=Paso(e,5.18,5.94);
    const double coa=Paso(e,6.09,6.8);
    const double redox=Paso(e,7.12,7.8);
    const double principio=Paso(e,3.55,4.0);
    const double baja=Paso(e,2.29,3.92);
    const V centro=Mezcla(V(-1.48,0,0),V(-4.92,.34,0),partir)+V(8.77*entrar,0,0);
    const V otro=Mezcla(V(1.48,0,0),V(4.37-8.45*baja,-.64,-3.3*baja),partir);
    const V x0=centro+V(-.99,0,.29);
    const V x1=centro+V(0,0,-.29);
    const V x2=centro+V(.99,0,.29);
    if(principio>.001)MembranaVertical(e,1.11-2.4*entrar+8.3*(1-principio));
    Carbonos(e,{x0,x1},{Oro,Oro},1.0);
    if(quitar<.05)Barra(e,x1,x2,.12*(1-quitar/.05),Acero);
    const V salida=Arco(x2,V(6.4,.18,3.85),quitar,.67);
    Esfera(e,salida,.49-.11*quitar,Oro,16);
    if(quitar>.0)
    {
        Esfera(e,salida+V(.63,0,0),.28*quitar,Rojo);
        Esfera(e,salida-V(.63,0,0),.28*quitar,Rojo);
    }
    if(entrar<.998)
    {
        const double s=1.0-.42*baja-.58*entrar;
        Carbonos(e,{otro+V(-.99,0,-.29)*s,otro+V(0,0,.29)*s,otro+V(.99,0,-.29)*s},{Oro,Oro,Oro},s);
        if(partir<.08)Barra(e,x2,otro+V(-.99,0,-.29),.124*(1-partir/.08),Acero);
    }
    if(e.Frase<2)
    {
        Rotulo(e,V(-1.48,0,0),TEXT("Glucosa"),-1,2.67,Oro);
        if(partir>.1)Rotulo(e,otro,TEXT("Piruvato"),1,2.85,Crema);
        e.Dato(TEXT("Carbonos"),partir>.55?TEXT("3 + 3"):TEXT("6"),Oro);
        e.Dato(TEXT("Ubicación"),TEXT("Citosol"),Azul);
    }
    else if(e.Frase<4)
    {
        for(int i=-1;i<=1;i+=2)
        {
            const V pos(2.22*i-.53,.64,3.25);
            Moneda(e,pos,1.1,3);
            if(e.Frase==3)Portador(e,V(2.22*i+.79,.41,-2.1),1.1,1);
        }
        Rotulo(e,V(-2.55,.51,3.25),TEXT("2 ATP netos"),-1,4.41,Oro);
        Rotulo(e,centro,TEXT("Piruvato"),-1,-.45,Crema);
        if(e.Frase==3)Rotulo(e,V(3.1,.41,-2.1),TEXT("2 NADH"),1,-3.51,Electrones);
        e.Dato(TEXT("Glucólisis"),TEXT("2 piruvatos"),Azul);
        e.Dato(TEXT("Carbonos"),TEXT("3 + 3"),Oro);
    }
    else
    {
        if(e.Frase==4)
        {
            Rotulo(e,V(1.11-2.4*entrar,0,1.55),TEXT("Transporte"),-1,3.8,Azul);
            Rotulo(e,centro,TEXT("Piruvato"),1,-2.6,Oro);
        }
        if(e.Frase>=5)
        {
            const V enz(3.15,-.65,-.6);
            e.Bola(enz,V(2.45,.51,1.24),0x70567E,R0,16);
            e.Bola(enz+V(-1.04,0,.81),V(1.17,.49,.88),0x9977A8,R0,14);
            e.Bola(enz+V(1.52,0,.24),V(1.15,.49,1.04),0x965D95,R0,14);
            Rotulo(e,enz+V(-1.66,0,0),TEXT("Complejo PDH"),-1,-2.84,Violeta);
            if(quitar>.29)Rotulo(e,salida,TEXT("Sale CO₂"),1,4.23,Rosa);
        }
        if(e.Frase>=6)
        {
            const V unionCoa=Mezcla(V(7.77,.21,-2.28),centro+V(1.16,.1,-.42),coa);
            Coa(e,unionCoa,1.02);
            if(coa>.82)Barra(e,x1,unionCoa,.124,Crema);
            Rotulo(e,unionCoa,coa>.82?TEXT("Acetil-CoA"):TEXT("Coenzima A"),1,-1.55,Violeta);
        }
        if(e.Frase>=7)
        {
            const V p(1.41,.14,3.0);
            Portador(e,p,.92,redox>.97?1:0);
            if(redox<.97)Par(e,Arco(x0,p,redox,.45));
            Rotulo(e,p,redox>.84?TEXT("NADH"):TEXT("NAD+"),-1,3.4,Azul);
        }
        e.Dato(TEXT("Grupo acetilo"),quitar>.5?TEXT("2 carbonos"):TEXT("En formación"),Oro);
        e.Dato(TEXT("Ubicación"),TEXT("Matriz"),Azul);
    }
}
static void Citrato(Escena& e)
{
    // Al mover el grupo OH, la cámara se aproxima al esqueleto de carbono.
    // Se retira antes de que salgan los dos CO2 para mantenerlos en campo.
    const double cerca=Paso(e,1.67,2.61)*(1.-Paso(e,3.68,4.38));
    const double abrir=Paso(e,4.04,4.65);
    e.Anatomia({},V(0.,0.,.23*cerca),36.8-11.95*cerca+2.3*abrir);
    const double unir=Paso(e,1.01,1.65);
    const double saleCoa=Paso(e,1.43,1.89);
    const double giro=Paso(e,2.12,2.84);
    const double co1=Paso(e,4.14,4.82);
    const double co2=Paso(e,6.06,6.84);
    const double nad1=Paso(e,5.05,5.74);
    const double reac=Paso(e,7.01,7.81);
    const double mover=(1-unir)*1.92;
    const V c2(-mover,0,.84);
    const V c1=c2+V(-.09,.1,1.87);
    const V c3=c2+V(-1.8,0,-1.2);
    const V c4=c3+V(-1.81,0,.98);
    const V c5(1.8+mover,0,-.36);
    const V c6=c5+V(1.81,0,.98);
    Carbonos(e,{c3,c2},{Azul,Azul},1.25);
    Carbonos(e,{c5,c6},{Oro,Oro},1.25);
    if(unir>.76)Barra(e,c2,c5,.164*(unir-.76)/.24,Acero);
    const V p1=Arco(c1,V(5.1,.61,3.58),co1,1.08);
    const V p4=Arco(c4,V(-5.14,.57,3.58),co2,1.13);
    if(co1<.08)Barra(e,c1,c2,.15*(1-co1/.08),Acero);
    if(co2<.08)Barra(e,c3,c4,.15*(1-co2/.08),Acero);
    for(int i=0;i<2;i++)
    {
        const double f=i==0?co1:co2;
        const V a=i==0?p1:p4;
        Esfera(e,a,.615-.214*f,Azul,16);
        if(f>.04)
        {
            Esfera(e,a+V(.66,0,0),.32*f,Rojo);
            Esfera(e,a-V(.66,0,0),.32*f,Rojo);
        }
    }
    if(saleCoa<1)
    {
        const V sitio=c6+V(1.15,0,.43);
        Coa(e,sitio+V(.3,0,2.7)*saleCoa,1-saleCoa);
        Barra(e,sitio,c6,.12*(1-saleCoa),Crema);
    }
    if(e.Frase<2)
    {
        Rotulo(e,c3,TEXT("Oxaloacetato · 4 C"),-1,-1.71,Azul);
        Rotulo(e,c5,TEXT("Acetilo · 2 C"),1,-1.73,Oro);
        if(unir>.81)Rotulo(e,c2,TEXT("Citrato · 6 C"),1,3.29,Crema);
        if(e.Frase==1&&saleCoa<.78)Agua(e,Arco(V(1.3,.23,-3.52),c2,saleCoa),1.0-saleCoa);
    }
    if(e.Frase>=2&&e.Frase<5)
    {
        const V oh=Arco(c2+V(0,.13,-1.21),c3+V(0,.13,-1.27),giro,-.81);
        const V pie=giro<.5?c2:c3;
        if(giro<.15||giro>.85)Barra(e,pie,oh,.109,Crema);
        Esfera(e,oh,.34,Rojo);
        Esfera(e,oh+V(.38,.08,-.11),.207*(1-co1),Blanco);
        Esfera(e,oh+V(-.35,.07,-.13),.2*FMath::Sin(giro*Tau*.5),Blanco);
        Rotulo(e,oh,co1>.7?TEXT("Carbonilo"):giro>.2&&giro<.82?TEXT("Agua"):TEXT("Grupo OH"),-1,-3.31,Rosa);
        if(e.Frase==2||e.Frase==3)Rotulo(e,c5,giro>.68?TEXT("Isocitrato · 6 C"):TEXT("Citrato · 6 C"),1,2.54,Oro);
    }
    if(co1>.31)Rotulo(e,p1,TEXT("CO₂ · 1"),1,4.37,Azul);
    if(co2>.31)Rotulo(e,p4,TEXT("CO₂ · 2"),-1,4.37,Azul);
    if(e.Frase>=5)
    {
        const V p(2.86,.24,-3.42);
        Portador(e,p,1,nad1>.97?1:0);
        if(nad1<.97)Par(e,Arco(c3,p,nad1,-.56));
        Rotulo(e,p,nad1>.82?TEXT("NADH"):TEXT("NAD+"),1,-3.85,Electrones);
    }
    if(e.Frase>=6)
    {
        const V p(-2.97,.26,-3.42);
        Portador(e,p,1,co2>.95?1:0);
        if(co2<.95)Par(e,Arco(c3,p,co2,-.48));
        Rotulo(e,p,co2>.82?TEXT("NADH"):TEXT("NAD+"),-1,-3.85,Electrones);
    }
    if(e.Frase>=7)
    {
        const V a=c3+V(-1.38-.98*(1-reac),0,.48);
        Coa(e,a,reac);
        if(reac>.77)Barra(e,c3,a,.12,Crema);
    }
    const TCHAR* nombre=e.Frase<1?TEXT("Oxaloacetato"):giro<.5?TEXT("Citrato"):co1<.5?TEXT("Isocitrato"):
        co2<.5?TEXT("Alfa-cetoglutarato"):TEXT("Succinil-CoA");
    e.Dato(TEXT("Intermedio"),nombre,Crema);
    e.Dato(TEXT("Carbonos"),unir<.5?TEXT("4 + 2"):co1<.5?TEXT("6"):co2<.5?TEXT("5"):TEXT("4"),Oro);
    e.Dato(TEXT("CO₂ liberado"),co1<.5?TEXT("0"):co2<.5?TEXT("1"):TEXT("2"),Azul);
}
static void Vuelta(Escena& e)
{
    const double seccion=Paso(e,2.74,3.31);
    const double finalVuelta=Paso(e,6.55,7.08);
    e.Anatomia({},V(0.,0.,.62*(1.-seccion)-.24*finalVuelta),31.8+9.1*seccion-7.6*finalVuelta);
    const double cortar=Paso(e,1.11,1.83);
    const double unir=Paso(e,3.03,3.79);
    const double quitar=Paso(e,4.08,4.73);
    const double q=Paso(e,5.13,5.85);
    const double agua=Paso(e,6.04,6.79);
    const double nad=Paso(e,7.03,7.88);
    const double final=Paso(e,8.06,8.74);
    const V base(0,.49,-.43);
    const V c1=base+V(-3,0,.61);
    const V c2=base+V(-1,0,-.43);
    const V c3=base+V(1,0,.43);
    const V c4=base+V(3,0,-.61);
    Carbonos(e,{c1,c2,c3,c4},{Azul,Azul,Oro,Oro},1.22);
    if(cortar<1)
    {
        const V a=Arco(c1+V(-1.28,.17,.43),V(-5.52,0,3.19),cortar);
        Coa(e,a,1.01-.81*cortar);
        if(cortar<.15)Barra(e,c1,a,.139,Crema);
        Rotulo(e,a,TEXT("Coenzima A"),-1,2.77,Violeta);
    }
    if(e.Frase<3)
    {
        const V a(2.63,.4,3.15);
        Moneda(e,a,1.14,cortar>.88?3:2);
        if(cortar<=.88)Esfera(e,Mezcla(V(-.32,.36,2.54),a+V(1.27,0,0),cortar),.23,Oro);
        Rotulo(e,a,cortar>.88?TEXT("ATP o GTP"):TEXT("ADP o GDP"),1,3.47,Oro);
    }
    if(e.Frase>=3&&e.Frase<=6)
    {
        const double z=2.93+4.18*(1-unir)+4.18*agua;
        Bilamina(e,V(0,-.74,z),7.9,.68);
        e.Bola(V(-.61,-.56,z-.74),V(2.4,.63,1.71),0x4A798F,R0,18);
        e.Bola(V(.54,-.45,z-.14),V(1.04,.69,1.42),0x468F99,R0,16);
        const V fad(-1.47,.16,z-1.66);
        Portador(e,fad,.85,quitar>.95&&q<.04?1:0,0xDB9256);
        const V ub(2.17+2.6*q,.32,z);
        Esfera(e,ub,.42,Verde);
        if(e.Frase==4&&quitar<=.95)Par(e,Mezcla(c2,fad,quitar));
        if(e.Frase==5)Par(e,Arco(fad,ub,q,.54));
        if(e.Frase<6)
        {
            Rotulo(e,fad,TEXT("FAD unido"),-1,2.77,Oro);
            Rotulo(e,ub,TEXT("Coenzima Q"),1,3.63,Verde);
            Rotulo(e,V(.64,-.56,z-1.19),TEXT("Complejo II"),1,1.43,Azul);
        }
    }
    if(quitar>.4&&agua<.95)Barra(e,c2+V(0,.18,-.31),c3+V(0,.18,-.31),.114,Azul);
    if(e.Frase>=6)
    {
        const V g=Mezcla(V(-4.37,.4,-3.69),c2+V(0,.04,-1.33),agua);
        Esfera(e,g,.35,Rojo);
        Esfera(e,g+V(-.39,.04,-.18),.21*(1-nad),Blanco);
        Esfera(e,Mezcla(g+V(.38,.05,-.18),c3+V(.11,.11,1.18),agua),.21,Blanco);
        if(agua>.83)
        {
            Barra(e,g,c2,.104,Crema);
            Barra(e,c3,c3+V(.11,.11,1.18),.1,Crema);
            if(nad>.7)Barra(e,g+V(-.28,.02,0),c2+V(-.28,.02,0),.081,Crema);
        }
        Rotulo(e,g,agua<.78?TEXT("Entra agua"):nad<.7?TEXT("Grupo OH"):TEXT("Carbonilo"),-1,-3.31,Rosa);
    }
    if(e.Frase>=7)
    {
        const V sitio(2.78,0,-3.46);
        Portador(e,sitio,1.02,nad>.96?1:0);
        if(nad<.96)Par(e,Arco(c2,sitio,nad,-.74));
        Rotulo(e,sitio,nad>.82?TEXT("Tercer NADH"):TEXT("NAD+"),1,-3.71,Electrones);
    }
    if(e.Frase>=8)
    {
        const V a=Mezcla(V(-6.2,0,3.33),V(-1.23,0,2.63),final);
        Carbonos(e,{a,a+V(1.38,0,.47)},{Crema,Crema},.92);
        Coa(e,a+V(2.46,0,.41),.88);
        Rotulo(e,a,TEXT("Nuevo acetilo"),-1,3.96,Crema);
    }
    Rotulo(e,c4,nad>.7?TEXT("Oxaloacetato"):agua>.78?TEXT("Malato"):quitar>.62?TEXT("Fumarato"):cortar>.57?TEXT("Succinato"):TEXT("Succinil-CoA"),1,-1.03,Oro);
    e.Dato(TEXT("Carbonos"),TEXT("4"),Azul);
    e.Dato(TEXT("NADH por vuelta"),nad>.75?TEXT("3"):TEXT("2"),Electrones);
    e.Dato(TEXT("Ganancia directa"),cortar>.8?TEXT("1 ATP o GTP"):TEXT("Por formar"),Verde);
}

static void Cadena(Escena& e)
{
    // El reloj de cada plano gobierna las fases. La intensidad responde al gasto real
    // del modelo. Los pulsos visuales son símbolos y no son una cuenta de moléculas.
    const double baja=1.0-.86*Paso(e,9.05,9.58);
    const double f=Cobertura(e)*baja;
    const double tiempo=e.T*.131;
    Bilamina(e,V(0,-.94,0),8.68,.72);
    e.Bola(V(-5.77,-.13,-.34),V(1.47,.85,1.48),0x467AAC,R0,17);
    e.Bola(V(-6.67,0,-1.91),V(.89,.8,1.49),0x6F9FC9,FRotator(18,0,0),16);
    e.Bola(V(-5.33,-.12,-1.32),V(.87,.73,.66),0x345C87,R0,14);
    e.Bola(V(-2.75,-.32,-.73),V(.83,.78,1.26),0x9164AC,R0,16);
    e.Bola(V(-2.44,-.28,-1.67),V(1.19,.6,.56),0xB07BCB,R0,14);
    for(int i=0;i<2;++i)
    {
        e.Bola(V(.48+1.12*i,-.18,.14),V(.81,.9,1.69),i==0?0x4D9D93:0x489587,R0,16);
        Esfera(e,V(.21+1.67*i,.07,1.19),.48,0xA4D4AE);
    }
    e.Bola(V(5.6,-.19,.01),V(1.49,.83,1.67),0xAD5F64,R0,16);
    e.Bola(V(6.66,-.34,-.48),V(.78,.73,1.33),0xC97778,R0,14);
    Esfera(e,V(5.46,.53,-.48),.46,0xE49978);
    for(int j=0;j<24;j++)
    {
        const double u=Fase(.347*j+e.T*.016);
        const V arriba(-7.6+u*15.2,-.21,3.58+1.22*Onda(j*.37+.037*e.T));
        Esfera(e,arriba,.122+.041*Cose(j*.26),Proton,8);
    }
    for(int j=0;j<8;++j)
    {
        const double u=Fase(.271*j-e.T*.018);
        Esfera(e,V(-7.7+u*15.4,-.18,-4.69+.56*Onda(j*.33+.027*e.T)),.14,Proton,8);
    }
    const V origen(-5.92,.47,-4.06);
    const V inicio(-6.35,.78,-2.18);
    const double soltar=Paso(e,2.07,2.7);
    Portador(e,origen,1.08,1-soltar);
    if(soltar>.001&&soltar<.998)Par(e,Mezcla(origen,inicio,soltar),.19);
    const V ubiq(-4.08+4.32*Fase(tiempo),.94,.14);
    const V cito(1.35+4.11*Fase(tiempo*1.53),.97,2.04+.33*Onda(.765*tiempo));
    if(e.Frase>=3)
    {
        Esfera(e,ubiq,.41,0x6BCFD4);
        Par(e,ubiq+V(0,.4,.01),.123+f*.031);
        const double u=Fase(tiempo*2.01);
        const V parte=u<.5?inicio:V(-2.6,.44,-1.54);
        const V fin=u<.5?V(-4.04,.88,.09):V(-2.4,.88,.09);
        Par(e,Mezcla(parte,fin,Fase(u*2)),.16*f);
    }
    if(e.Frase>=4)
    {
        Esfera(e,cito,.42,0xD0795D);
        Esfera(e,cito+V(.02,.42,0),.186*f,Electrones,10);
        const double viaje=Fase(tiempo*3.06);
        Esfera(e,Mezcla(V(5.52,.95,1.94),V(5.46,1.05,-.47),viaje),.184*f,Electrones,10);
    }
    if(e.Frase>=5)
    {
        const double bomba[3]={-5.63,1.13,6.42};
        for(int i=0;i<3;i++)
        {
            const double u=Fase(.4*i+tiempo*1.27);
            Esfera(e,V(bomba[i],1.12,-2.97+5.88*u),.244*f,Proton);
        }
    }
    if(e.Frase>=6)
    {
        const V centro(5.37,1.19,-1.57);
        const double llegada=Paso(e,6.0,6.72);
        const double agua=Paso(e,7.43,7.81);
        const double h=Paso(e,7.04,7.47);
        Oxigeno(e,Mezcla(V(7.6,.98,-4.13),centro,llegada),1.32*(1-agua));
        if(agua<.9)
        {
            for(int i=0;i<4;++i)
            {
                const double ang=i*.25+.13;
                Esfera(e,Mezcla(centro+V(1.15*Cose(ang),0,.74*Onda(ang)),centro,.71*h),.176*llegada*(1-agua),Electrones,9);
                Esfera(e,Mezcla(V(3.49+i*1.09,1.09,-4.49),centro+V(.52*Cose(ang),0,.52*Onda(ang)),h),.168*(1-agua),Proton,9);
            }
        }
        for(int i=-1;i<=1;i+=2)Agua(e,Mezcla(centro,V(5.5+i*1.29,.89,-3.46),agua),1.17*agua);
        Rotulo(e,V(6.35,.84,-2.27),agua>.55?TEXT("2 H₂O"):TEXT("O₂ + 4 e- + 4 H+"),1,-3.31,Rosa);
        Rotulo(e,V(5.68,.21,.29),TEXT("Complejo IV"),1,2.91,Crema);
        Rotulo(e,V(-2.96,.31,-1.6),TEXT("Matriz"),-1,-2.48,Azul);
        Rotulo(e,V(-3.16,.021,3.95),TEXT("Protones"),-1,4.32,Proton);
    }
    else if(e.Frase==0)
    {
        Rotulo(e,V(-4.34,-.7,.57),TEXT("Membrana interna"),-1,.69,Crema);
        Rotulo(e,V(3.38,0,3.89),TEXT("Entre membranas"),1,4.12,Verde);
        Rotulo(e,V(3.41,0,-3.16),TEXT("Matriz"),1,-3.84,Azul);
    }
    else
    {
        Rotulo(e,V(-5.76,.26,.14),TEXT("I · Bomba"),-1,1.85,Azul);
        Rotulo(e,V(-2.63,.1,-1.54),TEXT("II · Sin bombeo"),-1,-2.21,Violeta);
        Rotulo(e,V(1.58,.51,1.39),TEXT("III · Bomba"),1,3.02,Verde);
        Rotulo(e,V(6.26,.22,-.74),TEXT("IV · Bomba"),1,-1.73,Rosa);
    }
    e.Dato(TEXT("Electrones"),TEXT("e-"),Electrones);
    e.Dato(TEXT("Protones"),TEXT("H+"),Proton);
    if(e.Frase>=7)e.Dato(TEXT("Por cada O₂"),TEXT("2 H₂O"),Crema);
    else if(e.Frase==4)e.Dato(TEXT("Citocromo c"),TEXT("1 e- por viaje"),Rosa);
    else e.Dato(TEXT("Coenzima Q"),TEXT("2 e- por par"),Azul);
}
static void Sintasa(Escena& e)
{
    const double giro=FMath::Max(0.0,double(e.Frase)+e.Fase-2.33)*.618;
    const double act=Cobertura(e);
    Bilamina(e,V(0,-1.5,2.0),8.31,.68,false,2.32);
    for(int i=0;i<23;++i)
    {
        const double a=Fase(.241*i+.011*e.T);
        Esfera(e,V(-7.62+15.24*a,-.42,4.12+.81*Onda(.273*i+.024*e.T)),.14+.04*Cose(i*.19),Proton,8);
    }
    // Anillo c8, subunidad a y soporte periférico.
    for(int j=0;j<8;++j)
    {
        const double a=j*.125+giro;
        e.Bola(V(1.19*Cose(a),1.19*Onda(a),2.06),V(.53,.52,1.23),
            j==0?Verde:j%2?0x63C2C1:0x359E92,R0,13);
        Esfera(e,V(1.51*Cose(a),1.51*Onda(a),2.04),.17*act,Proton,9);
    }
    e.Bola(V(-2.11,.14,1.98),V(.86,.88,1.4),0x657EAC,R0,16);
    e.Bola(V(-2.67,.21,2.58),V(.67,.78,.74),0x91A5C8,R0,14);
    e.Bola(V(2.32,.14,2.06),V(.89,.87,1.36),Cobre,R0,15);
    e.Tubo({V(2.44,.11,2.77),V(3.24,.11,.69),V(3.43,.17,-2.54),V(3.04,.09,-4.71),V(1.61,.08,-5.18),V(.18,.06,-4.89)},.276,Cobre,10);
    Barra(e,V(0,0,-3.76),V(0,0,1.06),.391,Oro,14);
    const V excentrico(.43*Cose(giro),.43*Onda(giro),-.44);
    Esfera(e,excentrico,.485,Oro,14);
    Esfera(e,excentrico*1.37,.176,Crema);
    for(int j=0;j<6;++j)
    {
        const double a=j/6.0+.083;
        const double alivio=.19*Cose(giro-a);
        const double xr=1.44+alivio;
        const V p(xr*Cose(a),xr*Onda(a),-2.91+alivio*.84);
        e.Bola(p,V(1.02,1.01,1.94+alivio),j%2?0xAB7CCB:0x539BD5,R0,18);
        if(j%2==1)
        {
            const double u=Fase(giro-a);
            const V q(2.36*Cose(a),2.36*Onda(a),-3.01);
            if(u<.8)Moneda(e,q,.39,u>.51?3:2);
            else Moneda(e,Mezcla(q,q+V(2.84*Cose(a),.21,-.92),Suave((u-.8)/.2)),.44,3);
        }
    }
    if(e.Frase>=2)
    {
        for(int i=0;i<2;i++)
        {
            const double u=Fase(giro*3+i*.5);
            const V entrada(-2.49,.84,4.16);
            const V salida(-1.76,1.2,-.64);
            Esfera(e,Mezcla(entrada,V(-1.85,1.17,2.04),u),.206*act,Proton);
            Esfera(e,Mezcla(V(-1.14,1.63,2.04),salida,u),.206*act,Proton);
        }
    }
    if(e.Frase<4)
    {
        Rotulo(e,V(-4.6,.3,4.31),TEXT("Más H+"),-1,4.69,Proton);
        Rotulo(e,V(-2.18,.84,2.21),TEXT("Canales"),-1,1.04,Azul);
        Rotulo(e,V(1.36,.73,1.98),TEXT("Anillo de 8 piezas"),1,3.25,Verde);
        Rotulo(e,V(1.1,.81,-3.42),TEXT("Lado de la matriz"),1,-3.6,Violeta);
    }
    else
    {
        Rotulo(e,V(3.43,.1,-1.81),TEXT("Soporte fijo"),1,-1.42,Cobre);
        Rotulo(e,excentrico,TEXT("Eje central"),-1,-.07,Oro);
        Rotulo(e,V(-1.67,.9,-2.98),TEXT("Sitios catalíticos"),-1,-3.51,Violeta);
        Rotulo(e,V(1.24,1.21,1.99),TEXT("Rotor"),1,3.19,Verde);
    }
    if(e.Frase>=7)
    {
        // Intercambio con el citosol, físicamente distinto del canal de protones.
        e.Bola(V(-5.49,-.51,2.04),V(.94,.85,1.45),0x526AA0,R0,16);
        const double u=Fase(.132*e.T);
        Moneda(e,V(-6.07,.55,-2.87+6.87*u),.66,3);
        Moneda(e,V(-4.61,.55,3.62-6.17*u),.62,2);
        e.Dato(TEXT("Intercambio"),TEXT("ATP / ADP"),Azul);
    }
    else e.Dato(TEXT("Energía"),TEXT("Gradiente de H+"),Verde);
    e.Dato(TEXT("Vuelta completa"),TEXT("3 ATP"),Oro);
    CoberturaDato(e);
}
static void Vaso(Escena& e,double z,double avance,double semilargo,bool retorno)
{
    const double radio=.88;
    for(int j=-1;j<=1;j+=2)
    {
        const V a(-semilargo,0,z+j*radio);
        const V b(semilargo,0,z+j*radio);
        Barra(e,a,b,.169,0xBA5860,10);
        for(int i=0;i<7;i++)
        {
            const V q=Mezcla(a,b,(i+.5)/7);
            e.Bola(q,V(.68,.32,.205),0xCF7474,R0,10);
            Esfera(e,q+V(.1,.17,.029),.136,0x853C5D,8);
        }
    }
    for(int i=0;i<7;i++)
    {
        const double u=Fase(avance+i/7.0);
        const double sa=Clamp01(e.Flujo.SaO2);
        const double extr=Clamp01(e.Flujo.VO2Musculo/FMath::Max(1.0,e.Flujo.OfertaMusculo));
        const double s=retorno?e.Flujo.SvO2:sa*(1-extr*Suave(u));
        e.Hematie(V((2*u-1)*semilargo,.13,z+.12*Onda(i+.08*e.T)),.69,s,
            FRotator(8*Onda(u),7*Cose(u+.03*e.T),48+19*Onda(i*.32+e.T*.09)));
    }
}
static void Contraccion(Escena& e,double z)
{
    const double contraccion=Cobertura(e)*(.5+.5*Onda(.198*e.T));
    for(int lado=-1;lado<=1;lado+=2)
    {
        const double x=lado*(6.87-1.26*contraccion);
        Barra(e,V(x,-.3,z-1.42),V(x,-.3,z+1.42),.19,0xA77399);
        for(int j=-1;j<=1;j+=2)
        {
            for(int i=0;i<17;i++)
            {
                const V p(x-lado*i*.29,-.22,z+j*1.08+.044*Onda(i*.44));
                Esfera(e,p,.18,j<0?0xCA7472:0xED9990,8);
            }
        }
        for(int j=1;j<7;j++)
        {
            const V p(lado*(.36+.56*j),-.02,z);
            for(int s=-1;s<=1;s+=2)
            {
                const V q=p+V(lado*(.27-.44*contraccion),.22,s*.74);
                Barra(e,p,q,.079,Acero);
                e.Bola(q,V(.256,.16,.142),Azul,R0,9);
            }
        }
    }
    Barra(e,V(-3.96,-.14,z),V(3.96,-.14,z),.29,0x527BA9);
}
static void Balance(Escena& e)
{
    if(e.Frase<5)
    {
        for(int i=0;i<6;i++)
        {
            const double x=-5.36+i*2.14;
            const double separado=Paso(e,.29,.86);
            const double carbono=Paso(e,1.03+i*.083,1.35+i*.083);
            const V abajo(x,.27,-2.49);
            const V medio((x*.65+(i<3?-1.15:1.15)*separado),.19,.27+.36*Onda(i*.41));
            const V arriba(x,.33,2.53);
            const V p=Arco(medio,arriba,carbono,.46);
            if(i<5&&carbono<.01&&(i!=2||separado<.11))
            {
                const V q((x+2.14)*.65+((i+1)<3?-1.15:1.15)*separado,.19,.27+.36*Onda((i+1)*.41));
                Barra(e,p,q,.096,Acero);
            }
            if(carbono<.1)Esfera(e,p,.4,Oro);
            else Carbonico(e,p,.81+.28*carbono,Oro);
            if(e.Frase>=2)
            {
                // Seis moléculas desde el inicio. Se destaca el orden al contarlas.
                const double enfasis=FMath::Sin(Paso(e,2+i*.082,2.29+i*.082)*Tau*.5);
                Oxigeno(e,abajo,1.04+.27*enfasis);
            }
            if(e.Frase>=3)for(int j=0;j<5;++j)Moneda(e,V(x-.28,.31,.5*(j-2)),.362,3);
        }
        if(e.Frase==0)Rotulo(e,V(-2.83,.38,0),TEXT("2 piruvatos"),-1,1.4,Oro);
        else Rotulo(e,V(-5.36,.21,2.53),TEXT("6 CO₂"),-1,3.24,Rosa);
        if(e.Frase>=2)Rotulo(e,V(5.36,.21,-2.49),TEXT("6 O₂"),1,-3.42,Azul);
        if(e.Frase>=3)Rotulo(e,V(5.36,.31,0),TEXT("30 ATP de referencia"),1,.8,Oro);
        e.Dato(TEXT("Referencia"),TEXT("1 glucosa"),Oro);
        if(e.Frase>=3)e.Dato(TEXT("Estimación total"),TEXT("30 a 32 ATP"),Verde);
        if(e.Frase>=1)e.Dato(TEXT("Balance"),TEXT("Oxidación completa"),Crema);
    }
    else
    {
        Vaso(e,3.11,e.T*.068,7.84,true);
        Contraccion(e,-2.31);
        if(e.Frase<7)
        {
            for(int i=0;i<5;i++)
            {
                const double u=Fase(.22*i+.16*e.T);
                Moneda(e,V(-3.4+1.51*i,.83,.48-1.88*u),.58,3);
            }
            Rotulo(e,V(-3.07,.24,-1.21),TEXT("Actina"),-1,-1.11,Rosa);
            Rotulo(e,V(2.66,.11,-2.32),TEXT("Miosina"),1,-2.67,Azul);
            Rotulo(e,V(2.9,.41,-.32),TEXT("ATP"),1,.68,Oro);
            if(e.Frase==6)
            {
                Barra(e,V(-5.8,-.2,-4.88),V(5.8,-.2,-4.88),.42,0x6F568E,12);
                for(int j=0;j<10;j++)
                {
                    Esfera(e,V(-4.5+j,.45,-3.71-1.13*Fase(.28*e.T+j*.14)),.127,Verde,8);
                }
                Rotulo(e,V(-4.82,.12,-4.88),TEXT("Depósito de calcio"),-1,-4.67,Verde);
            }
        }
        else
        {
            for(int i=0;i<6;++i)
            {
                const double u=Fase(.17*i+.125*e.T);
                const V p(-4.64+i*1.6+u,1,-1.44+4.47*u);
                if(u<.83)Carbonico(e,p,.65,Oro);
                else Esfera(e,p,.25,Verde);
            }
            Rotulo(e,V(-4.11,.99,.71),TEXT("CO₂ del tejido"),-1,.07,Rosa);
            Rotulo(e,V(4.08,.69,3.15),TEXT("Retorno venoso"),1,3.95,Azul);
            Rotulo(e,V(-2.58,.86,3.15),TEXT("Bicarbonato"),-1,4.25,Verde);
        }
        Gases(e);
    }
}

static void Comparar(Escena& e,const TCHAR* izq,const TCHAR* der,double a,double b,
    const TCHAR* valorA,const TCHAR* valorB,const TCHAR* unidad,double ua,double ub,Color ca,Color cb)
{
    // El valor de una media experimental permanece fijo desde el primer cuadro.
    // Solo se anima el énfasis al nombrar cada grupo, nunca la magnitud medida.
    constexpr double cero=-4.09,alto=7.91;
    const double escala=alto/FMath::Max(a,b);
    e.Anatomia({},V(0.,0.,0.),39.5,-90.,.01);
    Barra(e,V(-6.9,.18,cero),V(6.9,.18,cero),.047,Acero,8);
    for(int i=1;i<=4;i++)
    {
        const double z=cero+i*alto/4.;
        Barra(e,V(-6.9,-.3,z),V(6.9,-.3,z),.026,0x648597,6);
        Barra(e,V(-6.91,.03,z),V(-6.59,.03,z),.051,Acero,6);
    }
    for(int j=0;j<2;j++)
    {
        const double x=j==0?-3.15:3.15;
        const double h=(j==0?a:b)*escala;
        const double foco=j==0?1.-ub:ub;
        const Color color=j==0?ca:cb;
        const int lado=j==0?-1:1;
        const double ancho=1.56;
        e.Caja(V(x,0,cero+h*.5),V(ancho,.24,h*.5),color);
        e.Caja(V(x,.275,cero+h-.051),V(ancho,.06,.051),j==0?0xFFE2BE:0xBAFFFF);
        if(foco>.01)
        {
            const double r=foco*(.026+.019*ua);
            for(int k=-1;k<=1;k+=2)
            {
                const double xx=x+k*(ancho+.06);
                Barra(e,V(xx,.31,cero+.06),V(xx,.31,cero+h),r,Blanco,8);
            }
        }
        Rotulo(e,V(x+lado*ancho,.3,cero+.09),j==0?izq:der,lado,-3.66,color);
        Rotulo(e,V(x+lado*ancho,.3,cero+h),j==0?valorA:valorB,lado,cero+h+.69,Blanco);
    }
    const TCHAR* metrica=e.Id==TEXT("k_miopatia")?TEXT("Diferencia arteriovenosa"):
        e.Id==TEXT("k_resonancia")?TEXT("Flujo del ciclo"):TEXT("Aumento del consumo");
    e.Dato(metrica,unidad,Crema);
    e.Dato(izq,valorA,ca);
    e.Dato(der,valorB,cb);
}
static void Deficit(Escena& e)
{
    // La rama hacia lactato es comparativa. No se simulan mutaciones individuales.
    const double bloqueo=Paso(e,1.13,2.07);
    // Preservar una cantidad visible de producto incluso durante el descenso.
    // La actividad del complejo disminuye en el esquema, sin desaparecer.
    const double desvio=Paso(e,2.03,2.72);
    const V entrada(-6.71,0,.8);
    const V cruce(-2.69,.11,.8);
    const V destino(5.75,0,2.33);
    const V lactato(4.94,0,-2.99);
    for(int j=0;j<2;++j)
    {
        Bilamina(e,V(-.22+j*.86,-1,2.75),3.06,.244,true,.97);
    }
    e.Bola(V(2.76,-.48,2.39),V(1.1,.74,1.41),bloqueo>.5?0xA34D59:0x477A98,R0,16);
    e.Bola(V(2.25,-.44,1.42),V(1.15,.59,.88),0x905D89,R0,14);
    e.Bola(V(-1.45,-.89,-2.98),V(1.65,.8,.89),0x376F85,R0,14);
    e.Tubo({entrada,cruce,V(-.12,.11,2.43),V(2.5,.06,2.45),destino},.058,Acero,6);
    if(desvio>.001)e.Tubo({cruce,V(-1.82,.1,-2.98),lactato},.079*desvio,Verde,6);
    for(int i=0;i<3;++i)
    {
        const double u=Fase(.172*e.T+i/3.0);
        V p=Mezcla(entrada,cruce,u);
        Carbonos(e,{p+V(-.37,.31,.09),p+V(0,.31,-.08),p+V(.37,.31,.09)},{Oro,Oro,Oro},.37);
        const V otro=u<.47?Mezcla(cruce,V(-.12,.11,2.43),u/.47):Mezcla(V(-.12,.11,2.43),V(2.45,.11,2.45),(u-.47)/.53);
        if(i==0||bloqueo<.85)Carbonos(e,{otro+V(-.37,.31,.09),otro+V(0,.31,-.08),otro+V(.37,.31,.09)},{Oro,Oro,Oro},.37);
        const V fin=Mezcla(V(2.81,.31,2.39),destino,u);
        if((i==0&&Fase(e.T*.083)<.29)||bloqueo<.71)Carbonos(e,{fin,fin+V(.41,0,.15)},{Crema,Crema},.39);
        if(desvio>.001)
        {
            const V q=u<.42?Mezcla(cruce,V(-1.82,.1,-2.98),u/.42):Mezcla(V(-1.82,.1,-2.98),lactato,(u-.42)/.58);
            Carbonos(e,{q+V(-.37,.31,.09),q+V(0,.31,-.08),q+V(.37,.31,.09)},{Oro,Oro,Oro},.37*desvio);
            if(u>.42)Esfera(e,q+V(0,.3,-.43),.16*desvio,Rojo,8);
        }
    }
    if(bloqueo>.01)
    {
        for(int j=0;j<4;++j)
        {
            const V p(1.71+.05*Onda(.1*e.T+j),.44,3.23+.45*j);
            Carbonos(e,{p-V(.35,0,.12),p,p+V(.35,0,-.12)},{Oro,Oro,Oro},.348*bloqueo);
        }
    }
    const double resto=.84-.29*bloqueo;
    Carbonos(e,{destino+V(-.41,.45,.14),destino+V(.41,.45,-.14)},{Crema,Crema},resto);
    Coa(e,destino+V(1.05,.45,-.08),.57);
    Rotulo(e,entrada,TEXT("Piruvato · 3 C"),-1,1.27,Oro);
    Rotulo(e,V(2.96,.24,2.54),bloqueo>.5?TEXT("Menos actividad PDH"):TEXT("Complejo PDH"),1,4.32,Rosa);
    Rotulo(e,destino,TEXT("Acetil-CoA · 2 C"),1,1.43,Crema);
    if(desvio>.07)Rotulo(e,lactato,TEXT("Lactato · 3 C"),1,-3.14,Verde);
    e.Dato(TEXT("Vía"),TEXT("Piruvato a acetilo"),Oro);
    e.Dato(TEXT("Actividad"),bloqueo>.5?TEXT("Reducida"):TEXT("Referencia"),Rosa);
    if(e.Frase>=4)e.Dato(TEXT("Especialmente sensible"),TEXT("Cerebro"),Azul);
}
static void Oxidacion(Escena& e,bool miopatia)
{
    if(miopatia&&e.Frase>=3)
    {
        Comparar(e,TEXT("Miopatía"),TEXT("Comparación"),7.7,15.2,TEXT("7,7"),TEXT("15,2"),
            TEXT("ml O₂/dl de sangre"),Paso(e,3.61,4.34),Paso(e,4.93,5.35),Rosa,Azul);
        return;
    }
    const double consumo=FMath::Max(0.0,e.Flujo.VO2Musculo);
    const double aporte=FMath::Max(0.0,e.Flujo.OfertaMusculo);
    const double extraccion=Clamp01(consumo/FMath::Max(1.0,aporte));
    const double fraccion=Cobertura(e);
    // La fase no depende de fluctuaciones instantáneas del gasto. De ese modo,
    // un cambio de control no hace saltar los hematíes a otro extremo del vaso.
    const double ritmo=miopatia?1.0:.54;
    Vaso(e,3.33,e.T*.061*ritmo,7.91,false);
    Organelo(e,V(-1.97,0,-2.63),.51,1,0);
    Fibra(e,V(4.83,-.58,-2.65),2.36,.64,0xB86565);
    for(int i=0;i<12;++i)
    {
        const double u=Fase(.174*e.T+.037*i+.137*i);
        const double entrega=Suave((extraccion*10.0+.33-(i%7))/.63);
        const V q(-5.28+.44*i,1.05,2.55-u*4.03);
        Oxigeno(e,q,.72*(.08+.92*entrega)*FMath::Sin(.5*Tau*u));
    }
    for(int i=0;i<4;++i)
    {
        const double u=Fase(.181*e.T+i*.25);
        Moneda(e,Arco(V(1.29,.48,-2.41),V(4.19,.51,-2.57),u,1.09),.56*fraccion,3);
    }
    Rotulo(e,V(-5.44,0,3.25),TEXT("Sangre arterial"),-1,4.42,Rosa);
    Rotulo(e,V(5.64,0,3.28),TEXT("Salida venosa"),1,4.31,Azul);
    Rotulo(e,V(-3.36,.51,-2.61),miopatia?TEXT("Menor capacidad"):TEXT("Mitocondria"),-1,-3.52,Crema);
    Rotulo(e,V(4.38,.26,-2.61),TEXT("Trabajo muscular"),1,-2.48,Oro);
    if(miopatia)
    {
        e.Dato(TEXT("Capacidad relativa"),FString::Printf(TEXT("%.0f %%"),100.0*e.Flujo.CapacidadOxidativa),Rosa);
    }
    else
    {
        e.Dato(TEXT("Gasto cardíaco"),FString::Printf(TEXT("%.1f L/min"),e.Flujo.Gasto),Rosa);
    }
    e.Dato(TEXT("O₂ extraído"),FString::Printf(TEXT("%.0f %%"),100.0*extraccion),Azul);
    CoberturaDato(e);
}
static void Manometro(Escena& e)
{
    if(e.Frase>=5)
    {
        Comparar(e,TEXT("Cálculo"),TEXT("Aumento medio"),20.0,151.0,TEXT("20"),TEXT("151"),TEXT("µl de O₂ adicional"),
            Paso(e,5.01,5.41),Paso(e,6.02,6.59),Crema,Verde);
        return;
    }
    const double desnivel=Paso(e,2.18,3.72)*1.92;
    const Color vidrio=0x94C8D6;
    // Esquema de un manómetro en U. Sólo el brazo izquierdo comunica con el gas.
    e.Caja(V(0,-.73,-4.88),V(7.81,1.73,.26),0x695141);
    e.Caja(V(3.51,-1.03,-.09),V(2.07,.26,4.49),0x345267);
    for(int i=0;i<=20;i++)
    {
        const double z=-3.55+.36*i;
        Barra(e,V(3.52,-.53,z),V(3.52+(i%5==0?.49:.28),-.53,z),.048,Blanco,8);
    }
    const V frasco(-3.54,0,-2.07);
    for(int i=0;i<2;++i)
    {
        const double lado=i==0?-1.0:1.0;
        TArray<V> perfil;
        perfil.Add(frasco+V(.75*lado,0,3.46));perfil.Add(frasco+V(.75*lado,0,2.27));
        perfil.Add(frasco+V(1.94*lado,0,1.19));perfil.Add(frasco+V(1.94*lado,0,-1.81));
        perfil.Add(frasco+V(1.56*lado,0,-2.19));perfil.Add(frasco+V(0,0,-2.19));
        e.Tubo(perfil,.094,vidrio,10);
        const double x=i==0?2.46:4.74;
        for(int j=-1;j<=1;j+=2)Barra(e,V(x+j*.293,.01,-3.31),V(x+j*.293,.01,4.01),.048,vidrio,7);
        const double altura=.71-lado*desnivel;
        Barra(e,V(x,.13,-3.24),V(x,.13,altura),.216,Verde,12);
        e.Bola(V(x,.13,altura),V(.216,.216,.094),0x9BFFE0,R0,12);
    }
    e.Tubo({V(2.46,.13,-3.24),V(2.54,.13,-3.61),V(2.96,.13,-3.94),V(4.24,.13,-3.94),V(4.66,.13,-3.61),V(4.74,.13,-3.24)},.217,Verde,10);
    e.Tubo({V(-3.54,0,1.43),V(-3.54,0,3.34),V(-3.19,0,3.83),V(2.17,0,3.83),V(2.46,0,3.51),V(2.46,0,3.09)},.152,vidrio,10);
    e.Caja(V(-3.54,-.05,1.31),V(.91,.41,.18),0xAC7C53);
    // Unión sellada del brazo de medida. El otro brazo queda abierto.
    e.Caja(V(2.46,.01,3.67),V(.39,.24,.21),0xADA995);
    e.Caja(V(2.46,.04,3.54),V(.4,.27,.061),0x839EAE);
    e.Caja(V(-3.57,-.14,-3.62),V(1.84,.34,.49),0x9A494A);
    for(int j=0;j<13;++j)
    {
        const V p(-4.98+.24*j,.19,-3.27+.16*Onda(j*.23));
        e.Bola(p,V(.264,.34,.211),j%2?0xD46358:0xC24C48,R0,9);
    }
    e.Caja(V(-4.74,.06,-1.31),V(.44,.43,.22),Acero);
    Esfera(e,V(-4.84,.06,-1.01),.146,Blanco,9);
    Esfera(e,V(-4.54,.06,-1.08),.131,Blanco,9);
    for(int i=0;i<5;++i)
    {
        const double u=Fase(e.T*.14+i*.2);
        Oxigeno(e,V(-4.13+.41*i,.32,.28-3.11*u),.43*(1-u*.51));
        if(e.Frase>=2)Carbonico(e,Arco(V(-3.29,.42,-3.13),V(-4.69,.35,-1.16),u,.62),.35,Oro);
    }
    Rotulo(e,V(-4.33,.25,-3.41),TEXT("Músculo pectoral"),-1,-3.05,Rosa);
    if(e.Frase>=2)Rotulo(e,V(-4.66,.25,-1.13),TEXT("Absorbe CO₂"),-1,.56,Crema);
    Rotulo(e,V(2.46,.21,.71+desnivel),TEXT("Lado del frasco"),1,3.04,Verde);
    Rotulo(e,V(4.74,.21,.71-desnivel),TEXT("Referencia"),1,-1.45,Azul);
    e.Dato(TEXT("Medición"),TEXT("Presión del gas"),Crema);
    e.Dato(TEXT("Año"),TEXT("1936"),Azul);
}
static V Sitio(int i)
{
    const double a=.25-i/7.0;
    return V(5.39*Cose(a),0,3.84*Onda(a));
}
static void Descubrimiento(Escena& e)
{
    // Grafo histórico reducido. En 1937 aún no figuraba el acetil-CoA.
    const int cantidad[7]={6,6,5,4,4,4,4};
    const Color colores[7]={Oro,Crema,Violeta,Rosa,Azul,Azul,Verde};
    const int avance=e.Frase<1?0:e.Frase<2?2:e.Frase<4?3:e.Frase<5?6:7;
    const bool bloqueo=e.Frase==2||e.Frase==3;
    for(int i=0;i<7;i++)
    {
        const V p=Sitio(i),fin=Sitio((i+1)%7);
        if(i<avance)
        {
            const double u=Fase(e.T*.235+.12*i);
            Barra(e,p,fin,.068,Acero);
            Esfera(e,Mezcla(p,fin,u),.143,Electrones,10);
        }
        else if(i<6||e.Frase>=5)
        {
            for(int k=1;k<7;++k)Esfera(e,Mezcla(p,fin,k/7.0),.049,0x3D6374,7);
        }
        for(int j=0;j<cantidad[i];j++)
        {
            const V nodo=p+V((j%3-1)*.58,.28,(j/3-.5)*.58);
            Esfera(e,nodo,.316,i<=avance?colores[i]:0x7890A4,10);
        }
    }
    if(bloqueo)
    {
        const V bloqueoP=Mezcla(Sitio(3),Sitio(4),.4);
        Barra(e,bloqueoP-V(.38,0,.58),bloqueoP+V(.38,0,.58),.147,Rojo);
        Barra(e,bloqueoP-V(.38,0,-.58),bloqueoP+V(.38,0,-.58),.147,Rojo);
        for(int i=0;i<4;++i)
        {
            const double s=Paso(e,2.09+i*.26,2.4+i*.26);
            for(int j=0;j<4;++j)Esfera(e,V(.49+i*.87+.26*(j%2),.15,-1.69+.25*(j/2)),.144*s,Rosa,8);
        }
    }
    if(e.Frase>=7)
    {
        const V p=Mezcla(V(-1.23,.31,.27),V(-.52,.21,2.64),Paso(e,7.01,7.94));
        Carbonos(e,{p,p+V(.74,0,.12)},{Oro,Oro},.67);Coa(e,p+V(1.38,0,.15),.62);
    }
    Rotulo(e,Sitio(0),TEXT("Citrato"),1,4.32,Oro);
    Rotulo(e,Sitio(2),TEXT("Alfa-cetoglutarato"),1,-.44,Violeta);
    if(e.Frase<4)
    {
        Rotulo(e,Sitio(3),TEXT("Succinato"),1,-3.97,Rosa);
        Rotulo(e,Sitio(4),TEXT("Fumarato"),-1,-3.95,Azul);
    }
    else
    {
        Rotulo(e,Sitio(5),TEXT("Malato"),-1,-2.26,Azul);
        Rotulo(e,Sitio(6),TEXT("Oxaloacetato"),-1,2.99,Verde);
    }
    e.Dato(TEXT("Sheffield"),TEXT("1937"),Crema);
    e.Dato(TEXT("Prueba"),bloqueo?TEXT("Acumulación"):avance==7?TEXT("Regeneración"):TEXT("Productos"),Verde);
}
static void Giro(Escena& e)
{
    // Vista desde el lado de la membrana. Sentido antihorario durante la hidrólisis.
    // Primero se distingue el eje en el centro. La vista se abre para seguir
    // la punta del marcador cuando la señal fluorescente ocupa el campo.
    e.Anatomia({},V(0.,0.,0.),29.8+13.8*Paso(e,1.21,2.03));
    const double a=.08+.78*FMath::Max(0.0,double(e.Frase)+e.Fase-3.02);
    const double aparece=Paso(e,1.95,2.47);
    TArray<V> aro;
    for(int i=0;i<=84;i++)aro.Add(V(5.92*Cose(i/84.0),-.95,5.92*Onda(i/84.0)));
    e.Tubo(aro,.085,Acero,9);
    for(int k=0;k<6;k++)
    {
        const double f=k/6.0;
        const V p(1.31*Cose(f),-.14,1.31*Onda(f));
        e.Bola(p,V(.849,.94,.856),k%2==0?0x6D65AC:0x467AA4,R0,17);
    }
    Esfera(e,V(0,.82,0),.51,Oro,16);
    const V p(0,1.26,0),q(4.9*Cose(a),1.26,4.9*Onda(a));
    if(aparece>.01)
    {
        Barra(e,p,Mezcla(p,q,aparece),.133,Proton,10);
        for(int i=0;i<28;++i)
        {
            const V punto=Mezcla(p,q,aparece*i/27.0);
            Esfera(e,punto,.156*aparece,i%2?0x9FFF76:0x79DF8D,8);
        }
        if(e.Frase>=3)for(int i=0;i<19;i++)
        {
            const double u=a-(i+1)*.008;
            Esfera(e,V(4.89*Cose(u),.96,4.89*Onda(u)),.119*(1-i/23.0),Verde,8);
        }
    }
    Rotulo(e,V(-1.37,-.14,-.83),TEXT("Cabeza F1"),-1,-2.34,Violeta);
    Rotulo(e,V(0,.87,.05),TEXT("Eje central"),-1,1.34,Oro);
    if(aparece>.7)Rotulo(e,Mezcla(p,q,.76),TEXT("Actina fluorescente"),1,3.13,Proton);
    e.Dato(TEXT("Experimento"),TEXT("Noji y cols. · 1997"),Azul);
    if(e.Frase>=3)e.Dato(TEXT("Reacción"),TEXT("Consume ATP"),Oro);
    if(e.Frase>=4)e.Dato(TEXT("Observación"),TEXT("Más de 100 giros"),Verde);
}

struct FSubunidad
{
    Color RGB=0;
    TArray<V> Verts;
    TArray<int32> Caras;
};
static TArray<FSubunidad> Cargar8H9S()
{
    // Lai et al., Mol Cell 83 (2023), doi:10.1016/j.molcel.2023.04.029.
    // Protein Data Bank 8H9S (CC0). Las 28 cadenas de proteína suman 38 630
    // posiciones atómicas. Eje Y invertido para preservar la quiralidad en UE.
    // Se omiten ligandos y lípidos. Superficies gaussianas
    // sigma 2,3 Å, paso 1,25 Å, nivel 0,018 átomos/Å³, reducidas a 43 090 caras.
    const FString Archivo=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Datos/Astra/8h9s.bin"));
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*Archivo)||Bytes.Num()<8||Bytes.Num()>4000000)return {};
    FMemoryReader Ar(Bytes,true);
    uint32 Firma=0,N=0;
    Ar<<Firma<<N;
    if(Firma!=0x31305341u||N!=28u)return {};
    TArray<FSubunidad> Partes;
    Partes.Reserve(int32(N));
    int32 suma=0;
    for(uint32 i=0;i<N;i++)
    {
        FSubunidad Parte;
        uint32 nv=0,nt=0;
        Ar<<Parte.RGB<<nv<<nt;
        if(Ar.IsError()||nv<4||nv>10000||nt<4||nt>10000||Ar.TotalSize()-Ar.Tell()<12*(int64(nv)+int64(nt)))return {};
        Parte.Verts.Reserve(int32(nv));
        for(uint32 j=0;j<nv;j++)
        {
            float x=0,y=0,z=0;
            Ar<<x<<y<<z;
            if(!FMath::IsFinite(x)||!FMath::IsFinite(y)||!FMath::IsFinite(z)||x*x+y*y+z*z>144.f)return {};
            Parte.Verts.Emplace(double(x),double(y),double(z));
        }
        Parte.Caras.SetNumUninitialized(int32(nt*3));
        for(int32& idx:Parte.Caras)
        {
            Ar<<idx;
            if(idx<0||idx>=int32(nv))return {};
        }
        suma+=int32(nt);
        Partes.Add(MoveTemp(Parte));
    }
    if(Ar.IsError()||Ar.Tell()!=Ar.TotalSize()||suma!=43090)return {};
    return Partes;
}
static void Crio(Escena& e)
{
    // El único dato persistente es la geometría inmutable compartida por todos los fotogramas.
    static const TArray<FSubunidad> Estructura=Cargar8H9S();
    if(Estructura.IsEmpty())
    {
        e.Dato(TEXT("PDB 8H9S"),TEXT("Archivo no disponible"),Rosa);
        return;
    }
    const double g=.13*Onda(.039*e.T)+.72*Paso(e,1.21,4.83)+.23*Paso(e,5.83,7.95);
    const double inclinacion=9.1*Onda(.024*e.T);
    const FQuat rot=FRotator(inclinacion,360*g,0).Quaternion();
    const double escala=.76+.179*Paso(e,1.07,3.32);
    const auto Mundo=[&](const V& p)->V{return rot.RotateVector(p)*escala;};
    TArray<V> v;
    for(const FSubunidad& cadena:Estructura)
    {
        v.Reset(cadena.Verts.Num());
        for(const V& p:cadena.Verts)v.Add(Mundo(p));
        e.Malla(v,cadena.Caras,cadena.RGB);
    }
    // 0,051154 unidades de escena por Å, según el generador. La regla gira con la escala.
    const V base(-6.25,.19,-4.43);
    const V fin=base+V(50*.051154*escala,0,0);
    Barra(e,base,fin,.052,Blanco);
    for(int i=0;i<2;i++)
    {
        const V centro=i==0?base:fin;
        Barra(e,centro-V(0,0,.17),centro+V(0,0,.17),.042,Blanco);
    }
    Rotulo(e,base,TEXT("5 nm"),-1,-4.71,Blanco);
    Rotulo(e,Mundo(V(.05,.44,4.11)),TEXT("Anillo de 8 piezas"),-1,4.21,Verde);
    Rotulo(e,Mundo(V(.04,.29,.74)),TEXT("Eje central"),1,1.54,Oro);
    Rotulo(e,Mundo(V(.31,1.37,-2.43)),TEXT("Cabeza catalítica"),1,-2.91,Violeta);
    e.Dato(TEXT("Estructura humana"),TEXT("PDB 8H9S"),Azul);
    e.Dato(TEXT("Mapa original"),TEXT("2,53 Å"),Verde);
    e.Dato(TEXT("Vista"),TEXT("Superficie reducida"),Crema);
}
static void Resonancia(Escena& e)
{
    if(e.Frase>=5)
    {
        Comparar(e,TEXT("Sedentarios · 8"),TEXT("Entrenados · 7"),59.6,91.7,TEXT("59,6"),TEXT("91,7"),
            TEXT("nmol/g/min"),Paso(e,5.02,5.5),Paso(e,6.03,6.54),Azul,Verde);
        return;
    }
    e.Anatomia({},V(0.,0.,0.),40.9-6.3*Paso(e,1.7,2.23)+4.9*Paso(e,4.58,4.97));
    // La señal ilustrativa carece expresamente de coordenadas espectrales numéricas.
    if(e.Frase<2)
    {
        for(int j=0;j<3;++j)
        {
            TArray<V> aro;
            for(int i=0;i<=64;i++)
            {
                const double u=i/64.0;
                aro.Add(V(-2.92+j*1.03+1.86*Cose(u),2.71*Cose(u),3.82*Onda(u)));
            }
            e.Tubo(aro,.89,j==0?0xB0CAD4:j==1?Acero:0x8EABBB,15);
        }
        e.Bola(V(2.79,-.08,.19),V(4.17,1.67,1.84),0xA85158,R0,20);
        e.Bola(V(5.15,-.15,-.21),V(3.06,1.05,1.04),0xC78372,R0,16);
        for(int j=0;j<6;++j)
        {
            TArray<V> vueltas;
            for(int i=0;i<=32;i++)
            {
                const double u=i/32.0;
                vueltas.Add(V(.61+j*.55+.22*Cose(u),2.16*Cose(u),2.14*Onda(u)));
            }
            e.Tubo(vueltas,.079,Crema,8);
        }
        Rotulo(e,V(-3.56,.13,3.42),TEXT("Imán"),-1,4.16,Azul);
        Rotulo(e,V(2.75,1.54,1.63),TEXT("Bobina"),1,3.47,Crema);
        Rotulo(e,V(4.54,.12,-1.16),TEXT("Pantorrilla"),1,-2.87,Rosa);
    }
    else
    {
        const V p(-4.3,.04,2.31);
        const V q(3.24,.04,2.31);
        Carbonos(e,{p,p+V(1.11,0,.49)},{Azul,Oro},.84);
        for(int j=0;j<5;j++)
        {
            const V pos=q+V((j-2)*.88,0,.26*Cose(.5*j));
            if(j>0)Barra(e,pos+V(-.88,0,-.52*Cose(.5*j)),pos,.079,Acero);
            Esfera(e,pos,.368,j==3?Oro:Azul);
        }
        const double u=Fase(.143*e.T);
        Esfera(e,Arco(p+V(1.1,0,.49),q+V(.88,0,-.27),u,1.45),.166,Oro,10);
        TArray<V> linea;
        const double f=Paso(e,2.18,4.71);
        for(int j=0;j<=196;j++)
        {
            const double x=j/196.0;
            const double a=(x-.29)*43.0,b=(x-.71)*38.0;
            const double h=(.37+2.46*f)/(1+a*a)+(.16+1.33*f*f)/(1+b*b)+.041*Onda(61*x);
            linea.Add(V(14*x-7,0,-3.69+h));
        }
        e.Tubo(linea,.057,Verde,7);
        Rotulo(e,p,TEXT("Acetato marcado"),-1,3.39,Oro);
        Rotulo(e,q,TEXT("Glutamato"),1,3.07,Azul);
        Rotulo(e,linea[57],TEXT("Señal ilustrativa"),-1,-2.06,Verde);
    }
    e.Dato(TEXT("Técnica"),TEXT("Espectroscopia"),Azul);
    e.Dato(TEXT("Trazador"),TEXT("Carbono 13"),Oro);
    e.Dato(TEXT("Estado"),TEXT("Reposo"),Verde);
}
} // namespace AstraRespiracionCelular

void AstraKrebs(FAstraEscena& E)
{
    using namespace AstraRespiracionCelular;
    if(E.Id==TEXT("k_matriz"))Matriz(E);
    else if(E.Id==TEXT("k_piruvato"))Piruvato(E);
    else if(E.Id==TEXT("k_citrato"))Citrato(E);
    else if(E.Id==TEXT("k_vuelta"))Vuelta(E);
    else if(E.Id==TEXT("k_cadena"))Cadena(E);
    else if(E.Id==TEXT("k_sintasa"))Sintasa(E);
    else if(E.Id==TEXT("k_balance"))Balance(E);
    else if(E.Id==TEXT("k_deficit"))Deficit(E);
    else if(E.Id==TEXT("k_bombeo"))Oxidacion(E,false);
    else if(E.Id==TEXT("k_miopatia"))Oxidacion(E,true);
    else if(E.Id==TEXT("k_manometro"))Manometro(E);
    else if(E.Id==TEXT("k_descubrimiento"))Descubrimiento(E);
    else if(E.Id==TEXT("k_giro"))Giro(E);
    else if(E.Id==TEXT("k_crio"))Crio(E);
    else if(E.Id==TEXT("k_resonancia"))Resonancia(E);
}


#if !UE_BUILD_SHIPPING
void AstraOrganeloCine(FAstraEscena& E,double Proporcion){
    AstraRespiracionCelular::Organelo(E,FVector(0.),1.,Proporcion,1);
}
#endif
