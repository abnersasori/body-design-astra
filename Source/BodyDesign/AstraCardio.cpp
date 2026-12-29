#include "AstraEscena.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// Anatomía del atlas, hemodinámica de Sangre::FCirc y demostraciones docentes.
// No se confunden los trazados procedentes de registros con los experimentos simulados.
// Las posiciones de las mallas del atlas se expresan en cm, con +X a la izquierda del sujeto.
namespace AstraCardioNativo
{
using V=FVector;
using Camino=TArray<FVector>;
using Ficha=FAstraEscena;
constexpr double Pi=3.14159265358979323846, Tau=2.*Pi;
constexpr uint32 Ox=0xFF7760, Des=0x79BDEA, Cal=0xFBC66A, Agua=0x76D7C5, Luz=0xFFF0C0,
                 Gris=0xB0BBCB, Oscuro=0x14314B, Musculo=0xA14148,
                 Borde=0xDC7970, Vena=0x496C9A, Ocre=0xCD8D50;
double Frac(double a){return a-FMath::FloorToDouble(a);}
double Sat(double a){return FMath::Clamp(a,0.,1.);}
double Suave(double a){a=Sat(a); return a*a*(3.-2.*a);}
double F(double a,double b,double t){return a+(b-a)*t;}
double Reloj(const Ficha& e){return static_cast<double>(e.Frase)+e.Fase;}
double Paso(const Ficha& e,double a,double b){return Suave((Reloj(e)-a)/(b-a));}
double Sin(double a){return FMath::Sin(a);}
double Cos(double a){return FMath::Cos(a);}
FString Mm(double p){return FString::Printf(TEXT("%.0f mmHg"),p);}
FString Ml(double v){return FString::Printf(TEXT("%.0f mL"),v);}
FString Minutos(double v){return FString::Printf(TEXT("%.0f mL/min"),v);}
FString Gasto(double v){return FString::Printf(TEXT("%.2f L/min"),v);}
FString Pct(double v){return FString::Printf(TEXT("%.0f %%"),100.*v);}
void Punto(Ficha& e,V p,double r,uint32 color,int32 n=9)
{
    e.Bola(p,V(r),color,FRotator::ZeroRotator,n);
}
void Rango(TArray<int32>& ids,int32 primero,int32 ultimo)
{
    for(int32 i=primero;i<=ultimo;++i) ids.Add(i);
}
TArray<int32> Corazon()
{
    return {374,375,376,377,378,1936,1937,1938,1943,1944,1945,1946,1947,
            1948,1949,1950,1951,1952,1953,2140,1258};
}
// Catmull-Rom con extremos replicados. El marcador sigue exactamente la misma curva que su guía.
V Pos(const Camino& p,double u)
{
    if(p.Num()<2) return p.Num()?p[0]:V::ZeroVector;
    const int32 m=p.Num()-1;
    const double x=Sat(u)*m;
    const int32 i=FMath::Min(FMath::FloorToInt(x),m-1);
    const double t=x-i;
    const V& a=p[FMath::Max(0,i-1)]; const V& b=p[i]; const V& c=p[i+1]; const V& d=p[FMath::Min(i+2,m)];
    return b+.5*t*((c-a)+t*((2.*a-5.*b+4.*c-d)+t*(3.*(b-c)+d-a)));
}
void Curva(Ficha& e,const Camino& p,double r,uint32 color,int32 n=24,int32 lados=9)
{
    Camino q; q.Reserve(n+1);
    for(int32 i=0;i<=n;++i) q.Add(Pos(p,double(i)/n));
    e.Tubo(q,r,color,lados);
}
void Guias(Ficha& e,const Camino& p,double tiempo,double r,uint32 color,int32 count=3)
{
    for(int32 j=0;j<count;++j)
    {
        const double u=Frac(tiempo+double(j)/count);
        const double fade=Suave(12.*FMath::Min(u,1.-u));
        if(fade<.02) continue;
        Punto(e,Pos(p,u),r*fade,color,10);
        if(u>.026) e.Tubo({Pos(p,u-.025),Pos(p,u)},r*.48*fade,color,7);
    }
}
void Anillo(Ficha& e,V p,V x,V z,double r,uint32 color,double a=0.,double b=Tau,int32 n=48)
{
    Camino q; q.Reserve(n+1);
    for(int32 i=0;i<=n;++i)
    {
        const double t=F(a,b,double(i)/n);
        q.Add(p+x*Cos(t)+z*Sin(t));
    }
    e.Tubo(q,r,color,9);
}
// Sección longitudinal abierta de un conducto, con pared curva y los dos bordes visibles.
void Canal(Ficha& e,const Camino& eje,double radio,uint32 interior,uint32 borde,int32 pasos=30)
{
    Camino q,arriba,abajo;
    TArray<int32> tri;
    constexpr int32 N=18;
    q.Reserve((N+1)*(pasos+1)); tri.Reserve(pasos*N*6);
    for(int32 i=0;i<=pasos;++i)
    {
        const double u=double(i)/pasos;
        const V p=Pos(eje,u),t=Pos(eje,u+.001)-Pos(eje,u-.001);
        const V z=V(-t.Z,0.,t.X).GetSafeNormal();
        arriba.Add(p+z*radio); abajo.Add(p-z*radio);
        for(int32 j=0;j<=N;++j)
        {
            const double a=Pi*j/N;
            q.Add(p+radio*(z*Cos(a)-V(0.,Sin(a),0.)));
            if(i>0 && j>0)
            {
                const int32 k=q.Num()-1;
                tri.Append({k-N-2,k-1,k,k-N-2,k,k-N-1});
            }
        }
    }
    e.Malla(q,tri,interior);
    e.Tubo(arriba,radio*.135,borde,9); e.Tubo(abajo,radio*.135,borde,9);
}
void Marca(Ficha& e,const Camino& p,double u,double radio,double sat,double roll=0.)
{
    const V tang=Pos(p,u+.001)-Pos(p,u-.001);
    e.Hematie(Pos(p,u),radio,sat,FRotator(0.,FMath::RadiansToDegrees(FMath::Atan2(tang.Y,tang.X)),65.+roll));
}

// Lectura única e inmutable. "king.astra" empieza por el ECG de 100 Hz, seguido de 13 superficies.
// Fuente de cada malla, atribución, licencia y volúmenes de control en el JSON al final del binario.
struct FEstudio
{
    struct FParte
    {
        Camino vertices;
        TArray<int32> caras;
    };
    int16 DII[1000]={};
    FParte partes[13];
    bool valido=false;
    FEstudio()
    {
        TArray<uint8> buffer;
        if(!FFileHelper::LoadFileToArray(buffer,*(FPaths::ProjectContentDir()/TEXT("Datos/Astra/king.astra")))) return;
        int32 off=0;
        auto Leer=[&](void* dst,int32 tam)
        {
            if(tam<0 || off>buffer.Num()-tam) return false;
            FMemory::Memcpy(dst,buffer.GetData()+off,tam);
            off+=tam;
            return true;
        };
        uint32 magic=0;
        if(!Leer(&magic,4) || magic!=0x32545248u || !Leer(DII,2000)) return;
        for(FParte& parte:partes)
        {
            int32 nv=0,nf=0;
            if(!Leer(&nv,4)||!Leer(&nf,4)||nv<3||nv>24000||nf<1||nf>40000) return;
            parte.vertices.Reserve(nv);
            for(int32 i=0;i<nv;++i)
            {
                float xyz[3];
                if(!Leer(xyz,12)) return;
                const V p(xyz[0],xyz[1],xyz[2]);
                if(p.ContainsNaN()||p.SizeSquared()>400.) return;
                parte.vertices.Add(p);
            }
            parte.caras.SetNumUninitialized(nf*3);
            if(!Leer(parte.caras.GetData(),nf*12)) return;
            for(int32 idx:parte.caras) if(idx<0||idx>=nv) return;
        }
        valido=true;
    }
};
const FEstudio& Datos()
{
    static const FEstudio Fuente;
    return Fuente;
}

void VenasPulmonares(Ficha& e)
{
    TArray<int32> ids={1952};
    Rango(ids,1549,1640);
    const double zoom=Paso(e,.7,4.1);
    e.Anatomia(ids,V(F(2.,1.2,zoom),-1.,46.),F(68.,36.,zoom),F(115.,89.,zoom),-7.);
    // Trazos extraídos de la conectividad de Fuente/vena.glb sobre la cara posterior.
    // Cada curva termina junto al ostio de una vena pulmonar. Es una guía externa, no una línea de corriente.
    const Camino circuitos[4]={
        {{-5.81,-4.03,48.23},{-5.24,-2.84,48.04},{-5.21,-1.51,48.11},{-4.77,-.30,48.35},{-4.16,.23,48.47},{-3.32,-.13,47.62},{-2.37,-.61,46.83},{-1.44,-.90,46.08}},
        {{-7.55,-3.72,43.80},{-6.54,-3.36,43.89},{-5.49,-3.14,43.95},{-4.44,-2.91,44.01},{-3.48,-2.44,44.10},{-2.52,-2.,44.08},{-2.,-2.19,44.12},{-.97,-1.97,44.01}},
        {{4.38,-1.21,51.93},{4.49,-.57,51.08},{4.55,-.25,50.63},{4.97,-.03,49.68},{5.17,-.09,48.87},{4.58,-.74,48.25},{3.78,-1.19,47.75},{3.6,-1.51,46.95}},
        {{7.84,-2.40,41.08},{7.32,-2.28,41.77},{6.8,-2.21,42.46},{6.3,-2.19,43.18},{5.71,-2.19,43.58},{4.97,-2.41,44.},{4.20,-2.61,44.34},{3.51,-2.64,44.72}}
    };
    for(const Camino& p:circuitos)
    {
        Camino superficial;
        for(const V& v:p)superficial.Add(v+V(0.,-.095,0.));
        Curva(e,superficial,.042,0xCB755C,32,6);
        Guias(e,superficial,e.T*.24,.161,Cal,2);
    }
    e.Rotulo({4.36,-1.43,47.25},TEXT("Venas izquierdas"),-1,4.,Ox);
    e.Rotulo({-2.58,-.65,46.85},TEXT("Venas derechas"),1,4.1,Ox);
    e.Rotulo({1.28,-2.57,45.22},TEXT("Aurícula izquierda"),-1,-3.1);
    e.Dato(TEXT("Orientación"),TEXT("Posterior"));
    e.Dato(TEXT("Saturación"),Pct(e.Flujo.SaO2),Ox);
    e.Dato(TEXT("Flujo"),TEXT("Guías ampliadas"),Cal);
}
void Pulso(Ficha& e)
{
    TArray<int32> ids=Corazon();
    ids.Remove(1258);
    const double s=Paso(e,.6,4.5);
    e.Anatomia(ids,V(F(.47,2.02,s),3.,F(45.7,45.19,s)),F(43.,44.8,s),F(-112.,-73.,s),-6.,1);
    // Posición del nodo leída del campo eléctrico de vivo.bin, en los ejes X,Z,Y del visor.
    const V sa(-1.69,1.56,49.34);
    const double fase=Frac(e.Flujo.Latido);
    Punto(e,sa,.24+.18*(1.-Suave(fase/.14)),Cal,16);
    e.Rotulo(sa,TEXT("Nodo sinusal"),-1,5.1,Cal);
    if(e.Frase>=2) e.Rotulo({.25,2.88,45.13},TEXT("Unión AV"),-1,.6,Cal);
    if(e.Frase>=4) e.Rotulo({3.78,4.28,41.7},TEXT("Ventrículos"),1,-3.5);
    e.Dato(TEXT("Frecuencia"),FString::Printf(TEXT("%.0f lat/min"),e.Flujo.Frecuencia),Cal);
    e.Dato(TEXT("Desde el inicio del latido"),FString::Printf(TEXT("%.0f ms"),60000.*fase/FMath::Max(1.,e.Flujo.Frecuencia)));
    e.Dato(TEXT("Color"),TEXT("Activación"),Cal);
}
void Celula(Ficha& e)
{
    const double ca=Sat((e.Flujo.Calcio-.12)/1.22),expande=F(1.,.78,ca);
    // Túbulo T y retículo. El depósito no se comunica directamente con el exterior.
    const Camino membrana={{-8.,0.,4.6},{-4.,0.,4.6},{-2.6,0.,4.5},{-2.2,0.,2.7},{-1.65,0.,1.4},{-.8,0.,1.46},{-.55,0.,4.25},{1.1,0.,4.6},{8.,0.,4.6}};
    Curva(e,membrana,.24,0xAD755C,76);
    for(int32 k=0;k<42;++k)
    {
        const double u=double(k)/42.;
        Punto(e,Pos(membrana,u)+V(0.,.18,0.),.16,0xE4AD7A,7);
    }
    const double act=Frac(e.Flujo.Latido);
    const double u=Frac(1.5*act+.23);
    if(e.Frase>0) Punto(e,Pos(membrana,u)+V(0.,.5,0.),.33,Luz,14);
    e.Bola({3.46,-.36,2.25},{3.18,.77,1.03},0x2C6887,FRotator::ZeroRotator,32);
    e.Bola({3.5,.27,2.25},{2.92,.31,.75},0x2F4963,FRotator::ZeroRotator,26);
    for(int32 k=0;k<15;++k)
    {
        const double t=Tau*k/15.;
        Punto(e,{3.45+2.48*Cos(t),.57,2.25+.44*Sin(t)},.119,Cal,8);
    }
    for(int32 i=0;i<3;++i)
    {
        const double x=1.25+1.7*i;
        e.Caja({x,.56,1.37},{.29,.17,.2},Agua);
    }
    e.Caja({-.55,.15,2.16},{.28,.28,.38},Agua);
    if(e.Frase>=1)
    {
        for(int32 i=0;i<3;++i)
        {
            const double t=Frac(e.T*.46+i/3.);
            const Camino canal={{-1.27,.7,5.2},{-1.4,.7,2.6},{-.66,.85,2.13},{.58,.93,1.48},{1.25,.94,1.19}};
            Punto(e,Pos(canal,t),.147,Cal);
        }
    }
    const double tiron=ca*Paso(e,2.7,3.5);
    if(e.Frase>=2)
    {
        for(int32 i=0;i<18;++i)
        {
            const double t=Frac(e.T*.34+i*.519);
            const double x=1.25+1.7*(i%3);
            const V A(x,.84,1.43),B((i%9-4)*1.47,.8,-1.96+.23*Cos(13.*t));
            const double q=F(Suave(t),1.-Suave(t),e.Frase>=5 && ca<.27?1.:0.);
            Punto(e,A*(1.-q)+B*q,.09+.09*ca,Cal,9);
        }
    }
    // Dos líneas Z se aproximan. Se conserva la longitud de los filamentos delgados y gruesos.
    for(int32 lado:{-1,1})
    {
        const double origen=lado*7.7*expande;
        e.Caja({origen,-.05,-3.34},{.16,.54,1.97},0xDF9988);
        for(int32 a:{-1,1})
        {
            for(int32 i=0;i<=19;++i)
            {
                const double x=origen-lado*i*.254;
                e.Bola({x,.135*Cos(i),-3.36+a*1.17+.09*Sin(i)},V(.197),i%5==2?Agua:0xE28574,FRotator::ZeroRotator,8);
            }
            for(int32 i=1;i<8;++i)
            {
                const double x=lado*(.58+i*.487);
                const V cabeza(x+lado*(.47-.67*tiron),.34,-3.36+a*(.68+tiron*.34));
                e.Tubo({{x,0.,-3.36},cabeza},.092,0x74B3D5,7);
                e.Bola(cabeza,{.19,.19,.145},Agua,FRotator::ZeroRotator,8);
            }
        }
    }
    e.Tubo({{-4.53,0.,-3.36},{4.53,0.,-3.36}},.27,0x5280AB,11);
    e.Rotulo({-.6,.31,2.19},TEXT("Canal de calcio"),-1,3.9,Cal);
    e.Rotulo({4.36,.51,2.63},TEXT("Retículo"),1,4.7,Des);
    e.Rotulo({-6.25*expande,0.,-2.2},TEXT("Actina"),-1,-3.1,Ox);
    e.Rotulo({3.,0.,-3.36},TEXT("Miosina"),1,-4.,Des);
    e.Dato(TEXT("Calcio modelo"),FString::Printf(TEXT("%.2f µM"),e.Flujo.Calcio),Cal);
    e.Dato(TEXT("Escala"),TEXT("Esquema"));
}



// Ventana longitudinal esquemática del lado izquierdo. Las valvas cambian de posición
// con los caudales del modelo, la pared con el volumen. Los hematíes son marcadores
// de dirección y no se utilizan para inferir tiempos de tránsito ni velocidades.
void Hoja(Ficha& e,V pie,V punta,double panza,double w,uint32 color)
{
    Camino vertices,borde; TArray<int32> tri;
    const V eje=punta-pie;
    const V normal=V(-eje.Z,0.,eje.X).GetSafeNormal();
    for(int32 k=0;k<=12;++k)
    {
        const double t=k/12.;
        for(int32 j=0;j<=8;++j)
        {
            const double a=j/4.-1.;
            const V p=pie+t*eje+V(0.,w*a,.13*a*a*t)+normal*(panza*4.*t*(1.-t)+.05*a*a);
            vertices.Add(p);
            if(j==8) borde.Add(p);
            if(k>0 && j>0)
            {
                const int32 b=vertices.Num()-1;
                tri.Append({b-10,b,b-9,b-10,b-1,b});
            }
        }
    }
    e.Malla(vertices,tri,color); e.Tubo(borde,.073,Luz,8);
}
void LadoIzquierdo(Ficha& e,bool focoMitral,bool estrecha)
{
    e.Anatomia({},V(0.,0.,.29),46.);
    const auto& f=e.Flujo;
    const double v=FMath::Clamp(f.Vvi,25.,230.);
    const double s=FMath::Clamp(FMath::Pow(v/125.,1./3.),.6,1.1);
    const double m=Suave(FMath::Max(0.,f.Qmi)/48.);
    const double a=Suave(FMath::Max(0.,f.Qao)/54.);
    const double k=estrecha?Sat(f.Estenosis):0.;
    const double salida=(1.-.72*k)*a;
    const V anilloM(2.65,0.,1.4),anilloA(-2.38,0.,1.4);
    // Pared y cavidad del ventrículo. La luz se estrecha desde la base hacia la punta.
    Camino u={{-3.62,0.,1.45},{-3.83*s,.04,.12},{-3.42*s,0.,-1.68*s},{-.46*s,0.,-4.51*s},
              {2.34*s,0.,-5.31*s},{4.36*s,0.,-4.07*s},{4.81*s,0.,-.66*s},{4.17,0.,1.4}};
    Camino cavidad; TArray<int32> tri;
    cavidad.Add({.65,-2.72,-1.5*s});
    for(int32 i=0;i<=56;++i)
    {
        cavidad.Add(Pos(u,i/56.));
        if(i>0) tri.Append({0,i+1,i});
    }
    tri.Append({0,1,57});
    e.Malla(cavidad,tri,0x7B2A3D);
    Curva(e,u,.62,Musculo,66,16);
    for(int32 j=0;j<2;++j)
    {
        Camino fibras;
        for(int32 i=0;i<=42;++i)
        {
            const V p=Pos(u,i/42.);
            fibras.Add(p+V(.14*(j*2.-1.),.61,.035*Sin(8.*i)));
        }
        e.Tubo(fibras,.057,j?0xBF5855:0xD3756A,6);
    }
    const Camino auricula={{1.17,0.,1.43},{.38,0.,3.39},{1.45,0.,5.32},{4.59,0.,5.65},{6.09,0.,3.67},{5.47,0.,2.3},{4.16,0.,1.43}};
    // Se usa el contorno común para no dejar una grieta artificial entre aurícula y anillo.
    Camino fondo={{3.13,-1.57,3.72}};
    TArray<int32> caras;
    for(int32 i=0;i<=45;++i)
    {
        fondo.Add(Pos(auricula,i/45.));
        if(i>0) caras.Append({0,i,i+1});
    }
    caras.Append({0,46,1});
    e.Malla(fondo,caras,0x873347);
    Curva(e,auricula,.26,Borde,45,12);
    for(int32 i=0;i<5;++i)
    {
        const double t=Tau*Frac(.12*e.T+i*.2);
        e.Hematie({3.16+1.79*Cos(t),-.21+.18*Sin(t*2.),3.56+1.2*Sin(t)},.21,f.SaO2,
            FRotator(6.*Cos(t),16.*Sin(t),62.+18.*Cos(t*2.)));
    }
    // Raíz aórtica y anillo fibroso mitral.
    Canal(e,{{-2.38,0.,1.39},{-2.57,0.,3.51},{-3.85,0.,5.15},{-6.74,0.,5.26}},1.22,0x973543,Borde);
    Curva(e,{{-1.19,.01,1.38},{-.75,0.,1.51},{.57,0.,1.43},{1.18,0.,1.38}},.253,Borde,14);
    Anillo(e,anilloM,{1.52,0.,0.},{0.,.81,0.},.078,Ocre,Pi,Tau);
    Anillo(e,anilloA,{1.23,0.,0.},{0.,.66,0.},.078,Ocre,Pi,Tau);
    for(int32 lado:{-1,1})
    {
        const V h=anilloM+V(lado*1.51,0.,0.);
        const V p=anilloM+V(lado*(.016+1.19*m),0.,-.46-1.15*m);
        Hoja(e,h,p,lado*.22,.43,0xEAB696);
        const V base(1.3+lado*2.24*s,.23,-2.46*s);
        e.Bola(base,{.37,.46,.84},0xC26B66,FRotator(11.*lado,0.,0.),13);
        for(int32 j=-1;j<=1;++j)
        {
            e.Tubo({base+V(0.,0.,.54),p+V(0.,.29*j,0.)},.024,0xDFBA9E,6);
        }
        const V aa=anilloA+V(lado*1.23,0.,0.);
        const V ap=anilloA+V(lado*(.012+.97*salida),0.,.31+.78*a);
        Hoja(e,aa,ap,-lado*.217,.45,k>.12?0xE3BC8B:0xE39C81);
        if(k>.04)
        {
            for(int32 i=0;i<6;++i)
            {
                const double t=.09+.12*i;
                Punto(e,aa+t*(ap-aa)+V(.05*Cos(i),.52,.12*Sin(i)),(.09+.14*k)*(.83+.19*Cos(i)),0xE2CA94);
            }
        }
    }
    const Camino entrada={{3.51,.68,4.85},{2.82,.64,3.1},{2.61,.47,1.4},{2.4,.66,-.6*s},{1.48,.66,-2.7*s}};
    const Camino eyeccion={{1.22,.55,-2.9*s},{-.83,.71,-1.07*s},{-2.38,.55,1.4},{-2.85,.68,3.97},{-6.53,.68,5.4}};
    for(int32 j=0;j<7;++j)
    {
        const double q=Frac(e.T*.44+j/7.);
        if(m>.12) Marca(e,entrada,q,.23*m,f.SaO2,13.*Sin(q*22.));
        if(a>.12) Marca(e,eyeccion,q,.2*a*(1.-.43*k),f.SaO2,17.*Cos(q*22.));
    }
    for(int32 j=0;j<6;++j)
    {
        const double w=Tau*Frac(e.T*.13+j/6.);
        e.Hematie({.64+2.34*s*Cos(w),.3*Sin(2.*w),s*(-1.42+1.26*Sin(w))},.213,f.SaO2,FRotator(0.,25.*Cos(w),62.+19.*Sin(w)));
    }
    const bool mit=f.Qmi>1.,aor=f.Qao>1.;
    const FString txt=mit?TEXT("Llenado"):aor?TEXT("Eyección"):TEXT("Ambas cerradas");
    e.Rotulo({-2.43,.31,1.75},aor?TEXT("Aórtica abierta"):TEXT("Aórtica cerrada"),-1,2.8,aor?Cal:Gris);
    e.Rotulo({2.54,.45,1.34},mit?TEXT("Mitral abierta"):TEXT("Mitral cerrada"),1,3.9,mit?Cal:Gris);
    e.Rotulo({1.41,-.6,-2.15},TEXT("Ventrículo izq."),1,-3.75,Ox);
    if(estrecha && k>.05) e.Rotulo({-1.38,.5,1.76},TEXT("Calcificación"),-1,-1.8,Cal);
    if(estrecha)
    {
        e.Dato(TEXT("Ventrículo"),Mm(f.Pvi),Ox);
        e.Dato(TEXT("Aorta"),Mm(f.Pao),Agua);
        e.Dato(TEXT("Flujo de salida"),FString::Printf(TEXT("%.0f mL/s"),f.Qao),Cal);
    }
    else
    {
        e.Dato(focoMitral?TEXT("Aurícula"):TEXT("Aorta"),Mm(focoMitral?f.Pai:f.Pao),Agua);
        e.Dato(TEXT("Ventrículo"),Mm(f.Pvi),Ox);
        if(!focoMitral && e.Frase>=5) e.Dato(TEXT("Gasto"),Gasto(f.Gasto),Cal);
        else e.Dato(txt,Ml(f.Vvi),Cal);
    }
}
void Coronarias(Ficha& e)
{
    TArray<int32> ids=Corazon(); Rango(ids,1081,1139); Rango(ids,1498,1541); ids.Add(2124);
    const double s=Paso(e,.08,4.5);
    e.Anatomia(ids,V(F(2.4,3.,s),F(2.,3.32,s),F(45.25,45.11,s)),F(49.5,41.5,s),F(-103.,-54.,s),F(-17.,-7.,s));
    e.Rotulo({3.29,2.33,47.61},TEXT("Tronco izquierdo"),1,4.4,Ox);
    e.Rotulo({-.82,5.9,44.93},TEXT("Coronaria derecha"),-1,1.,Ox);
    e.Rotulo({5.13,6.44,43.93},TEXT("Descendente anterior"),1,-3.1,Ox);
    e.Dato(TEXT("Fase"),e.Flujo.Qao>1.?TEXT("Eyección"):e.Flujo.Qmi>1.?TEXT("Llenado"):TEXT("Isovolumétrica"),Cal);
    e.Dato(TEXT("Presión aórtica"),Mm(e.Flujo.Pao));
}
void Arterias(Ficha& e)
{
    TArray<int32> ids=Corazon();
    Rango(ids,722,1139); Rango(ids,1237,1355); ids.Append({2230,2231,2236,2237});
    // El plano general muestra los dos circuitos de ida y vuelta, sin hígado ni otros sistemas.
    if(e.Frase>=2)
    {
        Rango(ids,1358,1493); Rango(ids,1495,1541); Rango(ids,1641,1758);
        ids.Append({2232,2235,2238,2241,1356,2124});
    }
    const double s=Paso(e,.35,2.93);
    e.Anatomia(ids,V(0.,.9,F(43.9,1.,s)),F(102.,539.,s),F(-83.,-94.,s),0.);
    e.Rotulo({1.5,1.,52.33},TEXT("Arco aórtico"),1,4.79,Ox);
    if(e.Frase<2)
    {
        e.Rotulo({1.21,-1.6,34.3},TEXT("Aorta descendente"),-1,-2.3,Ox);
        e.Rotulo({-2.47,1.2,62.2},TEXT("Carótida"),-1,4.8,Ox);
    }
    else
    {
        e.Rotulo({-2.,1.,58.6},TEXT("Hacia la cabeza"),-1,4.3,Cal);
        e.Rotulo({5.21,.82,-12.9},TEXT("Femoral"),1,-2.2,Ox);
        e.Rotulo({-1.4,1.7,25.2},TEXT("Retorno venoso"),-1,-.9,Des);
    }
    e.Dato(TEXT("Gasto"),Gasto(e.Flujo.Gasto),Ox);
    e.Dato(TEXT("Aporte de O₂"),Minutos(e.Flujo.DO2));
}
void Territorios(Ficha& e)
{
    TArray<int32> ids={776,777,878,879,904,910,1257,1258,1260,1264,1265,1291,1293,1321,1329,2230,2236,2172,2174};
    Rango(ids,722,775); Rango(ids,906,914); Rango(ids,1276,1281); Rango(ids,1287,1290); Rango(ids,1315,1320); Rango(ids,1325,1328);
    Rango(ids,1237,1251);
    ids.Append({1356,1643,1653,1661,1747,877,1687,1688,1718,1719});
    // Mostrar sólo estructuras del territorio explicado, separando la vena porta del segmento hepático.
    const double ri=Paso(e,1.37,2.08),hi=Paso(e,3.58,4.57);
    if(e.Frase<2) { Rango(ids,1797,1822); Rango(ids,1842,1867); }
    if(e.Frase>=6) { ids.Append({1357,1494,1542,1543,1544,1545,1546,1547,1548}); }
    e.Anatomia(ids,V(-1.96*hi,0.,F(69.4,25.1,ri)+2.24*hi),F(79.,56.,ri)+8.*hi,F(-105.,-87.,ri)-17.*hi,-3.);
    if(e.Frase<2)
    {
        e.Rotulo({-2.38,1.09,62.4},TEXT("Carótida derecha"),-1,-1.8,Ox);
        e.Rotulo({2.38,.37,67.8},TEXT("Carótida interna"),1,1.,Ox);
        e.Dato(TEXT("Destino"),TEXT("Encéfalo"));
        e.Dato(TEXT("Aporte O₂"),Minutos(e.Flujo.OfertaCerebro));
        e.Dato(TEXT("Consumo O₂"),Minutos(e.Flujo.VO2Cerebro),Cal);
    }
    else if(e.Frase<4)
    {
        e.Rotulo({-2.11,.88,25.76},TEXT("Arteria renal"),-1,3.7,Ox);
        e.Rotulo({6.17,-1.86,25.8},TEXT("Riñón izquierdo"),1,2.);
        e.Rotulo({-4.78,-.98,23.94},TEXT("Vena renal"),-1,-2.6,Des);
        e.Dato(TEXT("Flujo renal"),Minutos(e.Flujo.PerfusionRenal),Ox);
        e.Dato(TEXT("Consumo O₂"),Minutos(e.Flujo.VO2Renal),Cal);
    }
    else
    {
        e.Rotulo({-1.73,4.51,31.66},TEXT("Arteria hepática"),-1,3.61,Ox);
        e.Rotulo({-1.43,3.63,30.67},TEXT("Vena porta"),1,1.5,Des);
        e.Rotulo({-3.4,2.91,21.1},TEXT("Desde el intestino"),-1,-3.97,Des);
        e.Dato(TEXT("Destino"),TEXT("Hígado"));
        e.Dato(TEXT("Hepatodigestivo"),Minutos(e.Flujo.PerfusionDigestiva));
        e.Dato(TEXT("Consumo regional"),Minutos(e.Flujo.VO2Digestivo),Cal);
    }
}
void Balance(Ficha& e)
{
    const Camino cap={ {-8.9,0.,1.17},{-5.,0.,1.4},{-1.,0.,.96},{3.,0.,1.46},{8.9,0.,1.21} };
    Canal(e,cap,1.28,0x843747,Borde,50);
    const auto& f=e.Flujo;
    for(int32 i=0;i<8;++i)
    {
        const double x=-7.+2.*i,z=-3.13+.16*Cos(5.*i);
        e.Bola({x,-.75,z},{1.29,1.4,1.83},i%2?0xAF7572:0x9D686A,FRotator(10.*Cos(i),0.,0.),14);
        e.Bola({x,.48,z-.31},{.49,.29,.67},0x684C6B,FRotator::ZeroRotator,12);
    }
    const double extr=Sat(f.VO2/FMath::Max(f.DO2,1.));
    for(int32 i=0;i<9;++i)
    {
        const double u=Frac(.032*e.T*FMath::Max(1.,f.Gasto)+i/9.);
        const double s=F(f.SaO2,f.SvO2,Suave(u));
        e.Hematie(Pos(cap,u)+V(0.,.08,.14*Cos(15.*u)),.7,s,FRotator(15.*Sin(12.*u),17.*Cos(13.*u),63.+15.*Cos(7.*i)));
    }
    for(int32 i=0;i<12;++i)
    {
        const double a=Frac(e.T*(.32+.58*extr)+i*.297);
        V p=Pos(cap,.12+.76*Frac(.378*i));
        p+=V(.34*Sin(Tau*a+.62*i),.98,p.Z*(-a)-2.73*a);
        const double r=.109*Suave(9.*FMath::Min(a,1.-a));
        if(r>.007){ Punto(e,p,r,Agua,7); Punto(e,p+V(.15,0.,.05),r,Agua,7); }
    }
    e.Rotulo({-7.,.31,1.9},TEXT("Aporte arterial"),-1,4.6,Ox);
    e.Rotulo({7.,.25,1.79},TEXT("Retorno venoso"),1,4.5,Des);
    e.Rotulo({1.,.53,-2.17},TEXT("Tejido"),1,-4.38);
    e.Dato(TEXT("Aporte O₂"),Minutos(f.DO2),Ox);
    e.Dato(TEXT("Consumo O₂"),Minutos(f.VO2),Agua);
    e.Dato(TEXT("Extracción"),Pct(extr),Cal);
}
void Retorno(Ficha& e)
{
    TArray<int32> ids={1745,1675,1758,1940,1941,1938,1948,1951,1936,1944,1949,2140,2232,2238,1356};
    Rango(ids,1358,1493); Rango(ids,1690,1744); Rango(ids,1641,1674); Rango(ids,1676,1689);
    Rango(ids,1746,1757); Rango(ids,1140,1236);
    const double s=Paso(e,.67,3.85);
    e.Anatomia(ids,V(F(0.,.2,s),1.66,F(1.,45.7,s)),F(539.,62.,s),F(-93.,-100.,s),-2.);
    if(e.Frase<3)
    {
        e.Rotulo({-1.54,1.54,51.2},TEXT("Cava superior"),-1,4.37,Des);
        e.Rotulo({-1.31,1.71,24.3},TEXT("Cava inferior"),-1,-2.25,Des);
        e.Rotulo({-1.06,3.01,45.},TEXT("Aurícula derecha"),1,2.3,Des);
    }
    else
    {
        e.Rotulo({2.44,3.57,42.65},TEXT("Ventrículo derecho"),1,-3.2,Des);
        e.Rotulo({2.67,3.68,49.5},TEXT("Tronco pulmonar"),1,4.7,Des);
        e.Rotulo({-3.8,.1,48.1},TEXT("Arteria pulmonar"),-1,3.9,Des);
        const Camino eje={{-1.45,5.19,48.63},{-1.01,5.59,45.7},{.09,6.18,43.08},{1.86,7.37,42.02},{2.7,6.23,46.1},{2.8,5.62,49.3}};
        Guias(e,eje,e.T*.18,.164,Cal,3);
    }
    e.Dato(TEXT("Sat. venosa"),Pct(e.Flujo.SvO2),Des);
    e.Dato(TEXT("Presión VD"),Mm(e.Flujo.Pvd));
    e.Dato(TEXT("Pulmonar"),Mm(e.Flujo.Pap));
}



// Patología cardiovascular. La secuencia de acontecimientos es cualitativa. Los valores de
// presión y de aporte provienen del modelo acoplado salvo los ejercicios de valores fijos.
void Isquemia(Ficha& e)
{
    const double q=Sat(e.Flujo.Isquemia);
    const Camino vaso={{-8.61,0.,.65},{-5.,0.,.51},{-.88,0.,.77},{3.,0.,.44},{8.6,0.,.81}};
    Canal(e,vaso,2.13,0x7C2A39,Borde,52);
    e.Bola({-.61,-.03,-1.3},{3.23,1.36,1.08},0xE39D54,FRotator(3.,0.,0.),27);
    for(int32 j=0;j<15;++j)
    {
        e.Bola({-2.82+j*.31,1.13,-1.11+.22*Cos(j)},{.32,.17,.23},j%2?0xC6864D:0xF3BC63,FRotator::ZeroRotator,10);
    }
    const double fisura=Paso(e,.89,1.68);
    Curva(e,{{-3.99,.52,-1.54},{-2.36,.63,-.48},{-1.52,.53,-.28},{-.68-fisura*.63,.49,-.23}},.105,0xF1C2A9);
    Curva(e,{{-.53+fisura*.54,.53,-.24},{.96,.55,-.35},{1.72,.62,-.64},{2.67,.55,-1.44}},.105,0xF1C2A9);
    const double plaquetas=Paso(e,1.,3.32),fibrina=Paso(e,2.,3.76);
    const double crecimiento=FMath::Max(.21*plaquetas,q*fibrina);
    if(plaquetas>.01)
    {
        // Base adherida a la fisura. Las plaquetas se acumulan desde la pared
        // hacia la luz y la fibrina enlaza los agregados en tres dimensiones.
        for(int32 j=0;j<7;++j)
        {
            const double h=(j+.67)/7.7,ancho=(1.43-.76*h)*(.45+.55*crecimiento)*plaquetas;
            const V pos(-.58+.19*Sin(4.9*h),.23+.052*Cos(7.*h),-.28+2.89*crecimiento*h);
            e.Bola(pos,{ancho,.53*ancho,.65*crecimiento},j%2?0x97373C:0xAA4146,FRotator(8.*Sin(j),0.,0.),17);
        }
        for(int32 j=0;j<67;++j)
        {
            const double h=Frac(j*.618034),a=j*2.4;
            const double ancho=(1.37-.75*h)*(.45+.55*crecimiento);
            const V p(-.58+.19*Sin(4.9*h)+ancho*Cos(a),.33+.61*ancho*Sin(a),-.18+2.83*crecimiento*h);
            const double toma=Suave(2.*plaquetas-h);
            if(toma<.001) continue;
            const V llega(-5.4+h*1.8,.63,1.04+Sin(a)*1.2);
            e.Bola(llega*(1.-toma)+p*toma,{.26,.19,.167},j%4==1?0xE3A08F:0xC96156,FRotator(j*19.,j*11.,0.),9);
        }
    }
    if(fibrina>.03)
    {
        for(int32 i=0;i<23;++i)
        {
            Camino hilo;
            const double h0=.71*Frac(i*.38),a0=Pi*Frac(i*.61);
            for(int32 j=0;j<7;++j)
            {
                const double t=j/6.;
                const double a=F(a0,Pi-a0+.34*Cos(i),t)+.04*Sin(j+2.*i);
                const double h=h0+t*.27+.042*Sin(t*Pi*2.+i);
                const double ancho=(1.47-.77*h)*(.45+.55*crecimiento);
                hilo.Add({-.58+.19*Sin(4.9*h)+ancho*Cos(a),.38+.68*ancho*Sin(a),-.17+2.83*h*crecimiento});
            }
            e.Tubo(hilo,.026*fibrina,0xF4B996,5);
        }
    }
    // El trombo se aproxima a la pared superior. Las guías se reducen con el paso disponible.
    for(int32 i=0;i<11;++i)
    {
        const double x=F(-8.53,8.53,Frac(.145*e.T+i/11.));
        const double local=Suave(1.-FMath::Abs(x+.58)/4.3);
        const double luz=1.-.94*crecimiento*local;
        if((crecimiento>.88 && x>-.9) || luz<.23) continue;
        const double s=.5*FMath::Min(1.,luz*1.82);
        const double z=1.12+.49*Sin(i)*luz+local*(.33+1.06*crecimiento);
        e.Hematie({x,.01,z},s,e.Flujo.SaO2,FRotator(19.*Cos(i),21.,59.+23.*Sin(i)));
    }
    const Camino rama={{5.52,-.17,-1.43},{5.92,-.06,-2.14},{5.16,.09,-2.82},{4.63,.18,-3.82}};
    Curva(e,rama,.24,q>.76?0x653549:0xA94045,21,9);
    for(int32 lado:{-1,1})
    {
        const Camino capilar={rama[2],{5.16+lado*.54,.19,-2.84},{5.16+lado*1.91,.24,-3.07},{5.16+lado*2.63,.32,-3.91}};
        Curva(e,capilar,.111,q>.76?0x653549:0xBB565B);
        if(q<.92) Guias(e,capilar,e.T*.36,.126*(1.-q),Luz,3);
    }
    if(q<.92) Guias(e,rama,e.T*.28,.21*(1.-q),Luz,2);
    for(int32 fila=0;fila<3;++fila)
    {
        for(int32 j=0;j<8;++j)
        {
            const bool distal=j>=4;
            const uint32 tono=distal && q>.62?0x694B5F:distal && q>.26?0x934D59:fila%2?0xAC5557:0xC06763;
            const double x=-7.65+2.11*j+.37*(fila%2),onda=Cos(Tau*e.Flujo.Latido+.12*j);
            const double amp=distal?1.-.82*q:1.;
            const V p(x,-.63,-3.64-.69*fila+.11*onda*amp+.086*Sin(j));
            e.Bola(p,{1.42-.09*onda*amp,.64,.411+.05*onda*amp},tono,FRotator(9.,0.,0.),13);
            e.Bola(p+V(.02,.59,0.),{.31,.127,.134},0x73455D,FRotator(9.,0.,0.),8);
            for(int32 i:{-3,-2,2,3})
            {
                const V centro=p+V(.28*i,.543,.046*i);
                e.Tubo({centro+V(-.036,-.093,.224),centro,centro+V(.039,-.093,-.224)},.025,distal&&q>.62?0x926475:0xD58778,5);
            }
        }
    }
    e.Rotulo({-1.66,1.1,-1.33},TEXT("Placa"),-1,-2.54,Cal);
    if(e.Frase>=1) e.Rotulo({-.68,.91,.62+crecimiento*1.38},e.Frase>=2?TEXT("Fibrina y plaquetas"):TEXT("Plaquetas"),1,4.6,Luz);
    if(e.Frase>3) e.Rotulo({5.,.45,-4.2},TEXT("Músculo distal"),1,-4.63,Ox);
    e.Dato(TEXT("Progresión"),Pct(q),Ox);
    e.Dato(TEXT("Gasto"),Gasto(e.Flujo.Gasto));
    e.Dato(TEXT("Tiempo"),TEXT("Comprimido"),Cal);
}
void Congestion(Ficha& e)
{
    const double carga=Sat(e.Flujo.FallaBomba);
    const double liquido=FMath::Max(carga,.08)*Paso(e,1.7,3.91);
    const double b=1.+.052*Sin(e.T*1.4)*(1.-liquido*.8);
    const V centro(0.,-.4,1.48);
    const double rx=5.28*b,rz=3.98*b;
    e.Bola(centro+V(0.,-1.62,0.),{rx,2.,rz},0xA67073,FRotator::ZeroRotator,32);
    e.Bola(centro+V(0.,-.82,0.),{rx-.31,1.73,rz-.25},0x522F41,FRotator::ZeroRotator,32);
    Anillo(e,centro+V(0.,.62,0.),{rx,0.,0.},{0.,0.,rz},.231,0xDFA49C,1.86,7.58,72);
    for(int32 i:{-1,1})
    {
        Curva(e,{{i*1.54,.23,5.21*b},{i*1.15,.23,5.65},{i*1.12,.23,6.34}},.224,0xDFA49C,12);
    }
    const Camino cap={{-8.41,.07,-.86},{-5.13,.1,-2.93},{.0,.04,-3.86},{5.16,.19,-3.09},{8.36,.11,-.73}};
    Canal(e,cap,.93+.18*carga,0x6A455C,0xB5747B);
    for(int32 i=0;i<9;++i)
    {
        const double t=Frac(.15*e.T+i/9.);
        const double sat=F(e.Flujo.SvO2,e.Flujo.SaO2,t);
        Marca(e,cap,t,.418,sat,19.*Sin(11.*t));
    }
    if(liquido>.01)
    {
        for(int32 i=0;i<22;++i)
        {
            const double t=Frac(e.T*.27+.37*i),x=F(-3.7,3.7,Frac(i*.618));
            const V p(x+.09*Sin(Tau*t),1.12,-3.31+4.*t*liquido+.088*x*x);
            const double r=.143*liquido*Suave(12.*FMath::Min(t,1.-t));
            if(r>.012) Punto(e,p,r,Des);
        }
        // Menisco de líquido recortado en la cavidad del alvéolo.
        const double a0=F(-Pi*.5,-Pi*.5-1.25,liquido),a1=F(-Pi*.5,-Pi*.5+1.25,liquido);
        Camino capa; TArray<int32> caras;
        for(int32 j=0;j<=45;++j)
        {
            const double a=F(a0,a1,j/45.);
            const double x=(rx-.18)*Cos(a);
            capa.Add({x,1.19,centro.Z+(rz-.14)*Sin(a)});
            capa.Add({x,1.17,centro.Z+(rz-.14)*Sin(a0)+.07*Sin(j*.3+e.T)});
            if(j>0)
            {
                const int32 k=j*2;
                caras.Append({k-2,k,k+1,k-2,k+1,k-1});
            }
        }
        e.Malla(capa,caras,0x5EA7B6);
    }
    e.Rotulo({4.24,.2,3.9},TEXT("Alvéolo"),1,4.7);
    e.Rotulo({-4.3,.35,-3.1},TEXT("Capilar pulmonar"),-1,-4.53,Ox);
    if(e.Frase>=2) e.Rotulo({-.54,1.13,-2.39+2.*liquido},TEXT("Líquido"),1,-2.43,Des);
    e.Dato(TEXT("Gasto"),Gasto(e.Flujo.Gasto));
    e.Dato(TEXT("Aurícula izq."),Mm(e.Flujo.Pai),Ox);
    e.Dato(TEXT("Edema"),TEXT("Ilustrativo"),Des);
}
void Bloqueo(Ficha& e)
{
    const bool bloquea=e.Frase>=2;
    // Dos intervalos auriculares. La animación va a cámara lenta, los números son un ejemplo fijo.
    const double t=Frac(e.T/5.)*2.;
    const bool ausente=bloquea && t>=1.;
    const double fase=Frac(t);
    const V sinusal(-5.89,0.,4.36),nodo(-2.74,0.,1.55);
    const Camino entrada={sinusal,{-5.3,.1,3.36},{-3.9,.1,2.78},nodo};
    const Camino salida={nodo,{-2.56,.1,.01},{-3.24,.1,-1.52},{-4.46,.1,-3.6},{-6.14,.1,-2.18},{-6.21,.1,-.93}};
    const Camino rama={{-2.56,.1,.01},{-1.99,.1,-1.83},{-1.08,.1,-3.16},{-.33,.1,-1.92},{-.15,.1,-.81}};
    const double tiron=ausente?0.:Sin(Pi*Sat((fase-.29)/.44));
    for(int32 j:{-1,1})
    {
        const V a(-3.24+j*1.49,-.89,3.03),v(-3.24+j*1.55,-1.01,-1.51);
        e.Bola(a,{1.69,.76,1.61-.28*Sin(Pi*Sat(fase/.21))},0xA45354,FRotator::ZeroRotator,21);
        e.Bola(v,{1.97-.24*tiron,.84,2.91-.48*tiron},0x813E47,FRotator(14.*j,0.,0.),24);
    }
    Curva(e,entrada,.082,Cal); Curva(e,salida,.091,ausente?Gris:Cal); Curva(e,rama,.091,ausente?Gris:Cal);
    Punto(e,sinusal,.26,Luz); Punto(e,nodo,.27,ausente?Ox:Cal);
    if(fase<.26) Punto(e,Pos(entrada,Sat(fase/.17)),.28,Luz,13);
    else if(!ausente)
    {
        const double a=Sat((fase-.26)/.19);
        if(a<1.) {Punto(e,Pos(salida,a),.29,Luz); Punto(e,Pos(rama,a),.29,Luz);}
    }
    if(ausente)
    {
        for(int32 j:{-1,1}) e.Tubo({nodo+V(-.43,.33,-.39*j),nodo+V(.43,.33,.39*j)},.116,Ox,8);
    }
    // Dos pistas de eventos, deliberadamente distintas de un ECG.
    for(int32 j=0;j<2;++j)
    {
        const double z=1.73-3.32*j;
        e.Tubo({{1.08,0.,z},{8.63,0.,z}},.042,Gris,6);
        for(int32 i=0;i<4;++i)
        {
            const double x=1.51+1.89*i+.47*j;
            const bool ok=!(j && bloquea && i%2);
            if(ok) e.Caja({x,0.,z+.51},{.145,.13,.51},j?Agua:Cal);
            else Anillo(e,{x,0.,z+.42},{.24,0.,0.},{0.,0.,.24},.053,Ox,0.,Tau,12);
        }
    }
    const double x=1.51+3.78*Frac(e.T/10.)*2.;
    e.Tubo({{x,.26,-2.08},{x,.26,3.36}},.042,Luz,6);
    e.Rotulo(sinusal,TEXT("Nodo sinusal"),-1,4.87,Cal);
    e.Rotulo(nodo,TEXT("Conducción AV"),-1,.9,ausente?Ox:Cal);
    e.Rotulo({7.24,0.,2.46},TEXT("Aurículas"),1,4.5,Cal);
    e.Rotulo({5.86,0.,-1.31},TEXT("Ventrículos"),1,-3.,Agua);
    e.Dato(TEXT("Aurículas"),TEXT("80 /min"),Cal);
    e.Dato(TEXT("Ventrículos"),bloquea?TEXT("40 /min"):TEXT("80 /min"),Agua);
    e.Dato(TEXT("Ejemplo"),bloquea?TEXT("2 a 1"):TEXT("1 a 1"));
}
void Embolia(Ficha& e)
{
    const Camino profundo={{-6.87,0.,-5.45},{-5.99,0.,-3.72},{-5.93,0.,-1.44},{-4.85,0.,.37},{-3.12,0.,1.12}};
    const Camino derecho={{-3.12,0.,1.12},{-2.11,0.,-.57},{-.65,0.,-1.57},{.59,0.,.74},{.67,0.,3.26}};
    const Camino superior={{.67,0.,3.26},{2.6,0.,3.96},{4.34,0.,3.21},{6.21,0.,3.39},{7.67,0.,3.25}};
    const Camino inferior={{.67,-.1,3.26},{2.67,-.1,1.81},{3.23,-.1,-1.16},{5.39,-.1,-2.21},{7.64,-.1,-2.27}};
    const double viajando=Paso(e,.72,2.02),asentado=Paso(e,1.93,2.87);
    e.Bola({-2.94,-1.59,1.52},{1.92,1.29,1.83},0x89404E,FRotator::ZeroRotator,19);
    e.Bola({-.92,-1.74,-.94},{2.71,1.37,2.37},0x974755,FRotator(18.,0.,0.),21);
    for(const Camino* c:{&profundo,&derecho,&superior,&inferior})
    {
        Canal(e,*c,.62,0x405170,Vena);
        for(int32 i=0;i<4;++i)
        {
            const double u=Frac(.267*e.T+i*.25);
            if(c==&superior && u>.48 && asentado>.85) continue;
            Marca(e,*c,u,.223,e.Flujo.SvO2,18.*Sin(e.T+i));
        }
    }
    const V pos=viajando<1.?Pos(profundo,F(.19,1.,viajando)):asentado<.57?Pos(derecho,asentado/.57):Pos(superior,(asentado-.57)/.43*.53);
    for(int32 i=0;i<16;++i)
    {
        const double a=Tau*i/16.;
        e.Bola(pos+V(.27*Cos(a),.42+.09*Sin(a),.31*Sin(a)),{.39,.31,.28},i%2?0x912F39:0xB1433B,FRotator(i*11.,0.,0.),9);
    }
    for(int32 z:{-2,3})
    {
        for(int32 i=0;i<7;++i)
        {
            const double a=i*2.4;
            const V alveolo(7.38+.85*Cos(a),-.73,z+.86*Sin(a));
            const double r=.814+.064*Sin(e.T*1.4);
            Punto(e,alveolo,r,0xCC938B,12);
        }
        Anillo(e,{7.36,.17,double(z)},{1.52,0.,0.},{0.,0.,1.51},.11,z>0&&asentado>.83?Gris:Vena);
        if(z<0 || asentado<.84)
        {
            const double a=Tau*Frac(e.T*.34);
            Punto(e,{7.36+1.52*Cos(a),.27,z+1.51*Sin(a)},.159,Cal);
        }
    }
    e.Rotulo({-6.,0.,-2.74},TEXT("Vena profunda"),-1,-3.75,Des);
    e.Rotulo({-2.24,-.41,.76},TEXT("Corazón derecho"),-1,3.48);
    e.Rotulo(pos+V(0.,.43,.1),asentado>.92?TEXT("Obstrucción"):TEXT("Coágulo"),1,5.24,Ox);
    if(e.Frase>=3) e.Rotulo({7.4,.1,-2.3},TEXT("Riego conservado"),1,-4.48,Agua);
    e.Dato(TEXT("Aire"),TEXT("Ambas zonas"),Agua);
    e.Dato(TEXT("Flujo superior"),asentado>.9?TEXT("Reducido"):TEXT("Conservado"),asentado>.9?Ox:Des);
}



// Seccionado de superficies ya segmentadas. El plano secciona los triángulos de la malla
// publicada, sin inventar intensidades de imagen, cortes DICOM ni texturas de TC.
// Las cavidades y el endocardio del atlas comparten fronteras. Dibujar ambas
// superficies coincidentes produce un jaspeado falso. Se rellenan, en su lugar,
// las secciones reales de la sangre por paridad entre intersecciones consecutivas.
void SeccionSangre(Ficha& e,const FEstudio::FParte& p,const FQuat& rot,V delta,double escala,double altura,uint32 color)
{
    Camino aristas;
    TArray<double> niveles;
    for(int32 i=0;i<p.caras.Num();i+=3)
    {
        for(int32 k=0;k<3;++k)
        {
            const V& a=p.vertices[p.caras[i+k]];
            const V& b=p.vertices[p.caras[i+(k+1)%3]];
            if((a.Z<=altura)==(b.Z<=altura)) continue;
            const V q=a+(b-a)*((altura-a.Z)/(b.Z-a.Z));
            niveles.Add(q.Y);
            aristas.Add(q);
        }
    }
    if(niveles.Num()<4) return;
    niveles.Sort();
    Camino v;
    TArray<int32> indices;
    TArray<FVector2D> limites;
    const auto PuntoEnPlano=[&](double x,double y)
    {
        return rot.RotateVector(V(x+.36,y,altura-.78)*escala)+delta;
    };
    for(int32 j=1;j<niveles.Num();++j)
    {
        const double y0=niveles[j-1],y1=niveles[j],ym=.5*(y0+y1);
        if(y1-y0<1.e-7) continue;
        limites.Reset();
        for(int32 i=1;i<aristas.Num();i+=2)
        {
            const V& a=aristas[i-1];
            const V& b=aristas[i];
            if((a.Y<=ym)==(b.Y<=ym)) continue;
            const double m=(b.X-a.X)/(b.Y-a.Y);
            limites.Emplace(a.X+(y0-a.Y)*m,a.X+(y1-a.Y)*m);
        }
        limites.Sort([](const FVector2D& a,const FVector2D& b){return a.X+a.Y<b.X+b.Y;});
        for(int32 i=1;i<limites.Num();i+=2)
        {
            const FVector2D& izq=limites[i-1];
            const FVector2D& der=limites[i];
            const int32 base=v.Num();
            v.Append({PuntoEnPlano(izq.X,y0),PuntoEnPlano(der.X,y0),PuntoEnPlano(der.Y,y1),PuntoEnPlano(izq.Y,y1)});
            if(der.X-izq.X>1.e-8) indices.Append({base,base+1,base+2});
            if(der.Y-izq.Y>1.e-8) indices.Append({base,base+2,base+3});
        }
    }
    if(indices.Num()) e.Malla(v,indices,color);
}
void Corte(Ficha& e,const FEstudio::FParte& p,const FQuat& rot,V delta,double escala,double altura,uint32 color)
{
    Camino vertices;
    TArray<int32> indices;
    vertices.Reserve(p.vertices.Num()+180);
    const auto Transformar=[&](V x){return rot.RotateVector((x-V(-.36,.0,.78))*escala)+delta;};
    for(const V& x:p.vertices) vertices.Add(Transformar(x));
    if(altura>8.)
    {
        e.Malla(vertices,p.caras,color);
        return;
    }
    indices.Reserve(p.caras.Num());
    Camino borde; TArray<int32> cinta;
    for(int32 i=0;i<p.caras.Num();i+=3)
    {
        int32 pol[5],cruce[3],n=0,m=0;
        for(int32 k=0;k<3;++k)
        {
            const int32 a=p.caras[i+k],b=p.caras[i+(k+1)%3];
            const double za=p.vertices[a].Z,zb=p.vertices[b].Z;
            if(za<=altura) pol[n++]=a;
            if((za<=altura)!=(zb<=altura))
            {
                const V corte=vertices[a]+(vertices[b]-vertices[a])*((altura-za)/(zb-za));
                const int32 v=vertices.Add(corte);
                pol[n++]=v; cruce[m++]=v;
            }
        }
        for(int32 k=2;k<n;++k) indices.Append({pol[0],pol[k-1],pol[k]});
        if(m==2)
        {
            const V a=vertices[cruce[0]],b=vertices[cruce[1]],alto=rot.RotateVector({0.,0.,.068});
            const int32 t=borde.Num();
            borde.Append({a,b,b+alto,a+alto});
            cinta.Append({t,t+1,t+2,t,t+2,t+3});
        }
    }
    if(indices.Num()) e.Malla(vertices,indices,color);
    if(cinta.Num()) e.Malla(borde,cinta,Luz);
}
void Tomografia(Ficha& e)
{
    const FEstudio& d=Datos();
    if(!d.valido){e.Dato(TEXT("TC"),TEXT("Falta king.astra"),Ox);return;}
    constexpr uint32 colores[]={0xDE4947,0x5181B7,0xF27967,0x7EA2C2,0xA54C4C,0xD3826B,0xAD605B,
                                0xCB5749,0x546C8F,0xD6BE80,0xEDC589,0xE1B779,0xDCA878};
    const double barrido=Paso(e,.62,1.7)-Paso(e,2.15,3.14);
    const double altura=F(8.62,-1.35,barrido);
    const double separa=Paso(e,3.82,4.38)-Paso(e,4.55,5.23);
    const double perfil=Sin(.63+e.U*Tau);
    const FQuat rot=FRotator(0.,-12.+perfil*29.,barrido*44.+8.).Quaternion();
    const double escala=.851-.205*separa;
    const V centro(0.,0.,.08+1.34*barrido);
    for(int32 k=0;k<13;++k)
    {
        V delta=centro;
        if(k<4 && separa<.001)
        {
            if(altura<=8.) SeccionSangre(e,d.partes[k],rot,delta,escala,altura,colores[k]);
            continue;
        }
        if(k==0) delta+=separa*V(5.28,1.36,-1.82);
        if(k==1) delta+=separa*V(-5.86,1.51,-1.79);
        if(k==2) delta+=separa*V(6.19,1.73,1.7);
        if(k==3) delta+=separa*V(-3.45,1.78,1.81);
        if(k>=4) delta+=separa*V(0.,-1.82,0.);
        Corte(e,d.partes[k],rot,delta,escala,altura,colores[k]);
    }
    auto Sitio=[&](V p){return rot.RotateVector((p-V(-.36,.0,.78))*escala)+centro;};
    if(separa>.33)
    {
        e.Rotulo(Sitio({2.14,.01,-.61})+separa*V(5.28,1.36,-1.82),TEXT("Ventrículo izq."),1,-3.62,Ox);
        e.Rotulo(Sitio({-.68,2.74,-.62})+separa*V(-5.86,1.51,-1.79),TEXT("Ventrículo der."),-1,-3.62,Des);
        e.Rotulo(Sitio({-1.41,-3.05,3.45})+separa*V(6.19,1.73,1.7),TEXT("Aurícula izq."),1,4.26,Ox);
        e.Rotulo(Sitio({-4.40,-.13,1.39})+separa*V(-3.45,1.78,1.81),TEXT("Aurícula der."),-1,4.26,Des);
    }
    else if(barrido>.46)
    {
        e.Rotulo(Sitio({2.12,0.,altura}),TEXT("Corte de la malla"),1,4.,Luz);
        e.Rotulo(Sitio({2.17,1.26,altura}),TEXT("Ventrículo izq."),1,-3.4,Ox);
        e.Rotulo(Sitio({-.81,2.38,altura}),TEXT("Ventrículo der."),-1,-3.5,Des);
    }
    else
    {
        e.Rotulo(Sitio({-2.14,.74,4.42}),TEXT("Aorta"),-1,4.73,Ox);
        e.Rotulo(Sitio({.16,2.34,4.55}),TEXT("Tronco pulmonar"),1,4.43,Des);
        e.Rotulo(Sitio({3.3,2.5,-2.1}),TEXT("Pared ventricular"),1,-3.2,Borde);
    }
    e.Dato(TEXT("TC · media"),TEXT("19 casos"));
    e.Dato(TEXT("Fase"),TEXT("Diástole"));
    e.Dato(TEXT("VI · malla"),TEXT("126,6 mL"),Ox);
}
void Resonancia(Ficha& e)
{
    const V centro(.01,-.73,1.37);
    e.Bola(centro+V(0.,-1.15,0.),{5.2,2.36,3.94},0x73394B,FRotator::ZeroRotator,35);
    Anillo(e,{0.,.26,1.37},{5.22,0.,0.},{0.,0.,3.95},.22,Borde,-1.22,Pi*1.381,76);
    const Camino sal={{0.,0.,-2.39},{.21,0.,-3.59},{1.09,0.,-5.46}};
    Canal(e,sal,1.66,0x753645,Borde);
    const double t=Frac(e.T/5.1);
    for(int32 s:{-1,1}) for(int32 j:{-1,1})
    {
        const Camino vena={{8.08*s,-.1,1.51+j*2.9},{6.12*s,.04,1.41+j*2.46},{4.46*s,.04,1.34+j*1.94}};
        Canal(e,vena,.59,0x9B4551,Borde,16);
        const V entrada=vena[2];
        Anillo(e,entrada,{.11,0.,.58},{0.,.49,0.},.06,Luz);
        if(e.Frase<2) continue;
        Camino directo={vena[0],vena[1],entrada,{3.18*s,.87,.85+j*1.4},{1.25*s,1.06,-.62},{.26*s,.89,-2.65},{1.03,.44,-5.41}};
        Camino retenido={vena[0],vena[1],entrada,{3.08*s,.83,2.49},{.48*s,1.31,3.36},{-2.19*s,1.15,2.32},{-2.45*s,1.35,.28},
                         {-.28*s,1.25,-.78},{2.34*s,1.02,-.16},{3.18*s,.83,1.55},{2.18*s,1.33,2.65},{.27*s,1.39,2.75}};
        if(j<0)
        {
            Curva(e,directo,.037,Agua,36,6);
            Guias(e,directo,t,.167,Agua,5);
        }
        else if(e.Frase>=4)
        {
            Curva(e,retenido,.04,Cal,55,6);
            Guias(e,retenido,t*.82,.162,Cal,7);
        }
    }
    e.Rotulo({-4.48,.1,3.21},TEXT("Plano de entrada"),-1,4.9,Luz);
    if(e.Frase>=2) e.Rotulo({.28,.22,-3.31},TEXT("Flujo directo"),1,-4.26,Agua);
    if(e.Frase>=4) e.Rotulo({2.18,.9,2.61},TEXT("Flujo retenido"),1,4.32,Cal);
    e.Dato(TEXT("RM de flujo"),TEXT("3 voluntarios"));
    if(e.Frase>=4)
    {
        e.Dato(TEXT("Directo"),TEXT("44–57 %"),Agua);
        e.Dato(TEXT("Retenido"),TEXT("43–56 %"),Cal);
    }
}
void Doppler(Ficha& e)
{
    constexpr double verdad=3.;
    const double desvio=60.*(Paso(e,2.05,3.74)-Paso(e,4.,4.97));
    const double a=desvio*Pi/180.;
    const V dir(Cos(a),0.,-Sin(a)),origen(-1.09,.72,-1.54),sonda=origen-dir*6.72;
    const double observada=verdad*Cos(a);
    const Camino aorta={{-8.43,0.,-1.54},{-4.46,0.,-1.54},{-.46,0.,-1.54},{3.42,0.,-1.54},{8.49,0.,-1.54}};
    Canal(e,aorta,2.01,0x713340,Borde,43);
    for(int32 s:{-1,1})
    {
        Hoja(e,{-2.73,0.,-1.54+1.91*s},{-1.22,0.,-1.54+.64*s},-.31*s,.51,0xD9957D);
    }
    for(int32 j=0;j<17;++j)
    {
        const double u=Frac(e.T*.29+j/17.);
        const V p=Pos(aorta,u);
        const double foco=1.-Suave(FMath::Abs(p.X+1.39)/4.2);
        e.Hematie(p+V(0.,.24,Sin(j*5.)*(1.12-.86*foco)),.254,e.Flujo.SaO2,FRotator(0.,24.*Cos(j),62.));
    }
    e.Caja(sonda-dir*.81,{.91,.52,.97},0x596A7E,FRotator(-desvio,0.,0.));
    e.Caja(sonda-dir*.06,{.23,.54,1.04},0x95BDBE,FRotator(-desvio,0.,0.));
    const V perp(Sin(a),0.,Cos(a));
    e.Tubo({sonda,origen},.036,Luz,7);
    for(int32 i=0;i<9;++i)
    {
        const double u=Frac(e.T*.91+i/9.);
        const V p=sonda+dir*(u*6.7);
        e.Tubo({p-perp*.53,p+perp*.53},.051,Cal,6);
        const double v=Frac(e.T*.96+i/9.);
        const V regreso=origen-dir*(v*6.7)+V(0.,.07,0.);
        e.Tubo({regreso-perp*.27,regreso+perp*.27},.035,Agua,6);
    }
    // Barra de la velocidad axial, expresada en la misma escala que la de referencia.
    e.Caja({4.53,-.06,4.46},{3.09,.14,.241},Gris);
    e.Caja({1.44+3.09*Cos(a),-.06,3.46},{3.09*Cos(a),.14,.241},Agua);
    e.Rotulo(sonda,TEXT("Transductor"),-1,4.74,Cal);
    e.Rotulo({1.44+6.18*Cos(a),.13,3.46},TEXT("Lectura Doppler"),1,4.5,Agua);
    e.Rotulo({-.43,.39,-1.57},TEXT("Chorro aórtico"),1,-4.23,Ox);
    e.Dato(TEXT("Ángulo"),FString::Printf(TEXT("%.0f°"),desvio),Cal);
    e.Dato(TEXT("Velocidad"),FString::Printf(TEXT("%.2f m/s"),observada),Agua);
    e.Dato(TEXT("ΔP estimada"),Mm(4.*observada*observada),desvio>12.?Ox:Luz);
}
void Positrones(Ficha& e)
{
    const V centro(-4.2,0.,.15);
    const double cambio=Paso(e,4.99,5.78);
    const double sub=F(1.46,3.88,cambio),epi=F(1.14,4.14,cambio);
    const double r=1.74+.16*Sin(1.67*e.T);
    e.Bola(centro-V(0.,.86,0.),{r,.52,r*1.12},0x552F3C,FRotator::ZeroRotator,26);
    Anillo(e,centro,{r+.56,0.,0.},{0.,0.,r*1.12+.58},.69,0xC26654);
    Anillo(e,centro,{r+1.58,0.,0.},{0.,0.,r*1.12+1.48},.62,0x6DA6AE);
    for(int32 i=0;i<88;++i)
    {
        const bool intima=i%2==0;
        const double ang=Tau*Frac(i*.618),dist=r+(intima?.56:1.58)+.27*Sin(i*21.);
        const double pulso=Suave(1.-FMath::Abs(2.*Frac(.46*e.T+i*.138)-1.));
        const double dot=.047+.091*pulso*(intima?sub:epi)/3.7;
        Punto(e,centro+V(dist*Cos(ang),.65,dist*1.073*Sin(ang)),dot,intima?Cal:Agua,6);
    }
    e.Caja({4.76,-.21,-3.45},{3.92,.08,.041},Gris);
    for(int32 i=0;i<=4;++i)
    {
        const double z=-3.45+1.64*i;
        e.Caja({4.77,-.33,z},{3.92,.05,.023},0x425167);
    }
    for(int32 j=0;j<2;++j)
    {
        const double h=.82*(j?epi:sub),x=2.91+3.46*j;
        e.Caja({x,.02,-3.45+h},{1.011,.69,h},j?Agua:Cal);
        e.Caja({x,.02,-3.45+2.*h},{1.038,.74,.047},Luz);
    }
    e.Rotulo(centro+V(-1.92,.5,1.42),TEXT("Capa interna"),-1,3.9,Cal);
    e.Rotulo(centro+V(-2.31,.5,-2.55),TEXT("Capa externa"),-1,-4.7,Agua);
    e.Rotulo({2.91,.75,-3.45+1.64*sub},FString::Printf(TEXT("%.2f mL/min/g"),sub),1,5.18,Cal);
    e.Rotulo({6.37,.72,-3.45+1.64*epi},FString::Printf(TEXT("%.2f mL/min/g"),epi),1,-1.25,Agua);
    e.Dato(TEXT("PET"),TEXT("27 personas"));
    e.Dato(TEXT("Medición"),(cambio>0.&&cambio<1.)?TEXT("Transición ilustrativa"):TEXT("Flujo medio"));
    e.Dato(TEXT("Prueba"),cambio<=0.?TEXT("Reposo"):cambio<1.?TEXT("Interpolación"):TEXT("Vasodilatación"),Cal);
}



// Registro abierto PTB-XL 1.0.3, fichero 00001_lr.dat. Se visualiza la segunda derivación,
// 100 Hz, 1.000 cuentas/mV, sin interpolación de picos. Control de cabecera: suma 723.
void Electro(Ficha& e)
{
    const auto& d=Datos();
    if(!d.valido){e.Dato(TEXT("ECG"),TEXT("Falta king.astra"),Ox);return;}
    constexpr int32 desde=260,hasta=440;
    const auto P=[&](int32 i){return V((i-350)*.10,.06,-1.31+.008*d.DII[i]);};
    // Cuadrícula pequeña de 40 ms y 0,05 mV a 25 mm/s y ganancia doble.
    e.Caja({0.,-.39,.08},{9.58,.19,4.98},0x12293C);
    for(int32 j=0;j<=45;++j)
    {
        e.Caja({-9.+j*.4,-.13,.03},{j%5?.017:.028,.021,4.54},j%5?0x354E5E:0x5B7787);
    }
    for(int32 j=-7;j<=14;++j)
    {
        e.Caja({0.,-.11,-1.31+j*.4},{9.24,.017,j%5?.017:.028},j%5?0x354E5E:0x5B7787);
    }
    Camino trazo;
    for(int32 i=desde;i<=hasta;++i) trazo.Add(P(i));
    e.Tubo(trazo,.064,0x88EFD7,8);
    const int32 recorre=desde+FMath::FloorToInt(Frac(e.T*.121)*(hasta-desde));
    Punto(e,P(recorre),.131,Luz);
    if(e.Frase>=2)
    {
        Punto(e,P(289),.109,Cal);
        e.Rotulo(P(289),TEXT("P · aurículas"),-1,2.76,Cal);
    }
    if(e.Frase>=3)
    {
        Punto(e,P(300),.13,Ox);
        e.Rotulo(P(300),TEXT("QRS · ventrículos"),-1,4.91,Ox);
    }
    if(e.Frase>=4)
    {
        Punto(e,P(328),.121,Des);
        e.Rotulo(P(328),TEXT("T · recuperación"),1,-3.36,Des);
    }
    if(e.Frase>=5)
    {
        const V a=P(300),b=P(393);
        Punto(e,b,.13,Ox);
        e.Tubo({a+V(0.,.04,.17),{a.X,.14,3.74},{b.X,.14,3.74},b+V(0.,.04,.17)},.031,Luz,7);
        e.Rotulo({b.X,.11,3.73},TEXT("R–R · 0,93 s"),1,4.86,Luz);
    }
    e.Dato(TEXT("Registro"),TEXT("00001_lr · II"));
    e.Dato(TEXT("Ventana"),TEXT("2,60–4,40 s"));
    e.Dato(TEXT("Cuadro"),TEXT("40 ms · 0,05 mV"),Cal);
}
void Galvanometro(Ficha& e)
{
    const auto& d=Datos();
    if(!d.valido){e.Dato(TEXT("ECG"),TEXT("Falta king.astra"),Ox);return;}
    const int32 t=FMath::FloorToInt(Frac(.042*e.T)*976.);
    const double mov=FMath::Clamp(double(d.DII[t])*.00138,-.53,.59);
    e.Caja({-4.74,-.1,-4.8},{4.,1.65,.37},0x65432F);
    e.Caja({-4.74,-.11,-4.33},{3.61,1.21,.13},0xB2874D);
    e.Tubo({{-4.87,-.37,-4.3},{-4.87,-.37,5.21}},.14,Ocre,10);
    e.Caja({-4.87,.29,5.01},{.52,.77,.18},0xCF9A50);
    e.Caja({-4.87,.29,-3.96},{.52,.77,.18},0xCF9A50);
    for(int32 j:{-1,1})
    {
        const double x=-4.87+2.11*j;
        e.Caja({x,.02,-2.21},{.62,.77,2.02},0x4B5260);
        e.Caja({x,.32,.68},{1.25,.91,.984},0x4F5962);
        e.Caja({x-.91*j,.31,.67},{.39,.94,.86},0x95948C);
        for(int32 k=0;k<12;++k)
        {
            Anillo(e,{x-.66+.113*k,.32,.68},{0.,1.06,0.},{0.,0.,1.33},.08,k%2?0xC88645:0x925537,0.,Tau,18);
        }
    }
    const V hilo(-4.87+mov,1.52,.6);
    Curva(e,{{-4.87,.91,-3.87},{-4.87+mov*.61,1.41,-1.67},hilo,{-4.87+mov*.67,1.39,3.03},{-4.87,.91,4.93}},.043,0xECF4F7,32,8);
    // Lente y proyección esquemática. La señal de la derecha procede del mismo intervalo del registro.
    Anillo(e,{-1.16,1.61,.57},{0.,.86,0.},{0.,0.,1.34},.11,Ocre,0.,Tau,30);
    e.Caja({4.49,-.68,.11},{4.29,.24,3.29},0xD8CBA7);
    const auto papel=[&](int32 i)
    {
        const int32 muestra=FMath::Clamp(t-169+i,0,999);
        return V(.69+i*.045,.04,-.61+.0065*d.DII[muestra]);
    };
    if(e.Frase>=2)
    {
        const V destino=papel(169);
        e.Tubo({hilo,{-1.16,1.55,.57},destino},.032,Luz,6);
        Punto(e,destino,.12,Ox);
        Camino curva;
        for(int32 i=FMath::Max(0,169-t);i<=169;++i) curva.Add(papel(i));
        if(curva.Num()>1) e.Tubo(curva,.045,Oscuro,7);
    }
    e.Rotulo(hilo,TEXT("Hilo de cuarzo"),-1,4.2,Luz);
    e.Rotulo({-7.,.74,.67},TEXT("Electroimán"),-1,-2.85,Cal);
    e.Rotulo({4.21,.14,.8},TEXT("Registro óptico"),1,4.1);
    e.Dato(TEXT("Señal moderna"),TEXT("PTB-XL · II"));
    e.Dato(TEXT("Instrumento"),TEXT("Recreación"),Cal);
}
void Mapa(Ficha& e)
{
    const auto& d=Datos();
    if(!d.valido){e.Dato(TEXT("TC"),TEXT("Falta king.astra"),Ox);return;}
    const auto& cav=d.partes[0];
    // Superficie endocárdica del promedio por TC. Los focos son referencias anatómicas
    // esquemáticas para las tres áreas descritas por Durrer, no datos de sus siete sujetos.
    const V focos[]={{-.41,.53,1.36},{.93,1.27,-.27},{.91,-.82,-2.71}};
    const double t=Frac(.154*e.T);
    const FQuat rot=FRotator(-5.,-41.+7.*Sin(.34*e.T),-9.).Quaternion();
    auto Mundo=[&](V p){return rot.RotateVector((p-V(1.92,.1,-.45))*1.356);};
    Camino v; v.Reserve(cav.vertices.Num());
    for(const V& p:cav.vertices) v.Add(Mundo(p));
    TArray<int32> iso[4];
    const double radio=e.Frase<2?0.:7.2*Suave((t-.15)/.78);
    for(int32 i=0;i<cav.caras.Num();i+=3)
    {
        const int32 a=cav.caras[i],b=cav.caras[i+1],c=cav.caras[i+2];
        const V media=(cav.vertices[a]+cav.vertices[b]+cav.vertices[c])/3.;
        const double dist=FMath::Min3(V::Dist(media,focos[0]),V::Dist(media,focos[1]),V::Dist(media,focos[2]));
        const int32 k=(e.Frase<2||dist>radio+.285)?0:dist>radio-.21?1:dist>radio-1.16?2:3;
        iso[k].Append({a,b,c});
    }
    constexpr uint32 colores[]={0x804F5A,0xF8D58A,0xDA784C,0x446E87};
    for(int32 k=0;k<4;++k) if(iso[k].Num()>0) e.Malla(v,iso[k],colores[k]);
    for(int32 k=0;k<3;++k)
    {
        const V p=Mundo(focos[k]);
        const V base(k==2?6.63:-6.52,4.81,3.84-3.63*k);
        if(e.Frase<3)
        {
            e.Tubo({base,p},.047,Gris,8);
            for(int32 j=0;j<4;++j) Punto(e,base+(p-base)*(.65+j*.111),.093,Luz);
        }
        Punto(e,p,.197+.102*(1.-Suave(t/.27)),Cal,12);
    }
    e.Rotulo(Mundo(focos[0]),TEXT("Paraseptal alta"),-1,4.43,Cal);
    e.Rotulo(Mundo(focos[1]),TEXT("Tabique medio"),-1,.04,Cal);
    e.Rotulo(Mundo(focos[2]),TEXT("Paraseptal posterior"),1,-3.74,Cal);
    e.Dato(TEXT("Durrer · 1970"),TEXT("7 corazones"));
    e.Dato(TEXT("Inicio VI"),TEXT("0–5 ms"),Cal);
    e.Dato(TEXT("Trayecto"),TEXT("Ilustrativo"));
}
}

