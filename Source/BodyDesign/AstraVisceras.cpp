#include "AstraEscena.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Dos fuentes anatómicas independientes. TC clínica s0667 en su propio sistema de coordenadas,
// y biblioteca HuBMAP en sus ejes de referencia. Ninguna se registra sobre el sujeto de la otra.
namespace AstraOrganosViscerales
{
using Escena=FAstraEscena;
using V=FVector;
using Linea=TArray<FVector>;
constexpr double DosPi=6.28318530717958647692;
constexpr uint32 Menta=0x7FE3C3,Ambar=0xF3BB5E,Rosa=0xF88977,Cielo=0x83C5EB,Lila=0xBF9ADC,
                 Marfil=0xF7E2B9,Berenjena=0x603E5E,Vino=0x923D54,Verde=0x3D897E,
                 Vaso=0x985464,Epitelio=0xD2867E,Tejido=0xAC5B58,Acero=0x697F92;
double Frac(double a){return a-FMath::FloorToDouble(a);}
double Acota(double a){return FMath::Clamp(a,0.,1.);}
double S(double a){a=Acota(a);return a*a*(3.-2.*a);}
double Paso(const Escena& e,double inicio,double fin){return S((e.Frase+e.Fase-inicio)/(fin-inicio));}
double Onda(double t){return FMath::Sin(t);}
double Coseno(double t){return FMath::Cos(t);}
double Mezcla(double a,double b,double t){return (1.-t)*a+t*b;}
FString Pct(double q){return FString::Printf(TEXT("%.0f %%"),100.*q);}
FString Glicemia(const Escena& e){return FString::Printf(TEXT("%.0f mg/dL"),e.Flujo.Glicemia);}
FString Fluye(double q){return FString::Printf(TEXT("%.0f mL/min"),q);}
void Bola(Escena& e,V p,double r,uint32 rgb,int32 n=9){e.Bola(p,V(r),rgb,FRotator::ZeroRotator,n);}
void Aro(Escena& e,V centro,double rx,double rz,double r,uint32 rgb,int32 n=40)
{
    Linea linea; linea.Reserve(n+1);
    for(int32 i=0;i<=n;++i)
    {
        const double a=DosPi*i/n;
        linea.Add(centro+V(rx*Coseno(a),0.,rz*Onda(a)));
    }
    e.Tubo(linea,r,rgb,8);
}
V Bezier(const Linea& tray,double u)
{
    const int32 n=tray.Num()-1;
    if(n<=0) return n==0?tray[0]:V::ZeroVector;
    const double a=Acota(u)*n;
    const int32 i=FMath::Min(FMath::FloorToInt(a),n-1);
    const V& p=tray[i];const V& q=tray[i+1];
    const V d0=.5*(q-tray[FMath::Max(i-1,0)]),d1=.5*(tray[FMath::Min(i+2,n)]-p);
    const double r=a-i;
    return (1.-S(r))*p+S(r)*q+r*(1.-r)*((1.-r)*d0-r*d1);
}
void Canal(Escena& e,const Linea& tray,double radio,uint32 color,int32 pasos=30,int32 lados=9)
{
    Linea lista;lista.Reserve(pasos+1);
    for(int32 i=0;i<=pasos;++i) lista.Add(Bezier(tray,double(i)/pasos));
    e.Tubo(lista,radio,color,lados);
}
void Trazador(Escena& e,const Linea& tray,double t,double r,uint32 rgb,int32 n=4)
{
    for(int32 j=0;j<n;++j)
    {
        const double u=Frac(t+double(j)/n),fade=S(11.*FMath::Min(u,1.-u));
        if(fade>.015) Bola(e,Bezier(tray,u),r*fade,rgb);
    }
}
void TejidoBlando(Escena& e,V centro,V radios,uint32 color,double nucleo=.375)
{
    e.Bola(centro,radios,color,FRotator::ZeroRotator,14);
    e.Bola(centro+V(-.04,.902*radios.Y,.07),radios*nucleo,Berenjena,FRotator::ZeroRotator,10);
}
// HRA1. Primeros cinco conjuntos en mm del Visible Human femenino. Siete componentes del
// ganglio de referencia animal. Las fuentes DOI y transformaciones están al final del binario.
struct FHraVisceral
{
    struct FParte
    {
        Linea puntos;
        TArray<int32> triangulos;
    } partes[12];
    bool valida=false;
    FHraVisceral()
    {
        TArray<uint8> buffer;
        if(!FFileHelper::LoadFileToArray(buffer,*(FPaths::ProjectContentDir()/TEXT("Datos/Astra/visceras.astra"))))return;
        int32 off=0;
        auto Leer=[&](void* salida,int32 n)
        {
            if(n<0 || off>buffer.Num()-n)return false;
            FMemory::Memcpy(salida,buffer.GetData()+off,n);
            off+=n;return true;
        };
        uint32 magic=0;
        if(!Leer(&magic,4)||magic!=0x31415248u)return;
        for(FParte& m:partes)
        {
            int32 nv=0,nf=0;
            if(!Leer(&nv,4)||!Leer(&nf,4)||nv<3||nv>48000||nf<1||nf>24000)return;
            m.puntos.Reserve(nv);
            for(int32 j=0;j<nv;++j)
            {
                float pos[3];if(!Leer(pos,12))return;
                const V p(pos[0],pos[1],pos[2]);
                if(p.ContainsNaN()||p.SizeSquared()>10000.)return;
                m.puntos.Add(p);
            }
            m.triangulos.SetNumUninitialized(3*nf);
            if(!Leer(m.triangulos.GetData(),12*nf))return;
            for(int32 ix:m.triangulos)if(ix>=nv||ix<0)return;
        }
        valida=true;
    }
    void Parte(Escena& e,int32 i,uint32 color,double escala,FQuat rot,V delta=V::ZeroVector,double corte=15.)const
    {
        if(!valida || i<0 || i>11)return;
        const FParte& m=partes[i];
        Linea v; v.Reserve(m.puntos.Num());
        for(const V& p:m.puntos)v.Add(rot.RotateVector(escala*p)+delta);
        if(corte>=14.){e.Malla(v,m.triangulos,color);return;}
        TArray<int32> f;f.Reserve(m.triangulos.Num());
        for(int32 j=0;j<m.triangulos.Num();j+=3)
        {
            const int32 a=m.triangulos[j],b=m.triangulos[j+1],c=m.triangulos[j+2];
            if(v[a].Y+v[b].Y+v[c].Y<=3.*corte)f.Append({a,b,c});
        }
        if(f.Num())e.Malla(v,f,color);
    }
};
const FHraVisceral& Hra()
{
    static const FHraVisceral Atlas;
    return Atlas;
}
void Digestion(Escena& e)
{
    // Mismo origen y factor de escala para todas las piezas de cada encuadre.
    const double acc=Paso(e,1.19,2.32),hig= Paso(e,2.58,3.53),intestino=Paso(e,4.48,5.37);
    const double escala=.045+.025*acc-.031*hig-.006*intestino;
    const V foco(6.-15.*hig,0.,-11.-12.*acc+31.*hig-67.*intestino);
    auto En=[&](V p){return (p-foco)*escala;};
    const V est(34.5,16.5,18.75),duod(-7.5,6.75,-33.),pan(27.,3.,-13.5),
            ves(-63.75,24.,-30.75),higado(-36.75,-3.75,7.5),asa(9.,-6.,-112.5),porta(15.,2.25,23.25);
    e.Tomografia(TEXT("duodenum"),En(duod),109.5*escala,0xCD8E66);
    if(e.Frase<2)
    {
        e.Tomografia(TEXT("stomach"),En(est),160.5*escala,0xBA6B67);
        e.Rotulo(En({36.,62.,42.}),TEXT("Estómago"),1,4.6,Rosa);
        e.Rotulo(En({-24.,21.,-24.}),TEXT("Duodeno"),-1,-3.5,Ambar);
    }
    else if(e.Frase<5)
    {
        e.Tomografia(TEXT("pancreas"),En(pan),133.5*escala,0xDEA66A);
        e.Rotulo(En(pan),TEXT("Páncreas"),1,-2.64,Ambar);
        e.Rotulo(En({-37.,16.,-38.}),TEXT("Duodeno"),-1,-4.18,Marfil);
        if(e.Frase>=3)
        {
            e.Tomografia(TEXT("liver"),En(higado),201.*escala,0x924349);
            e.Tomografia(TEXT("gallbladder"),En(ves),61.5*escala,0x719865);
            e.Rotulo(En({-76.,51.,42.}),TEXT("Hígado"),-1,4.42,Rosa);
            e.Rotulo(En(ves),TEXT("Vesícula"),-1,-.97,Menta);
        }
    }
    else
    {
        e.Tomografia(TEXT("small_bowel"),En(asa),225.*escala,0xC88271);
        e.Tomografia(TEXT("portal_vein_and_splenic_vein"),En(porta),187.5*escala,0x6893BA);
        e.Rotulo(En(asa),TEXT("Intestino delgado"),1,-3.15,Rosa);
        e.Rotulo(En(porta),TEXT("Sistema porta"),-1,4.31,Cielo);
    }
    e.Dato(TEXT("Anatomía"),TEXT("TC · s0667"));
    e.Dato(TEXT("Flujo regional"),Fluye(e.Flujo.PerfusionDigestiva),Rosa);
    e.Dato(TEXT("Consumo O₂"),Fluye(e.Flujo.VO2Digestivo),Menta);
}
void Absorcion(Escena& e)
{
    const double foco=Paso(e,.51,1.93);
    const double mov=Mezcla(2.5,1.1,foco);
    for(int32 i=-4;i<=4;++i)
    {
        const double x=i*1.99;
        const V base(x,-.24,-.14-.09*x*x*(1.-foco));
        e.Bola(base,{1.07,1.28,mov+.61},i%2?Epitelio:0xC57775,FRotator::ZeroRotator,17);
        e.Bola(base+V(.09,.89,-.55),{.535,.43,.71},Berenjena,FRotator::ZeroRotator,11);
        for(int32 j=-3;j<=3;++j)
        {
            const double a=base.Z+mov+.32-.021*j*j,q=x+.245*j;
            e.Tubo({{q,.09,a-.25},{q+.05,.12,a+.88}},.098,0xEFAD93,7);
        }
    }
    e.Tubo({{-8.75,-.27,-4.34},{8.75,-.27,-4.34}},.834,Vaso,14);
    for(int32 i=0;i<8;++i)
    {
        const double x=Mezcla(-8.34,8.34,Frac(.109*e.T+i/8.));
        e.Hematie({x,.61,-4.34+.17*Onda(i+e.T)},.376,e.Flujo.SvO2,FRotator(9.,0.,63.));
    }
    if(e.Frase<=1)
    {
        e.Rotulo({-.46,.12,mov+.64},TEXT("Microvellosidades"),-1,4.82,Marfil);
        e.Rotulo({2.15,.87,.1},TEXT("Enterocito"),1,.65,Rosa);
        e.Rotulo({3.7,.44,-4.38},TEXT("Capilar"),1,-4.17,Cielo);
    }
    else
    {
        // Los símbolos no representan dimensiones o velocidades moleculares.
        for(int32 j=-1;j<=1;++j)
        {
            const double x=j*4.;
            e.Caja({x,1.28,1.6},{.53,.18,.36},Verde);
            e.Caja({x+.34,1.28,-1.75},{.47,.17,.27},0x586F9D);
            e.Caja({x-1.03,1.28,-1.44},{.31,.19,.37},Berenjena);
            const double t=Frac(e.T*.214+j*.31);
            const Linea traz={{x-.13,1.75,5.12},{x,1.76,1.65},{x+.28,1.76,.11},{x+.32,1.74,-1.81},{x+.89,1.34,-4.29}};
            const V p=Bezier(traz,e.Frase>=5?t:t*.59);
            Bola(e,p,.191,Ambar,10);
            for(int32 k:{-1,1})
            {
                const V na=Bezier(traz,t*.52)+V(k*.286,.02,.14);
                Bola(e,na,.124,Cielo,8);
            }
            if(e.Frase>=4)
            {
                Trazador(e,{{x-.56,1.62,-.16},{x-1.03,1.64,-1.46},{x-1.43,1.62,-2.83}},e.T*.43,.116,Cielo,3);
                Trazador(e,{{x-1.04,1.65,-2.84},{x-.89,1.67,-1.46},{x-.82,1.62,-.35}},e.T*.43,.118,Menta,2);
            }
        }
        e.Rotulo({-4.,1.57,1.66},TEXT("SGLT1 · Na+ y glucosa"),-1,4.72,Menta);
        e.Rotulo({.31,1.62,-1.73},TEXT("GLUT2 · salida"),1,-1.5,Cielo);
        if(e.Frase>=4)e.Rotulo({-5.04,1.47,-1.41},TEXT("Bomba Na+ / K+"),-1,-2.72,Lila);
    }
    e.Dato(TEXT("Glucosa"),Glicemia(e),Ambar);
    e.Dato(TEXT("Entrada"),TEXT("2 Na+ / glucosa"),Cielo);
}
void Islote(Escena& e)
{
    // Sección de una célula beta, no contorno de un islote completo.
    const double abre=Paso(e,2.44,3.39),cierra=Paso(e,1.85,2.62);
    const double actividad=Acota(2.*e.Flujo.Insulina);
    e.Bola({0.,-1.91,.58},{6.51,2.61,4.7},0xAD6A65,FRotator::ZeroRotator,38);
    Aro(e,{0.,.1,.58},6.48,4.71,.179,0xDC907A,64);
    e.Bola({-2.76,.59,.72},{1.99,.52,1.59},Berenjena,FRotator(-18.,0.,0.),22);
    for(int32 j=0;j<6;++j)
    {
        const double a=j*.93+.51;
        const V centro(3.91*Coseno(a),.92,.74+2.73*Onda(a));
        e.Bola(centro,{.64,.27,.31},0xD59F54,FRotator(j*23.,0.,0.),14);
        for(int32 k=-1;k<=1;++k) Bola(e,centro+V(.22*k,.23,0.),.089,Marfil);
    }
    for(int32 j:{-1,1})
    {
        e.Caja({-3.09+j*(.32-.21*cierra),.3,4.71},{.143,.39,.45},Lila,FRotator(-23.,0.,0.));
        e.Caja({3.1+j*(.16+.24*abre),.3,4.72},{.144,.39,.45},Menta,FRotator(23.,0.,0.));
    }
    if(cierra<.94)Trazador(e,{{-2.71,.82,3.01},{-3.09,.84,4.78},{-3.61,.81,6.13}},.6*e.T,.135,Lila,4);
    if(abre>.07)Trazador(e,{{3.28,.86,6.17},{3.1,.86,4.71},{2.18,1.08,1.37},{1.52,1.27,-2.71}},.33*e.T,.14*abre,Menta,9);
    for(int32 j=0;j<17;++j)
    {
        const double t=Frac(.179*e.T+j*.482);
        const double x=Mezcla(-2.13,2.26,Frac(.618*j));
        const double q=t*abre*actividad;
        const V p(x,1.06,FMath::Lerp(-.33+.77*Onda(.77*j),-5.34,q));
        if(q<.78) Aro(e,p,.313,.313,.052,0xE2A2A4,13);
        for(int32 k=0;k<3;++k)Bola(e,p+V(.12*Onda(k*2.1),.169,.11*Coseno(k*2.1)),.079,Ambar,7);
    }
    e.Tubo({{-6.33,-.25,-5.3},{6.34,-.25,-5.3}},.531,Vaso,11);
    if(e.Frase>=4)Trazador(e,{{-.7,.49,-5.31},{2.3,.46,-5.18},{6.43,.51,-5.32}},e.T*.38,.144,Ambar,6);
    e.Rotulo({-3.08,.39,4.71},cierra>.54?TEXT("Potasio · cerrado"):TEXT("Canal de potasio"),-1,4.7,Lila);
    e.Rotulo({3.07,.36,4.71},abre>.55?TEXT("Calcio · entrada"):TEXT("Canal de calcio"),1,4.98,Menta);
    e.Rotulo({1.12,1.17,-2.19},TEXT("Gránulos de insulina"),1,-2.37,Ambar);
    e.Rotulo({-3.91,.22,-5.32},TEXT("Capilar"),-1,-4.81,Rosa);
    e.Dato(TEXT("Glucosa"),Glicemia(e),Ambar);
    e.Dato(TEXT("Escala"),TEXT("Célula beta"));
}
void Diabetes(Escena& e)
{
    const double acc=Acota(2.*e.Flujo.Insulina);
    const double exceso=Acota((e.Flujo.Glicemia-90.)/108.);
    e.Tomografia(TEXT("liver"),{-5.49,-.16,2.69},5.29,0xA24B4C);
    e.Tomografia(TEXT("pancreas"),{2.19,-.07,3.51},6.52,0xDFA568);
    e.Tomografia(TEXT("kidney_left"),{6.64,.0,-2.64},4.44,0xA15850);
    for(int32 i=0;i<6;++i)
    {
        const double z=-4.38+.46*i;
        e.Tubo({{-7.7,.1,z},{-1.07,.1,z+.17}},.225,i%2?Tejido:Epitelio,10);
    }
    const Linea cap={{-8.22,.8,-.71},{-4.,.71,-.86},{1.8,.81,-.48},{5.66,.84,-.81},{7.09,.35,-2.34}};
    Canal(e,cap,.49,Vaso);
    const int32 n=9+FMath::RoundToInt(exceso*18.);
    for(int32 j=0;j<n;++j)
    {
        const double u=Frac(e.T*.13+double(j)/n);
        Bola(e,Bezier(cap,u)+V(0.,.54,.18*Onda(j*3.21)),.152,Ambar);
    }
    Trazador(e,{{2.45,.81,3.13},{2.42,.91,1.54},{1.82,1.24,-.43}},e.T*.25,.144,Menta,5);
    Trazador(e,{{-4.6,1.61,1.61},{-4.11,1.61,.26},{-3.54,1.22,-.78}},e.T*.2,.141,Ambar,2+FMath::RoundToInt((1.-acc)*4.));
    Trazador(e,{{-2.51,1.26,-.54},{-2.9,.88,-1.86},{-3.18,.61,-3.85}},e.T*.24,.134,Ambar,1+FMath::RoundToInt(acc*5.));
    e.Rotulo({-5.21,.92,2.36},TEXT("Hígado"),-1,4.87,Rosa);
    e.Rotulo({2.4,.67,3.4},TEXT("Páncreas"),1,4.64,Ambar);
    e.Rotulo({-5.61,.43,-3.56},TEXT("Músculo"),-1,-3.84,Rosa);
    e.Rotulo({6.56,1.12,-2.75},TEXT("Riñón"),1,-3.62);
    e.Dato(TEXT("Glucosa"),Glicemia(e),Ambar);
    e.Dato(TEXT("Efecto relativo"),Pct(acc),Menta);
    e.Dato(TEXT("Tamaños"),TEXT("Por separado"));
}
void Pinza(Escena& e)
{
    // Ejemplo adimensional en equilibrio. No hay dosis de tratamiento ni curva clínica.
    const double inicio=Paso(e,.81,1.88);
    for(int32 k=0;k<2;++k)
    {
        const double z=2.88-k*5.34,entrada=(k?.39:1.)*inicio;
        e.Caja({-6.86,-.31,z},{1.24,.3,1.7},Acero);
        e.Caja({-6.86,.04,z-.02},{.88,.11,1.39},0x2F5268);
        if(entrada>.001)e.Caja({-6.86,.27,z-1.41+1.35*entrada},{.88,.1,1.35*entrada},Ambar);
        Canal(e,{{-5.58,.0,z-.97},{-4.29,.0,z-.95},{-3.23,.0,z},{-1.29,.0,z}},.119,Acero);
        if(entrada>.01)Trazador(e,{{-5.58,.31,z-.97},{-4.29,.31,z-.95},{-3.23,.31,z},{-1.29,.31,z}},e.T*.32*entrada,.149,Ambar,5);
        e.Caja({3.32,-.35,z},{4.65,.14,1.71},0x193349);
        Linea aporte,glucosa;
        for(int32 i=0;i<81;++i)
        {
            const double x=-1.17+i*.108;
            const double t=i*.0125;
            const double escalon=S(t*3.41)*entrada;
            aporte.Add({x,.08,z-1.38+2.61*escalon});
            glucosa.Add({x,.08,z+.06+.19*Onda(31.*t)*FMath::Exp(-4.*t)*inicio});
        }
        e.Tubo(aporte,.064,Ambar,7); e.Tubo(glucosa,.055,Menta,7);
        const double u=Frac(e.T*.113);
        Bola(e,Bezier(aporte,u),.132,Ambar);Bola(e,Bezier(glucosa,u),.132,Menta);
        e.Rotulo({-6.87,.35,z},k?TEXT("Menor respuesta"):TEXT("Mayor respuesta"),-1,k?-4.3:4.8,Marfil);
        e.Rotulo({6.84,.08,z-1.38+2.61*entrada},k?TEXT("Menos aporte"):TEXT("Más aporte"),1,k?-3.77:4.96,Ambar);
    }
    e.Dato(TEXT("Glucosa"),TEXT("Estable"),Menta);
    e.Dato(TEXT("Aporte"),TEXT("Variable"),Ambar);
    e.Dato(TEXT("Curvas"),TEXT("Ilustrativas"));
}



// Tiroides y circuito de realimentación. La superficie cervical es la segmentada en TC.
// El interior folicular y las señales hormonales son esquemas a otra escala.
void Cuello(Escena& e)
{
    const double a=Paso(e,.74,1.69),b=Paso(e,1.98,2.75);
    const double s=Mezcla(.085,.149,a)-.042*b;
    const V gl(3.97*b,.0,Mezcla(2.72,.0,a)-1.02*b);
    e.Tomografia(TEXT("thyroid_gland"),gl,61.5*s,0xE38761);
    if(e.Frase<2)
    {
        e.Tomografia(TEXT("trachea"),gl+V(11.25,-20.25,-50.25)*s,111.*s,0x739BB1);
        e.Rotulo(gl+V(18.,11.,1.)*s,TEXT("Lóbulo izquierdo"),1,4.42,Ambar);
        e.Rotulo(gl+V(-17.,7.,-3.)*s,TEXT("Lóbulo derecho"),-1,3.82,Ambar);
        e.Rotulo(gl+V(8.,-6.,-34.)*s,TEXT("Tráquea"),1,-3.65,Cielo);
    }
    else
    {
        const V h(-4.32,-.15,3.37),p(-4.32,.02,.21);
        e.Bola(h,{2.31,1.41,1.29},0xA47571,FRotator::ZeroRotator,24);
        e.Tubo({h,p},.274,Epitelio);
        e.Bola(p,{1.26,1.04,.87},0xAA7191,FRotator::ZeroRotator,18);
        Trazador(e,{h+V(0.,1.52,-.61),{-4.08,.59,1.72},p+V(0.,1.19,.23)},e.T*.37,.142,Cielo);
        const Linea tsh={p+V(1.,.91,0.),{-1.61,.88,.08},{.11,.99,-.69},gl+V(-1.1,2.51,.32)};
        Canal(e,tsh,.041,0x67546D);
        Trazador(e,tsh,e.T*.25,.188,Lila,6);
        if(e.Frase>=4)
        {
            const Linea vuelta={gl+V(.57,2.31,1.03),{5.28,1.77,3.85},{1.36,.3,4.69},h+V(1.61,1.02,.37)};
            Canal(e,vuelta,.056,Verde);
            Trazador(e,vuelta,e.T*.21,.156,Menta,8);
            e.Tubo({{-2.48,.83,3.16},{-2.68,.78,4.41}},.086,Menta,8);
        }
        e.Rotulo(h,TEXT("Hipotálamo"),-1,4.5,Marfil);
        e.Rotulo(p,TEXT("Hipófisis"),-1,-.57,Lila);
        e.Rotulo(gl,TEXT("Tiroides · TC"),1,-2.66,Ambar);
        if(e.Frase>=4)e.Rotulo({2.51,.47,4.72},TEXT("Retroalimentación"),1,5.16,Menta);
    }
    e.Dato(TEXT("Malla"),TEXT("TC · s0667"));
    e.Dato(TEXT("Volumen TC"),TEXT("24,1 mL"),Ambar);
    e.Dato(TEXT("Actividad"),Pct(e.Flujo.Tiroidea),Menta);
}
void Foliculo(Escena& e,bool lesion)
{
    const double falta=lesion?Acota((1.-e.Flujo.Tiroidea)/.4):0.;
    const V c(-1.66,0.,-.01);
    e.Bola(c-V(0.,1.44,0.),{4.67,1.62,4.59},0x84544A,FRotator::ZeroRotator,30);
    e.Bola(c-V(0.,.55,0.),{3.67,1.28,3.69},0xCC9858,FRotator::ZeroRotator,29);
    for(int32 i=0;i<24;++i)
    {
        const double a=DosPi*i/24.;
        const bool dana=lesion && (i%4==2||i%5==1);
        const double r=dana?1.-.33*falta:1.;
        TejidoBlando(e,c+V(4.21*Coseno(a),.22,4.21*Onda(a)),{.627*r,.73*r,.668*r},dana?0x935873:Epitelio);
        if(dana)
        {
            for(int32 j=0;j<3;++j)
            {
                const double t=a+.096*j;
                const double rr=4.57+(.27+.26*Onda(e.T+i))*falta;
                const V p=c+V(rr*Coseno(t),.99,rr*Onda(t));
                Bola(e,p,.249,Lila); Bola(e,p+V(0.,.178,0.),.157,Berenjena);
            }
        }
    }
    for(int32 j=0;j<4;++j)
    {
        Linea proteina;
        for(int32 i=0;i<22;++i)
        {
            const double a=i/21.;
            V p=c+V(-2.28+4.56*a,1.03+.144*Onda(i),-1.91+1.25*j+.263*Onda(16.*a+j+.33*e.T));
            proteina.Add(p);
            if(i%4==2)Bola(e,p,.13,Marfil);
            if(i%4==2 && e.Frase>=3 && !lesion)Bola(e,p+V(.03,.04,.19),.097,Cielo);
        }
        e.Tubo(proteina,.068,0x8C654A,7);
    }
    const Linea vaso={{6.99,.0,-5.22},{5.81,.0,-2.64},{5.63,.0,.19},{5.94,.0,2.71},{6.84,.0,5.22}};
    Canal(e,vaso,.71,Vaso,36,14);
    for(int32 j=0;j<7;++j)
    {
        const double a=Frac(e.T*.183+j/7.);
        e.Hematie(Bezier(vaso,a)+V(0.,.63,0.),.38,e.Flujo.SaO2,FRotator(23.,0.,68.));
    }
    if(e.Frase>=2 && !lesion)
    {
        const Linea yodo={{5.61,1.07,.02},{3.86,1.07,.08},{2.63,1.07,.18},{1.44,1.09,.18},{.15,1.24,.49}};
        Trazador(e,yodo,.29*e.T,.139,Cielo,6);
        e.Rotulo({3.46,.99,.18},TEXT("Yoduro"),1,.5,Cielo);
    }
    if(e.Frase>=5||lesion)
    {
        const Linea sale={{1.17,1.09,-1.87},{2.74,1.12,-2.15},{4.39,1.03,-2.18},{5.92,1.07,-2.25}};
        Trazador(e,sale,.31*e.T,.16,Menta,6-FMath::RoundToInt(4.*falta));
    }
    e.Rotulo({-4.63,.61,2.92},lesion?TEXT("Inflamación"):TEXT("Célula folicular"),-1,4.59,lesion?Lila:Rosa);
    e.Rotulo({-3.29,.91,-1.43},TEXT("Coloide"),-1,-2.63,Ambar);
    e.Rotulo({6.11,.69,3.61},TEXT("Capilar"),1,4.13,Rosa);
    if(lesion)
    {
        e.Dato(TEXT("Actividad"),Pct(e.Flujo.Tiroidea),Ambar);
        e.Dato(TEXT("Tirotropina"),TEXT("Alta · ejemplo"),Lila);
        e.Dato(TEXT("T4 libre"),TEXT("Baja · ejemplo"),Cielo);
    }
    else
    {
        e.Dato(TEXT("Yoduro"),TEXT("Entrada"),Cielo);
        e.Dato(TEXT("T4 y T3"),TEXT("Salida"),Menta);
    }
}
void Radioyodo(Escena& e)
{
    // Sin inferir actividad funcional de los vóxeles tomográficos.
    e.Tomografia(TEXT("thyroid_gland"),{-4.74,0.,.31},7.14,0xC47458);
    const double q=Paso(e,1.,3.58);
    const Linea viaje={{-8.71,1.08,-4.38},{-6.22,1.25,-3.88},{-4.71,2.09,-2.93},{-3.42,2.31,-1.27}};
    Canal(e,viaje,.19,0x995863,20);
    Trazador(e,viaje,e.T*.13,.153,Menta,8);
    if(e.Frase<=4)
    {
        e.Caja({4.64,-.31,.11},{3.88,.24,4.43},0x102A3F);
        for(int32 i=0;i<186;++i)
        {
            const double s=i%2?1.:-1.,a=i*2.3999632297,k=FMath::Sqrt(Frac(.6180339*i));
            const double x=s*(1.42+.46*k*Onda(a))+1.03*k*Coseno(a),z=2.94*k*Onda(a)+.21;
            const double r=.046+.082*q*(.8+.2*Onda(i+e.T));
            if(Frac(.835*i)<=q) Bola(e,{4.71+x,.026,z},r,i%4?Cielo:Menta,6);
            if(i<36 && Frac(.835*i)<=q)Bola(e,{-4.74+.96*x,2.38,z*.86},.083,Menta,6);
        }
        e.Rotulo({4.69,.26,1.42},TEXT("Mapa ilustrativo"),1,4.76,Cielo);
        e.Dato(TEXT("Marca"),TEXT("Radioyodo"),Menta);
    }
    else
    {
        // Dos ecos ilustrativos. La amplitud y los tiempos no proceden de un paciente.
        const V sonda(.96,.56,.37);
        e.Caja(sonda,{.57,.78,1.35},Acero);
        e.Caja(sonda-V(.43,0.,0.),{.24,.82,1.56},Marfil);
        for(int32 j=-2;j<=2;++j)
        {
            const V fin(-2.64,2.51,j*.74);
            Trazador(e,{sonda+V(-.57,.26,j*.21),fin},e.T*.87,.091,Cielo,4);
            Trazador(e,{fin,sonda+V(-.57,.33,j*.21)},e.T*.88,.069,Ambar,3);
        }
        Linea ecos;
        for(int32 i=0;i<=110;++i)
        {
            const double a=i/110.;
            const double y=FMath::Exp(-620.*FMath::Square(a-.23))+.56*FMath::Exp(-630.*FMath::Square(a-.67));
            ecos.Add({2.26+6.14*a,.41,1.87*Onda(147.*a)*y});
        }
        e.Tubo(ecos,.043,Ambar,6);
        e.Rotulo({3.49,.37,.94},TEXT("Ecos · esquema"),1,3.64,Ambar);
        e.Dato(TEXT("Medición"),TEXT("Ultrasonido"),Cielo);
    }
    e.Rotulo({-6.34,.36,1.87},TEXT("Anatomía por TC"),-1,4.77,Rosa);
    e.Dato(TEXT("Función"),TEXT("Simulada"),Ambar);
}



// Linfáticos. El primer modelo relaciona entrada intersticial, válvulas y salida.
// En el segundo se alternan partes del ganglio de referencia de la biblioteca HRA.
void Drenaje(Escena& e)
{
    const double t=e.T*.34;
    const Linea cap={{-8.16,.08,4.13},{-3.44,.16,4.48},{1.62,.16,4.03},{8.21,.18,4.37}};
    Canal(e,cap,.53,Vaso,30,12);
    for(int32 i=0;i<11;++i)
    {
        const double a=Frac(e.T*.14+i/11.);
        e.Hematie(Bezier(cap,a)+V(0.,.51,.0),.334,e.Flujo.SvO2,FRotator(16.,0.,61.));
    }
    for(int32 i=0;i<8;++i)
    {
        const double x=-7.29+2.1*i,z=1.11+.34*Onda(i*3.3);
        TejidoBlando(e,{x,-.76,z},{1.145,1.39,1.29},i%2?Epitelio:Tejido);
    }
    for(int32 i=0;i<7;++i)
    {
        const double x=-6.24+2.08*i;
        Trazador(e,{{x+.36,.72,3.98},{x,1.01,2.14},{x-.16,1.12,.31},{x+.33,.91,-2.46}},t*.5+.147*i,.114,i%3?Cielo:Ambar,3);
    }
    for(int32 i=0;i<4;++i)
    {
        const double x=-7.89+4.03*i,p=Frac(t-.22*i);
        const double h=.76+.36*(.5+.5*Coseno(DosPi*p))*Paso(e,1.45,3.);
        const Linea up={{x,.15,-2.16},{x+1.81,.15,-2.86+h},{x+4.,.15,-2.15}};
        const Linea down={{x,.15,-3.66},{x+1.81,.15,-2.89-h},{x+4.,.15,-3.71}};
        e.Bola({x+1.93,-.54,-2.9},{2.34,.76,h+.08},0x26515A,FRotator::ZeroRotator,14);
        Canal(e,up,.143,Verde,17);Canal(e,down,.143,Verde,17);
        if(i>0)
        {
            const double q=.65*S((p-.12)/.24)*(1.-S((p-.69)/.22));
            for(int32 lado:{-1,1})
            {
                Canal(e,{{x-.24,.41,-2.92+.72*lado},{x+.07,.44,-2.92+.57*lado},{x+.69,.45,-2.92+(.086+q)*lado}},.091,Menta,12);
            }
        }
    }
    e.Bola({-7.92,.0,-2.94},{.27,.31,.87},Verde,FRotator::ZeroRotator,11);
    const Linea viaje={{-7.59,.69,-2.93},{-2.76,.68,-2.86},{3.71,.69,-2.97},{8.42,.68,-2.89}};
    Trazador(e,viaje,e.T*.113*e.Flujo.Linfa,.177,Cielo,14);
    Trazador(e,viaje,e.T*.113*e.Flujo.Linfa+.051,.101,Ambar,6);
    e.Rotulo({-5.14,.5,4.33},TEXT("Capilar sanguíneo"),-1,5.21,Rosa);
    e.Rotulo({-3.24,.63,.96},TEXT("Tejido"),-1,.62,Marfil);
    e.Rotulo({4.16,.53,-2.78},TEXT("Válvula"),1,-1.81,Menta);
    e.Rotulo({-4.18,.21,-3.38},TEXT("Colector linfático"),-1,-4.41,Menta);
    e.Dato(TEXT("Drenaje relativo"),Pct(e.Flujo.Linfa),Menta);
    e.Dato(TEXT("Símbolos"),TEXT("Agua y proteínas"),Cielo);
}
void Ganglio(Escena& e)
{
    const FHraVisceral& hra=Hra();
    if(!hra.valida){e.Dato(TEXT("HRA"),TEXT("Falta visceras.astra"),Rosa);return;}
    const double abre=Paso(e,.49,1.65)-Paso(e,5.04,5.92);
    const FQuat rot=FRotator(-13.+12.*Onda(e.U*DosPi),-17.+34.*e.U,-7.+12.*Onda(e.U*DosPi)).Quaternion();
    const double l=.87;
    auto Sitio=[&](V p){return rot.RotateVector(p*l);};
    hra.Parte(e,5,Menta,l,rot);
    hra.Parte(e,6,0x957C7D,l,rot,V::ZeroVector,Mezcla(8.,-1.56,abre));
    hra.Parte(e,7,0xE5AC70,l,rot);
    hra.Parte(e,8,0x81BCE0,l,rot);
    hra.Parte(e,9,0xA26483,l,rot);
    hra.Parte(e,10,0x776689,l,rot,V::ZeroVector,Mezcla(8.,-.45,abre));
    if(e.Frase>=3&&e.Frase<=4) hra.Parte(e,11,0xC95058,l,rot);
    e.Rotulo(Sitio({-3.65,1.21,-4.39}),TEXT("Vasos de entrada"),-1,-4.91,Menta);
    e.Rotulo(Sitio({1.26,2.15,4.17}),TEXT("Vía de salida"),1,5.04,Cielo);
    if(abre>.41)
    {
        e.Rotulo(Sitio({-5.27,3.36,.17}),TEXT("Folículos"),-1,3.91,Ambar);
        e.Rotulo(Sitio({2.11,.43,-.81}),TEXT("Médula"),1,-2.86,Lila);
    }
    e.Dato(TEXT("Microscopía"),TEXT("Ce3D"));
    e.Dato(TEXT("Especie fuente"),TEXT("Ratón"),Ambar);
    e.Dato(TEXT("Modelo"),TEXT("HuBMAP"));
}
void Eritrocito(Escena& e,V centro,double paso,uint32 color)
{
    // Alargamiento ilustrativo en la hendidura. El producto de las tres escalas vale uno.
    const double rx=1.+1.19*paso,rz=1.-.59*paso,ry=1./(rx*rz);
    Linea vertices;TArray<int32> caras;
    constexpr int32 N=24,H=14;
    for(int32 j=0;j<=H;++j)
    {
        const double a=DosPi*(.5*j/H-.25);
        const double r=Coseno(a),s=Onda(a),u=r*r;
        const double h=.67*s*(.207+2.*u-1.123*u*u);
        for(int32 i=0;i<N;++i)
        {
            const double b=DosPi*i/N;
            vertices.Add(centro+V(rx*r*Coseno(b),ry*h,rz*r*Onda(b)));
            if(j>0)
            {
                const int32 m=(j-1)*N+i,n=(j-1)*N+(i+1)%N;
                caras.Append({m,n+N,n,m,m+N,n+N});
            }
        }
    }
    e.Malla(vertices,caras,color);
}
void Bazo(Escena& e)
{
    if(e.Frase<2)
    {
        const double z=Paso(e,.43,1.95),s=.052+.062*z;
        const V est(34.5,16.5,18.75),bazo(101.25,-35.25,49.5),foco=est+(bazo-est)*(.38+.62*z);
        if(e.Frase==0)e.Tomografia(TEXT("stomach"),(est-foco)*s,160.5*s,0xBC7F70);
        e.Tomografia(TEXT("spleen"),(bazo-foco)*s,84.*s,0x9B4151);
        e.Rotulo((bazo-foco)*s,TEXT("Bazo · TC"),1,3.91,Rosa);
        if(e.Frase==0)e.Rotulo((est-foco)*s,TEXT("Estómago"),-1,-2.73,Marfil);
        e.Dato(TEXT("Bazo · TC"),TEXT("151,7 mL"));
        e.Dato(TEXT("Caso"),TEXT("s0667"));
        return;
    }
    if(e.Frase<=3)
    {
        for(int32 i=0;i<3;++i)for(int32 j:{-1,1})
        {
            const V centro(-.85+i*.86,-.77,j*3.13);
            TejidoBlando(e,centro,{.78,1.21,2.65},i%2?Epitelio:Tejido,.23);
        }
        const double u=Frac(.139*e.T),x=Mezcla(-7.89,7.9,u),estrecha=S(1.-FMath::Abs(x)/3.97);
        Eritrocito(e,{x,1.26,0.},estrecha,0xCB3745);
        Eritrocito(e,{-3.75+.31*Onda(1.6*e.T),.76,-2.87},0.,0xA22435);
        e.Bola({-5.86,.1,-3.89},{1.57,.84,1.43},0x6B5785,FRotator::ZeroRotator,17);
        for(int32 i=0;i<6;++i)
        {
            const double a=i*.89;
            const V p(-5.69+1.04*Coseno(a),.52,-3.76+1.09*Onda(a));
            Canal(e,{p,p+V(.94,.26,.81*Onda(i)),p+V(1.39,.62,.47+.61*Onda(i+.16*e.T))},.155,Lila,10);
        }
        e.Rotulo({.0,.03,.51},TEXT("Hendidura"),1,3.71,Marfil);
        e.Rotulo({x,1.21,.22},TEXT("Eritrocito flexible"),1,-1.47,Rosa);
        e.Rotulo({-5.88,.48,-3.9},TEXT("Macrófago"),-1,-4.56,Lila);
        e.Dato(TEXT("Pulpa roja"),TEXT("Esquema"));
        return;
    }
    if(e.Frase==4)
    {
        e.Tubo({{-6.19,-.02,-3.71},{5.61,-.24,3.52}},.55,Vino,13);
        for(int32 i=0;i<86;++i)
        {
            const double a=2.4*i,r=FMath::Sqrt(Frac(.618*i));
            const V pos(4.62*r*Coseno(a),.37+.63*Coseno(i),3.71*r*Onda(a));
            Bola(e,pos,.49,i%3?Lila:Menta,9);
            Bola(e,pos+V(0.,.35,.04),.27,Berenjena,8);
        }
        e.Rotulo({2.14,1.,.92},TEXT("Linfocitos"),1,3.66,Lila);
        e.Rotulo({-5.14,.0,-2.95},TEXT("Arteriola"),-1,-3.72,Rosa);
        e.Dato(TEXT("Pulpa blanca"),TEXT("Esquema"));
        return;
    }
    // Frotis docente. Los cuerpos indicados son inclusiones, no núcleos completos del eritrocito.
    e.Bola({0.,-1.23,0.},{6.41,.43,6.09},0xD2BBAA,FRotator::ZeroRotator,48);
    Aro(e,{0.,-.71,.0},6.39,6.11,.145,Acero,64);
    for(int32 j=-2;j<=2;++j)for(int32 i=-2;i<=2;++i)
    {
        const V p(i*2.23+.22*Onda(j),.01,j*2.18+.11*Onda(i));
        if(p.Size()>5.53)continue;
        Eritrocito(e,p,.0,0xC96872);
        if((i==1&&j==0)||(i==-1&&j==1))Bola(e,p+V(.49,.54,.31),.177,0x533367);
    }
    e.Rotulo({2.72,.54,.41},TEXT("Resto nuclear"),1,3.24,Lila);
    e.Dato(TEXT("Frotis"),TEXT("Recreación"));
    e.Dato(TEXT("Hallazgo"),TEXT("Howell-Jolly"),Lila);
}
void Linfedema(Escena& e)
{
    const double dren=Acota(e.Flujo.Linfa),carga=1.-dren;
    const double gamma=Paso(e,2.71,3.51);
    for(int32 j:{-1,1})
    {
        const double x=4.23*j,flujo=j<0?1.:dren,h=j<0?0.:carga;
        const V superior(x,.01,3.79);
        if(gamma<.98)
        {
            const double r=1.84+.88*h;
            e.Bola({x,-1.41,-.39},{r,1.03,5.02},j<0?0xAB6C67:0xA47174,FRotator::ZeroRotator,23);
            for(int32 i=0;i<22;++i)
            {
                const double u=Frac(i*.618),k=.5+Coseno(2.41*i);
                const V p(x+r*.51*k,-.11,Mezcla(-3.62,2.72,u));
                Bola(e,p,.072+.187*h,i%3?Cielo:Ambar);
            }
        }
        const Linea colector={{x,.33,-4.68},{x-.34,.33,-2.74},{x+.32,.33,-1.16},{x-.13,.33,.18},{x+.26,.33,1.71},superior};
        if(gamma<.98)Canal(e,colector,.154,Verde,37);
        if(gamma>.01)
        {
            e.Caja({x,-1.09,0.},{3.07,.12,5.32},0x10273C);
            Canal(e,colector,.051,0x395D7B);
        }
        e.Bola(superior,{.68,.54,.81},flujo>.8?Menta:0x597A82,FRotator(24.,0.,0.),16);
        const double tiempo=Frac(e.T*.134);
        for(int32 i=0;i<18;++i)
        {
            const double u=Frac(tiempo+i/18.)*(.27+.73*flujo);
            const V p=Bezier(colector,u)+V(.079*Onda(i),.32,0.);
            Bola(e,p,.119,j<0?Menta:Ambar,7);
        }
        e.Rotulo(superior,j<0?TEXT("Referencia"):TEXT("Drenaje reducido"),j,4.69,j<0?Menta:Ambar);
    }
    e.Dato(TEXT("Drenaje"),Pct(dren),Menta);
    e.Dato(TEXT("Procesos"),gamma>.59?TEXT("Trazador"):TEXT("Edema"),Cielo);
    e.Dato(TEXT("Comparación"),TEXT("Ilustrativa"));
}



// Referencias anatómicas de órganos internos. La escala vertical del diagrama hormonal es
// conceptual. Los pulsos no representan intervalos clínicos ni instrucciones de tratamiento.
void EjeGonadal(Escena& e,bool masculino,bool insuficiente)
{
    const bool baja=insuficiente;
    const double respuesta=masculino?Acota(e.Flujo.Gonadal):(baja?.38+.11*Onda(.8*e.T):1.);
    const V centro(-5.12,-.08,3.94),hipofisis(-5.11,0.,.83),gonada(.32,0.,-2.86);
    e.Bola(centro,{2.33,1.02,1.18},0xB07873,FRotator::ZeroRotator,20);
    e.Tubo({centro,hipofisis},.254,Epitelio,8);
    e.Bola(hipofisis,{1.41,1.05,.84},0x9A648E,FRotator::ZeroRotator,20);
    const Linea mando={centro+V(0.,1.21,-.67),{-5.02,.61,2.56},hipofisis+V(0.,1.18,.49)};
    const double pulso=Frac(.281*e.T);
    if(pulso<.58)Trazador(e,mando,pulso/.58,.156,Ambar,1);
    e.Bola(gonada,{2.74,1.03,1.96},masculino?0xCF8973:0xC8737C,FRotator(6.,0.,0.),21);
    for(int32 i=0;i<7;++i)
    {
        const double a=DosPi*i/7.;
        const V x=gonada+V(1.61*Coseno(a),1.01,1.06*Onda(a));
        if(masculino)
        {
            Aro(e,x,.51,.446,.093,Marfil,16);
            Bola(e,x+V(.32,.19,.11),.17,Lila);
        }
        else
        {
            Bola(e,x,.174+.243*respuesta,Lila);
            Bola(e,x+V(.04,.17,.03),.137,Marfil);
        }
    }
    const Linea lh={hipofisis+V(.82,.8,-.31),{-3.48,.84,-.23},{-2.19,.91,-1.18},gonada+V(-.64,1.17,.62)};
    const Linea fsh={hipofisis+V(.89,.93,.07),{-2.64,.38,.16},{.47,.55,-.71},gonada+V(.59,1.24,.81)};
    Canal(e,lh,.072,0x85608B); Canal(e,fsh,.074,0x536F93);
    Trazador(e,lh,e.T*.27,.145,Lila,masculino&&baja?7:4);
    Trazador(e,fsh,e.T*.28,.14,Cielo,baja?7:4);
    const Linea retorno={gonada+V(1.66,.84,.29),{3.44,.33,-.39},{3.15,.32,2.69},{.29,.22,4.17},centro+V(2.09,.68,.11)};
    Canal(e,retorno,.07,Verde);
    Trazador(e,retorno,e.T*.134,.145,Menta,1+FMath::RoundToInt(8.*respuesta));
    if(baja)
    {
        // Esquema de cambio estructural de pérdida ósea, sin asignar un valor de densidad a la malla.
        const double pierde=Paso(e,1.72,3.62);
        e.Caja({6.95,-.51,-.21},{1.82,.27,3.91},0x634E47);
        for(int32 i=0;i<8;++i)
        {
            const double z=-3.89+i*.94;
            e.Tubo({{5.28,.12,z},{6.41,.12,z+.49},{8.59,.12,z+.11}},.172-.063*pierde,0xE3BC8B,7);
            for(int32 j=0;j<3;++j)
            {
                const double x=5.44+j*1.23;
                if((i+j)%3==0 && pierde>.58)continue;
                e.Tubo({{x,.04,z+.11},{x+.47,.04,z+.96}},.139-.068*pierde,0xC69471,7);
            }
        }
        e.Rotulo({6.84,.31,2.65},TEXT("Tejido óseo"),1,4.84,Marfil);
    }
    else
    {
        e.Rotulo({2.77,.37,3.01},TEXT("Realimentación"),1,4.61,Menta);
    }
    e.Rotulo(centro,TEXT("Hipotálamo"),-1,4.71,Marfil);
    e.Rotulo(hipofisis,TEXT("Hipófisis"),-1,-.28,Lila);
    e.Rotulo(gonada,masculino?TEXT("Testículo"):TEXT("Ovario"),1,-4.77,Rosa);
    if(masculino)e.Dato(TEXT("Respuesta"),Pct(respuesta),Menta);
    e.Dato(masculino?TEXT("LH"):TEXT("FSH"),baja?TEXT("Alta · ejemplo"):TEXT("Estímulo"),Cielo);
    e.Dato(masculino?TEXT("Testosterona"):TEXT("Estrógenos"),baja?masculino?TEXT("Baja · ejemplo"):TEXT("Bajos · ejemplo"):TEXT("Retorno"),Menta);
}
void Testiculo(Escena& e)
{
    if(e.Frase>2){EjeGonadal(e,true,false);return;}
    const double apertura=Paso(e,.31,1.47);
    // Únicamente anatomía interna, con ambas gónadas, epidídimos, deferentes y glándulas.
    e.Anatomia({2162,2163,2164,2165,2166,2167,2168,2169,2170},
               {Mezcla(1.6,0.,apertura),Mezcla(5.14,.93,apertura),Mezcla(-7.46,-.38,apertura)},
               Mezcla(20.,68.,apertura),Mezcla(-63.,-110.,apertura),-6.);
    e.Rotulo({1.74,5.17,-7.55},TEXT("Testículo"),1,-3.71,Rosa);
    e.Rotulo({2.09,4.96,-6.31},TEXT("Epidídimo"),1,1.16,Ambar);
    if(apertura>.39)
    {
        e.Rotulo({-2.27,4.55,-.04},TEXT("Conducto deferente"),-1,3.32,Cielo);
        e.Rotulo({-.11,-1.77,.24},TEXT("Próstata"),-1,-.97,Marfil);
    }
    e.Dato(TEXT("Vista"),TEXT("Anatomía interna"));
}
void Ovario(Escena& e)
{
    const auto& atlas=Hra();
    if(!atlas.valida){e.Dato(TEXT("HRA"),TEXT("Falta visceras.astra"),Rosa);return;}
    const double separa=Paso(e,.83,1.9)-Paso(e,5.29,5.97);
    const double s=.137-.045*separa;
    const FQuat giro=FRotator(0.,-13.+25.*e.U,-8.).Quaternion();
    const V centro(-3.13*separa,0.,.02);
    auto Pos=[&](V p){return giro.RotateVector(p*s)+centro;};
    atlas.Parte(e,0,0xBE655F,s,giro,centro);
    atlas.Parte(e,1,0xE4BE84,s,giro,centro);
    atlas.Parte(e,2,0xE4BE84,s,giro,centro);
    atlas.Parte(e,3,0xC17B78,s,giro,centro);
    atlas.Parte(e,4,0xC17B78,s,giro,centro);
    e.Rotulo(Pos({-.4,8.91,-5.17}),TEXT("Útero"),-1,-3.11,Rosa);
    e.Rotulo(Pos({-52.3,9.1,29.6}),TEXT("Trompa uterina"),-1,4.77,Marfil);
    if(separa<.21)
    {
        e.Rotulo(Pos({57.66,10.61,17.26}),TEXT("Ovario izquierdo"),1,2.13,Ambar);
    }
    else
    {
        // Acercamiento independiente. La malla del atlas no se deforma con el ciclo.
        const V c(6.19,0.,.21);
        const double fase=e.Frase+e.Fase;
        const double madurez=Paso(e,1.02,2.82),sale=Paso(e,3.,3.85),luteo=Paso(e,3.69,4.46);
        const double involuciona=Paso(e,4.89,5.61);
        e.Bola(c,{2.85,1.07,3.89},0x905164,FRotator(-19.,0.,0.),26);
        for(int32 i=0;i<7;++i)
        {
            const double a=DosPi*i/7.;
            const V p=c+V(1.84*Coseno(a),1.,2.63*Onda(a));
            const double r=(.48-.21*madurez)*separa;
            Bola(e,p,r,Lila);
            Bola(e,p+V(.07,.25,.02),r*.41,Marfil);
        }
        const V f=c+V(-.11,1.21,.26);
        const double radio=(.51+.99*madurez-.39*sale-.71*involuciona)*separa;
        Bola(e,f,radio,luteo>.51?0xC18836:0x4B7684,22);
        Aro(e,f+V(0.,.41,0.),radio,radio,.093,luteo>.51?Ambar:Lila);
        const V ovo=f+V(-.14+1.56*sale,radio+.15,3.67*sale);
        Bola(e,ovo,.256*separa,Marfil);
        e.Rotulo(f,luteo>.51?TEXT("Cuerpo lúteo"):TEXT("Folículo"),1,-2.81,luteo>.51?Ambar:Lila);
        if(fase>=3. && fase<4.74)e.Rotulo(ovo,TEXT("Ovocito"),1,4.85,Marfil);
    }
    e.Dato(TEXT("Fuente"),TEXT("Visible Human"));
    e.Dato(TEXT("Ciclo"),TEXT("Esquema"),Ambar);
}
void Pulsos(Escena& e)
{
    for(int32 k=0;k<2;++k)
    {
        const double z=2.99-5.78*k;
        const V hipofisis(-5.48,.12,z);
        const double t=Frac(.073*e.T);
        const double fase=Frac(t*6.);
        const double llega=k?1.:FMath::Exp(-51.*FMath::Square(fase-.24));
        const double salida=k?FMath::Exp(-3.1*t):FMath::Exp(-32.*FMath::Square(fase-.44));
        e.Bola(hipofisis,{1.39,1.32,.91+.23*llega},0xA36A8F,FRotator::ZeroRotator,19);
        const Linea entrada={{-8.59,.11,z+.75},{-7.09,.46,z+.73},{-6.21,.82,z+.31}};
        Trazador(e,entrada,e.T*.55,.075+.09*llega,Ambar,5);
        const Linea destino={hipofisis+V(.55,1.16,-.24),{-3.71,.48,z-.78},{-2.62,.44,z-.75}};
        Trazador(e,destino,e.T*.53,.052+.126*salida,Menta,5);
        e.Caja({3.02,-.56,z},{5.52,.17,2.22},0x192F49);
        Linea a,b;
        for(int32 j=0;j<=150;++j)
        {
            const double u=j/150.,x=-2.23+10.53*u;
            const double in=k?1.:FMath::Exp(-51.*FMath::Square(Frac(u*6.)-.24));
            const double out=k?FMath::Exp(-3.1*u):FMath::Exp(-32.*FMath::Square(Frac(u*6.)-.44));
            a.Add({x,.13,z+.36+1.24*in});b.Add({x,.13,z-1.68+1.26*out});
        }
        e.Tubo(a,.041,Ambar,6);e.Tubo(b,.047,Menta,6);
        Bola(e,Bezier(a,t),.134,Ambar);Bola(e,Bezier(b,t),.134,Menta);
        e.Rotulo(hipofisis,k?TEXT("Señal continua"):TEXT("Pulsos"),-1,k?-4.2:4.74,Ambar);
        e.Rotulo(b.Last(),k?TEXT("Respuesta menor"):TEXT("Respuesta sostenida"),1,k?-4.46:2.67,Menta);
    }
    e.Dato(TEXT("Estudio"),TEXT("Macacos · 1978"));
    e.Dato(TEXT("Entrada"),TEXT("GnRH"),Ambar);
    e.Dato(TEXT("Respuesta"),TEXT("LH y FSH"),Menta);
}
}
void AstraVisceras(FAstraEscena& E)
{
    using namespace AstraOrganosViscerales;
    if(E.Id==TEXT("v_digestivo_ruta"))Digestion(E);
    else if(E.Id==TEXT("v_digestivo_absorcion"))Absorcion(E);
    else if(E.Id==TEXT("v_digestivo_pancreas"))Islote(E);
    else if(E.Id==TEXT("v_digestivo_diabetes"))Diabetes(E);
    else if(E.Id==TEXT("v_digestivo_pinza"))Pinza(E);
    else if(E.Id==TEXT("v_endocrino_tiroides"))Cuello(E);
    else if(E.Id==TEXT("v_endocrino_foliculo"))Foliculo(E,false);
    else if(E.Id==TEXT("v_endocrino_hipo"))Foliculo(E,true);
    else if(E.Id==TEXT("v_endocrino_yodo"))Radioyodo(E);
    else if(E.Id==TEXT("v_linfa_flujo"))Drenaje(E);
    else if(E.Id==TEXT("v_linfa_ganglio"))Ganglio(E);
    else if(E.Id==TEXT("v_linfa_bazo"))Bazo(E);
    else if(E.Id==TEXT("v_linfa_edema"))Linfedema(E);
    else if(E.Id==TEXT("v_reproductor_testiculo"))Testiculo(E);
    else if(E.Id==TEXT("v_reproductor_ovario"))Ovario(E);
    else if(E.Id==TEXT("v_reproductor_hipo"))EjeGonadal(E,true,true);
    else if(E.Id==TEXT("v_reproductor_insuf"))EjeGonadal(E,false,true);
    else if(E.Id==TEXT("v_reproductor_pulsos"))Pulsos(E);
}