void AstraCardio(FAstraEscena& E)
{
    using namespace AstraCardioNativo;
    if(E.Id==TEXT("c_venas")) VenasPulmonares(E);
    else if(E.Id==TEXT("c_pulso")) Pulso(E);
    else if(E.Id==TEXT("c_calcio")) Celula(E);
    else if(E.Id==TEXT("c_mitral")) LadoIzquierdo(E,true,false);
    else if(E.Id==TEXT("c_aorta")) LadoIzquierdo(E,false,false);
    else if(E.Id==TEXT("c_coronarias")) Coronarias(E);
    else if(E.Id==TEXT("c_arterias")) Arterias(E);
    else if(E.Id==TEXT("c_territorios")) Territorios(E);
    else if(E.Id==TEXT("c_fick")) Balance(E);
    else if(E.Id==TEXT("c_retorno")) Retorno(E);
    else if(E.Id==TEXT("c_isquemia")) Isquemia(E);
    else if(E.Id==TEXT("c_estenosis")) LadoIzquierdo(E,false,true);
    else if(E.Id==TEXT("c_congestion")) Congestion(E);
    else if(E.Id==TEXT("c_bloqueo")) Bloqueo(E);
    else if(E.Id==TEXT("c_embolia")) Embolia(E);
    else if(E.Id==TEXT("c_tc")) Tomografia(E);
    else if(E.Id==TEXT("c_resonancia")) Resonancia(E);
    else if(E.Id==TEXT("c_eco")) Doppler(E);
    else if(E.Id==TEXT("c_pet")) Positrones(E);
    else if(E.Id==TEXT("c_electro")) Electro(E);
    else if(E.Id==TEXT("c_cuerda")) Galvanometro(E);
    else if(E.Id==TEXT("c_durrer")) Mapa(E);
}

