#include "AstraPantalla.h"

// Evidencia de biopsia duodenal y filtración esplénica. El JPEG original se
// conserva intacto. El encuadre, los rótulos y la geometría docente se dibujan
// por separado. Procedencia en Datos/Astra/placas/ev_visceral_creditos.txt.
// Virta et al. (2020, 2022), Barrett et al. (1992), Qiang et al. (2023).
namespace AstraEvidenciaNativa
{
using V=FVector;
using Ruta=TArray<V>;
using Escena=FAstraEscena;
using Pintor=FAstraPintor;
using Par=FVector2D;
constexpr double Pi=3.14159265358979323846,Tau=2.*Pi;
constexpr uint32 Rosado=0xE49384,Vino=0x8A364C,Verde=0x70E1BB,Ocre=0xFFC16A,
    Cielo=0x75C8F8,Plata=0xAEC2D4,Marfil=0xFFE5C1,Malva=0xE0A2E2,
    Papel=0xF3F7FA,Tinta=0x07111A,Marco=0x112331,Banda=0x162D3E;
double C(double a){return FMath::Cos(a);}
double S(double a){return FMath::Sin(a);}
double Frac(double a){return a-FMath::FloorToDouble(a);}
double Paso(double t,double a,double b){return FMath::SmoothStep(a,b,t);}
double Progreso(const Escena& e,double a,double b){return Paso(e.Frase+e.Fase,a,b);}
double Mezcla(double x,double y,double u){return x+(y-x)*u;}
double Ventana(double u){return Paso(FMath::Min(u,1.-u),.0,.072);}
void Punto(Escena& e,V p,double r,uint32 rgb,int32 n=10)
{
    if(r>.0001)e.Bola(p,V(r),rgb,FRotator::ZeroRotator,n);
}
V Seguir(const Ruta& trazado,double t)
{
    if(trazado.Num()<2)return trazado.IsEmpty()?V::ZeroVector:trazado[0];
    const int32 n=trazado.Num()-1;
    const double s=FMath::Clamp(t,.0,1.)*n;
    const int32 i=FMath::Min(static_cast<int32>(s),n-1);
    const double u=s-i;
    const V a=trazado[FMath::Max(i-1,0)],b=trazado[i],c=trazado[i+1],d=trazado[FMath::Min(n,i+2)];
    return b+.5*u*(c-a+u*(2.*a-5.*b+4.*c-d+u*(3.*(b-c)+d-a)));
}
void Curva(Escena& e,const Ruta& trazado,double r,uint32 rgb,int32 n=24,int32 caras=9)
{
    Ruta puntos;puntos.Reserve(n+1);
    for(int32 i=0;i<=n;++i)puntos.Add(Seguir(trazado,double(i)/n));
    e.Tubo(puntos,r,rgb,caras);
}
void Pista(Escena& e,const Ruta& via,int32 n,double tiempo,double radio,uint32 rgb)
{
    for(int32 k=0;k<n;++k)
    {
        const double q=Frac(tiempo+double(k)/n);
        Punto(e,Seguir(via,q),radio*Ventana(q),rgb,9);
    }
}
void Vaso(Escena& e,const Ruta& via,double r,uint32 tono,uint32 ribete)
{
    // Media pared en corte longitudinal. El frente queda abierto para seguir
    // los marcadores o los hematíes que se desplazan dentro del vaso.
    Ruta v,labio,base;TArray<int32> indices;
    constexpr int32 n=14;
    for(int32 i=0;i<=34;++i)
    {
        const double t=i/34.;
        const V p=Seguir(via,t),dir=Seguir(via,t+.002)-Seguir(via,t-.002);
        const V normal=V(-dir.Z,0.,dir.X).GetSafeNormal();
        labio.Add(p+normal*r);base.Add(p-normal*r);
        for(int32 j=0;j<=n;++j)
        {
            const double a=Pi*j/n;
            v.Add(p+r*(normal*C(a)-V(.0,S(a),.0)));
            const int32 k=v.Num()-1;
            if(i && j)indices.Append({k-n-2,k-1,k,k-n-2,k,k-n-1});
        }
    }
    e.Malla(v,indices,tono);e.Tubo(labio,.115*r,ribete);e.Tubo(base,.115*r,ribete);
}
void Hematies(Escena& e,const Ruta& via,int32 n,double tiempo,double r,double sat)
{
    for(int32 k=0;k<n;++k)
    {
        const double q=Frac(tiempo+double(k)/n);
        const double a=k+q*Tau;
        e.Hematie(Seguir(via,q)+V(.0,.0,.199*S(3.*a)),r*Ventana(q),sat,
                  FRotator(18.*C(a),8.*S(a),66.+14.*S(2.*a)));
    }
}

// Cada malla sintética ocupa un cuadrado de 1 mm de lado. Solo se ajusta
// el área total de la envolvente visible a la figura 4 de Virta et al. 2020.
// El número de crestas y el relieve local NO son mediciones de la biopsia.
// El cálculo discreto suma áreas de triángulos. No se presenta como el mismo
// algoritmo aplicado a los vóxeles del estudio ni como área de microvellosidades.
struct FRelieve
{
    static constexpr int32 N=100;
    TArray<double> Z;
    TArray<int32> Indices;
    double Area=0.;
    int32 Pos(int32 i,int32 j)const{return (N+1)*j+i;}
    explicit FRelieve(bool bajo)
    {
        Z.SetNumUninitialized((N+1)*(N+1));
        Indices.Reserve(6*N*N);
        double minimo=1.e6;
        for(int32 j=0;j<=N;++j)for(int32 i=0;i<=N;++i)
        {
            const double x=double(i)/N,y=double(j)/N;
            double a=.006*C(37.*x+23.*y)*C(26.*y-11.*x)+.007*S(31.*y+8.*x);
            for(int32 k=0;k<20;++k)
            {
                const double u=(k%5+.5+.078*S(k*9.7))/5.;
                const double v=(k/5+.5+.089*C(k*5.1))/4.;
                const double ang=.59*S(k*2.6+.16);
                const double dx=x-u+.012*S(27.*y+2.*k),dy=y-v+.009*C(39.*x+3.*k);
                const double rx=(.084+.011*S(k*2.38))*(bajo?1.18:1.);
                const double ry=(.108+.012*C(k*3.4))*(bajo?1.08:1.);
                const double h=(C(ang)*dx+S(ang)*dy)/rx,l=(C(ang)*dy-S(ang)*dx)/ry;
                const double d=h*h+l*l;
                if(bajo)a+=FMath::Exp(-1.23*d)*(.55+.13*C(k*2.6));
                else a+=FMath::Exp(-1.13*d*d)*(.88+.14*C(k*3.53));
            }
            minimo=FMath::Min(minimo,a);
            Z[Pos(i,j)]=a;
        }
        TArray<double> pendientes;pendientes.Reserve(2*N*N);
        for(int32 j=0;j<N;++j)for(int32 i=0;i<N;++i)
        {
            const int32 a=Pos(i,j),b=a+1,c=Pos(i,j+1),d=c+1;
            Indices.Append({a,b,c,b,d,c});
            pendientes.Add(FMath::Square(N*(Z[b]-Z[a]))+FMath::Square(N*(Z[c]-Z[a])));
            pendientes.Add(FMath::Square(N*(Z[c]-Z[d]))+FMath::Square(N*(Z[b]-Z[d])));
        }
        const auto AreaDe=[&pendientes](double factor)
        {
            double total=0.;
            for(double v:pendientes)total+=FMath::Sqrt(1.+factor*factor*v);
            return total/pendientes.Num();
        };
        const double objetivo=bajo?1.548:5.973;
        double inf=0.,sup=2.;
        for(int32 i=0;i<32;++i)
        {
            const double m=.5*(inf+sup);
            if(AreaDe(m)>objetivo)sup=m;else inf=m;
        }
        const double escala=.5*(inf+sup);
        Area=AreaDe(escala);
        for(double& z:Z)z=(z-minimo)*escala;
    }
    V En(int32 i,int32 j,V pie,double lado)const
    {
        return pie+lado*V(i/double(N)-.5,j/double(N)-.5,Z[Pos(i,j)]);
    }
    void Dibujar(Escena& e,V pie,double lado,uint32 color,int32 limite,double barrido)const
    {
        const int32 m=FMath::Clamp(limite,1,N);
        Ruta v;v.Reserve((m+1)*(N+1));
        for(int32 j=0;j<=m;++j)for(int32 i=0;i<=N;++i)v.Add(En(i,j,pie,lado));
        if(m==N)e.Malla(v,Indices,color);
        else
        {
            TArray<int32> corte;corte.Append(Indices.GetData(),m*N*6);
            e.Malla(v,corte,color);
        }
        // Cuatro paredes laterales, formadas por el propio contorno del corte.
        for(int32 costado=0;costado<4;++costado)
        {
            Ruta borde,pared;TArray<int32> caras;
            const int32 pasos=costado<2?N:m;
            for(int32 k=0;k<=pasos;++k)
            {
                const int32 i=costado<2?k:(costado==2?0:N);
                const int32 j=costado<2?(costado?m:0):k;
                const V punto=En(i,j,pie,lado);
                borde.Add(punto);pared.Add(punto);pared.Add({punto.X,punto.Y,pie.Z-.04*lado});
                const int32 h=2*k;
                if(k)
                {
                    if(costado==1 || costado==2)caras.Append({h-2,h,h-1,h,h+1,h-1});
                    else caras.Append({h-2,h-1,h,h,h-1,h+1});
                }
            }
            const bool frente=costado==1 && m<N;
            e.Malla(pared,caras,frente?0xD68075:0xAE6258);
            if(frente)e.Tubo(borde,.059,Marfil,8);
        }
        const double ancho=lado*m/N;
        e.Caja(pie+V(.0,.5*(ancho-lado),-.053*lado),{.5*lado,.5*ancho,.014*lado},0x934F54);
        if(m<N)
        {
            // Marco del plano virtual. No secciona una imagen plana.
            const double f=pie.Y-.5*lado+ancho;
            const double fondo=pie.Z-.056*lado,alto=pie.Z+.78*lado;
            const double izq=pie.X-.509*lado,der=pie.X+.509*lado;
            e.Tubo({{izq,f,fondo},{izq,f,alto},{der,f,alto},{der,f,fondo},{izq,f,fondo}},.042,Verde,7);
        }
        else
        {
            const int32 jo=FMath::Clamp(static_cast<int32>(barrido*N),0,N);
            Ruta fila;
            for(int32 i=0;i<=N;++i)fila.Add(En(i,jo,pie,lado)+V(.0,.0,.05));
            e.Tubo(fila,.039,Ocre,7);
            const V a=pie+V(-.5*lado,.505*lado,-.092*lado),b=a+V(lado,.0,.0);
            e.Tubo({a,b},.035,Verde,6);
            for(V extremo:{a,b})e.Tubo({extremo-V(.0,.0,.17),extremo+V(.0,.0,.17)},.045,Verde,6);
        }
    }
};
const FRelieve& Muestra(bool baja)
{
    static const FRelieve A(false),B(true);
    return baja?B:A;
}
void Duodeno(Escena& e)
{
    const V foco(6.,0.,-11.);
    const double escala=.055;
    const V d=(V(-7.5,6.75,-33.)-foco)*escala;
    const V g=(V(34.5,16.5,18.75)-foco)*escala;
    e.Anatomia({},{.0,.0,.0},46.-4.*e.Fase,-106.+23.*e.Fase,-3.);
    e.Tomografia(TEXT("duodenum"),d,109.5*escala,0xDCAE74);
    e.Tomografia(TEXT("stomach"),g,160.5*escala,0xB5615B);
    e.Rotulo(d+V(-1.5,.22,-.68),TEXT("Duodeno"),-1,-3.57,Ocre);
    e.Rotulo(g+V(1.61,.0,.38),TEXT("Estómago"),1,3.59,Rosado);
    e.Dato(TEXT("Anatomía"),TEXT("TC · s0667"));
    e.Dato(TEXT("Estructura"),TEXT("Superficie"),Ocre);
    e.Dato(TEXT("Función"),TEXT("Absorción"),Verde);
}
void Biopsia(Escena& e)
{
    e.Anatomia({},{.0,.0,.0},43.,-95.+7.*e.Fase,5.);
    const double baja=Paso(e.Fase,.06,.45),sube=Paso(e.Fase,.69,.96);
    const double toma=Paso(e.Fase,.43,.66);
    const double abre=1.-toma;
    e.Caja({.0,.0,-3.49},{8.9,2.5,.92},0x814D4F);
    e.Caja({.0,.0,-2.49},{8.9,2.5,.21},0xB86260);
    for(int32 fila=0;fila<3;++fila)for(int32 k=-7;k<=7;++k)
    {
        const double x=1.175*k+.19*S(k*1.9+fila);
        const double y=(fila-1.2)*1.48;
        const double alto=(k==0 && fila==2)?2.88:2.08+.54*S(2.04*k-fila);
        const V pie(x,y,-2.38);
        e.Bola(pie+V(.0,.0,.412*alto),{.59,.65,.586*alto},fila==2?0xD78A73:0xB86B62,
               FRotator(5.*S(k+fila),.0,.0),14);
        if(fila==2)
        {
            const Ruta vena={pie+V(-.24,.52,-.16),pie+V(-.235,.61,.45*alto),
                pie+V(-.05,.51,.76*alto),pie+V(.17,.55,.69*alto),pie+V(.23,.58,-.14)};
            Curva(e,vena,.066,0xA74751,17,7);
        }
    }
    // Vista docente de una pinza de biopsia y una muestra de mucosa.
    const V eje(1.13,.0,1.0),normal=V(-eje.Z,.0,eje.X).GetSafeNormal();
    const V pivote=V(1.31,1.18,1.48)+eje*(1.92*(1.-baja)+1.93*sube);
    const V extremo=pivote-eje;
    const V entrada(7.48,.91,6.27);
    Curva(e,{pivote,pivote+.72*eje,entrada},.322,0x758C9D,18,16);
    e.Tubo({pivote,pivote+.67*eje},.409,Plata,16);
    e.Bola(pivote,{.315,.46,.315},0x374C5E,FRotator::ZeroRotator,17);
    for(int32 j:{-1,1})
    {
        const V punta=extremo+j*(.07+.73*abre)*normal;
        const V bisagra=pivote+.17*j*normal;
        const Ruta garra={bisagra,.62*pivote+.38*extremo+j*(.45+.18*abre)*normal,
            .27*pivote+.73*extremo+j*(.48+.48*abre)*normal,punta};
        Curva(e,garra,.127,0xD9E1E5,14,9);
        Punto(e,punta,.139,Plata);
    }
    const double agarre=Paso(toma,.51,.93);
    if(agarre>.01)e.Bola(extremo+.16*eje,{.344*agarre,.29*agarre,.37*agarre},Rosado,FRotator::ZeroRotator,12);
    e.Rotulo(pivote,TEXT("Pinza endoscópica"),1,4.02,Plata);
    e.Rotulo({-4.16,1.3,-1.59},TEXT("Mucosa duodenal"),-1,1.9,Rosado);
    e.Dato(TEXT("Obtención"),TEXT("Biopsia"));
    e.Dato(TEXT("Vista"),TEXT("Esquema ampliado"),Ocre);
}
void Corte(Escena& e)
{
    const int32 fila=18+static_cast<int32>(72.*Paso(e.Fase,.06,.95));
    const V pie(.0,.0,-3.42);
    e.Anatomia({},{.0,.0,.0},46.,-104.+16.*e.Fase,13.);
    Muestra(false).Dibujar(e,pie,10.8,0xBD7E6D,fila,.0);
    const V punto=Muestra(false).En(55,fila,pie,10.8);
    e.Rotulo(punto,TEXT("Contorno del corte"),1,3.68,Marfil);
    e.Rotulo({-5.52,-5.4+10.8*fila/100.,-1.25},TEXT("Plano virtual"),-1,-2.84,Verde);
    e.Dato(TEXT("Sección"),TEXT("Modelo 3D"));
    e.Dato(TEXT("Volumen"),TEXT("Ilustrativo"),Ocre);
}
void Superficies(Escena& e)
{
    const double q=.5-.5*C(Tau*Frac(.097*e.T));
    e.Anatomia({},{.0,.0,.0},47.,-93.+6.*q,18.+5.*q);
    for(int32 j:{-1,1})
    {
        const bool baja=j>0;
        const V pie(5.06*j,.0,-1.68);
        const FRelieve& r=Muestra(baja);
        r.Dibujar(e,pie,7.46,baja?0x7397AC:0x6FB6C7,FRelieve::N,q);
        const V p=r.En(50,44,pie,7.46);
        e.Rotulo(p,baja?TEXT("B · Relieve reducido"):TEXT("A · Vellosidades"),j,baja?2.14:4.0,baja?Plata:Cielo);
        e.Rotulo(pie+V(.0,3.74,-.66),TEXT("1 mm"),j,-4.38,Verde);
    }
    e.Dato(TEXT("Base de cada modelo"),TEXT("1 mm²"),Verde);
    e.Dato(TEXT("A · Área ajustada"),FString::Printf(TEXT("%.3f mm²"),Muestra(false).Area).Replace(TEXT("."),TEXT(",")),Cielo);
    e.Dato(TEXT("B · Área ajustada"),FString::Printf(TEXT("%.3f mm²"),Muestra(true).Area).Replace(TEXT("."),TEXT(",")),Plata);
}


// En el estudio de Barrett los dos trazadores estables recorren vías distintas.
// Los marcadores visuales no son conteos de átomos ni se usan como dosímetro.
void Trazadores(Escena& e)
{
    e.Anatomia({},{.0,.0,.0},43.,-92.,4.);
    const Ruta sangre={{-9.41,.0,-3.17},{-4.88,.0,-2.84},{-.04,.0,-3.14},{4.28,.0,-3.0},{9.35,.0,-3.29}};
    Vaso(e,sangre,1.03,Vino,0xD3736C);
    Hematies(e,sangre,11,.116*e.T,.614,.76);
    for(int32 i=-3;i<=3;++i)
    {
        const double x=-4.51+i*1.12;
        e.Bola({x,-.16,.21},{.656,.64,1.32+.12*C(i*1.8)},0xD9967F,FRotator(3.*i,.0,.0),15);
        e.Bola({x,.42,-.41},{.245,.15,.285},0x955574,FRotator(6.*i,.0,.0),12);
        for(int32 j=-2;j<=2;++j)
        {
            const double xx=x+j*.18,z=1.29+.116*C(i*1.8)-.047*FMath::Abs(j);
            e.Tubo({{xx,.16,z},{xx+.031*S(j+i),.16,z+.56}},.064,0xEDBF8F,7);
        }
    }
    // Ruta venosa de referencia, separada de la superficie absorbente.
    const Ruta iv={{4.48,.0,4.24},{4.21,.0,2.76},{4.35,.0,.58},{4.23,.0,-1.51},{4.61,.0,-2.85}};
    Vaso(e,iv,.827,0x723D56,0xB67781);
    Hematies(e,iv,5,.158*e.T,.444,.71);
    const Ruta oral={{-5.15,.36,4.34},{-4.62,.65,2.36},{-4.56,.78,1.06},
        {-4.65,.78,.04},{-4.68,.71,-1.38},{-4.21,.56,-2.67},{-.0,.69,-3.3},{3.45,.64,-3.38},{8.86,.59,-3.48}};
    const Ruta vena={{4.55,.49,4.31},{4.18,.64,2.69},{4.22,.72,.33},{4.32,.67,-1.26},
        {4.68,.61,-2.81},{6.08,.58,-2.74},{8.92,.57,-2.93}};
    Pista(e,oral,11,.125*e.T,.186,Ocre);
    Pista(e,vena,7,.145*e.T,.186,Verde);
    e.Rotulo({-4.71,.55,2.71},TEXT("Hierro 57 · Vía oral"),-1,4.17,Ocre);
    e.Rotulo({4.27,.62,2.56},TEXT("Hierro 58 · Vía venosa"),1,4.13,Verde);
    e.Rotulo({-6.59,.33,.14},TEXT("Epitelio intestinal"),-1,.13,Rosado);
    e.Rotulo({6.78,.23,-2.98},TEXT("Sangre"),1,-3.83,Rosado);
    e.Dato(TEXT("Trazadores"),TEXT("Isótopos estables"));
    e.Dato(TEXT("Referencia"),TEXT("Vía venosa"),Verde);
    e.Dato(TEXT("Estudio"),TEXT("Barrett · 1992"),Plata);
}
void Espectro(Escena& e)
{
    // Concepto de separación por m/z. No se atribuye al espectrómetro de
    // Barrett un diseño de óptica iónica determinado ni la escala del dibujo.
    const V globulo(-6.95,.0,.0);
    e.Hematie(globulo,2.46,.95,FRotator(5.,0.,64.+9.*C(e.T*.48)));
    constexpr uint32 tonos[]={Plata,Ocre,Verde};
    const double actividad=Progreso(e,14.,14.7);
    for(int32 j=0;j<24;++j)
    {
        const double a=Tau*j/24.+.11*e.T;
        const V ion=globulo+V(1.58*C(a),1.38+.24*S(a),1.48*S(a));
        Punto(e,ion,.131,tonos[j%3],9);
    }
    e.Caja({2.77,-.88,.0},{5.79,.188,4.17},0x203D51);
    e.Caja({2.77,-.65,.0},{5.62,.12,4.01},0x122536);
    for(int32 i=0;i<=8;++i)
    {
        const double z=-3.59+.898*i;
        e.Caja({2.8,-.46,z},{5.24,.013,.009},0x2E4B58);
    }
    for(int32 lado:{-1,1})
    {
        const V a(-1.45,.02,1.62*lado),b(.04,.02,1.62*lado);
        e.Tubo({a,b},.138,0x558394);
        for(double x:{-1.62,.28})e.Caja({x,.0,1.41*lado},{.126,.41,1.02},0x7493A1);
    }
    for(int32 i=0;i<3;++i)
    {
        const double z=(1.-i)*2.68;
        const Ruta haz={{-5.13,.67,.0},{-2.75,.48,.0},{-.84,.28,.0},{.61,.16,z*.07},
            {2.67,.12,z*.51},{4.65,.13,z*.94},{6.96,.13,z}};
        Curva(e,haz,.047,tonos[i],31,6);
        Pista(e,haz,6,.29*e.T+.24*i,.118*actividad,tonos[i]);
        const V d(7.28,.0,z);
        e.Caja(d,{.132,.48,.65},tonos[i]);
        e.Caja(d+V(.236,.0,.0),{.14,.34,.84},0x58778C);
        e.Rotulo(d,FString::Printf(TEXT("Hierro %d"),56+i),1,1.22*z,tonos[i]);
    }
    e.Rotulo(globulo,TEXT("Glóbulo rojo"),-1,3.18,Rosado);
    e.Dato(TEXT("Muestra"),TEXT("Día 14"),Plata);
    e.Dato(TEXT("Separación"),TEXT("Masa / carga"),Verde);
    e.Dato(TEXT("Esquema"),TEXT("Sin escala"),Ocre);
}
void Cocientes(Escena& e)
{
    // Cambio medio de la razón isotópica en eritrocitos respecto al inicio.
    // Valores de Barrett et al., Clin Sci 1992. No son fracciones absorbidas.
    const double u=Progreso(e,16.,16.74);
    const double maximo=.00120;
    const V origen(-6.32,.0,-3.51);
    e.Tubo({origen+V(.0,.0,7.44),origen,origen+V(12.5,.0,.0)},.054,Plata,7);
    for(int32 j=1;j<=6;++j)
    {
        const V p=origen+V(.0,-.34,1.16*j);
        e.Tubo({p,p+V(12.36,.0,.0)},.021,0x506674,5);
    }
    for(int32 i=0;i<2;++i)
    {
        const double x=i?3.03:-2.98;
        const double valor=i?.00035:.00116,sd=i?.00004:.00052;
        const uint32 color=i?Verde:Ocre;
        const double alto=valor*6.96/maximo;
        // La escala visible incluye una desviación estándar en las dos series.
        const double escala=.71;
        const V a(x,.0,-3.51),b=a+V(.0,.0,alto*escala);
        // Las cantidades y sus márgenes son fijos incluso si se pausa. Solo se ilumina el borde.
        e.Caja(a+V(.0,.0,.5*alto*escala),{1.31,.55,.5*alto*escala},color);
        if(u>.004)e.Tubo({b+V(-1.31,.578,.0),b+V(-1.31+2.62*u,.578,.0)},.035,Marfil,7);
        const double margen=sd*6.96/maximo*escala;
        const V lo=b+V(.0,.69,-margen),hi=b+V(.0,.69,margen);
        if(margen>.001)
        {
            e.Tubo({lo,hi},.054,Marfil,8);
            for(V p:{lo,hi})e.Tubo({p-V(.48,.0,.0),p+V(.48,.0,.0)},.058,Marfil,8);
        }
        const int32 lado=i?1:-1;
        e.Rotulo(a,i?TEXT("Hierro 58 / 56"):TEXT("Hierro 57 / 56"),lado,-4.0,color);
        e.Rotulo(hi,i?TEXT("± 0,00004"):TEXT("± 0,00052"),lado,i?1.64:4.03,Marfil);
    }
    e.Dato(TEXT("Media ± desv. estándar"),TEXT("Cambio de razón"),Plata);
    e.Dato(TEXT("57 / 56 · Cambio medio"),TEXT("+0,00116"),Ocre);
    e.Dato(TEXT("58 / 56 · Cambio medio"),TEXT("+0,00035"),Verde);
}
void Intervalo(Escena& e)
{
    // Dos cuadrículas de cien partes muestran los extremos observados en
    // las cinco mujeres. El valor central no se estima a partir de estos datos.
    const double u=Progreso(e,18.,18.5);
    for(int32 j:{-1,1})
    {
        const V centro(4.78*j,.0,.0);
        const int32 limite=j<0?10:34;
        for(int32 i=0;i<100;++i)
        {
            const V base=centro+V((i%10-4.5)*.704,-.12,(i/10-4.5)*.704);
            const bool activo=i<limite;
            const double desfase=.61*i/limite;
            const double h=activo?Paso(u,desfase,desfase+.32):.0;
            e.Caja(base+V(.0,.24*h,.0),{.292,.058+.24*h,.292},activo?Ocre:0x365564);
        }
        e.Rotulo(centro+V(.0,.47,-2.98),j<0?TEXT("Mínimo · 10 %"):TEXT("Máximo · 34 %"),j,-3.69,Ocre);
    }
    e.Dato(TEXT("Participantes"),TEXT("5 mujeres sanas"),Verde);
    e.Dato(TEXT("Dosis oral"),TEXT("Fracción absorbida"),Ocre);
    e.Dato(TEXT("Extremos"),TEXT("10 % – 34 %"),Plata);
}
void Mucosa(Escena& e)
{
    if(e.Frase==0){Duodeno(e);return;}
    if(e.Frase==1){Biopsia(e);return;}
    if(e.Frase<=5){Corte(e);return;}
    if(e.Frase<=10 || e.Frase>=19){Superficies(e);return;}
    if(e.Frase<=13){Trazadores(e);return;}
    if(e.Frase<=15){Espectro(e);return;}
    if(e.Frase<=17){Cocientes(e);return;}
    Intervalo(e);
}


// Bazo. Entrada cordonal al sinusoide, seguida por un ensayo de microcanal.
// La rendija anatómica y la abertura fabricada se muestran a escalas distintas.
void BazoTC(Escena& e)
{
    e.Anatomia({},{.0,.0,.0},45.-4.*e.Fase,-111.+37.*e.Fase,-7.);
    e.Tomografia(TEXT("spleen"),{.0,.0,.0},10.21,0xA24753);
    e.Rotulo({-.37,.14,.56},TEXT("Bazo"),-1,3.77,Rosado);
    e.Dato(TEXT("Anatomía"),TEXT("TC · s0667"));
    e.Dato(TEXT("Escala siguiente"),TEXT("Pulpa roja"),Rosado);
}
void Fagocito(Escena& e,V centro)
{
    e.Bola(centro,{1.56,.86,1.13},0x72B2AC,FRotator(-11.,.0,.0),23);
    for(int32 i=0;i<14;++i)
    {
        const double a=Tau*i/14.;
        const V v(1.23*C(a),.14*S(2.*a),.88*S(a));
        Punto(e,centro+v,.371+.073*C(e.T*1.1+2.*i),0x68ABA2,11);
    }
    e.Bola(centro+V(.01,.72,-.19),{.751,.32,.48},0x77578B,FRotator(-26.,.0,.0),16);
    for(int32 k=0;k<9;++k)
    {
        const double a=k*Tau/9.;
        Punto(e,centro+V(1.04*C(a),.715,.66*S(a)),.112,0xA4D3BA,8);
    }
}
// Las cuadrículas se cierran en la dirección angular. La orientación de
// las caras sigue los vectores tangentes del parámetro longitudinal.
void Tramos(TArray<int32>& caras,int32 filas,int32 anillo,bool invertir)
{
    caras.Reserve(6*filas*anillo);
    for(int32 h=0;h<filas;++h)for(int32 j=0;j<anillo;++j)
    {
        const int32 a=h*anillo+j,b=h*anillo+(j+1)%anillo,c=a+anillo,d=b+anillo;
        if(invertir)caras.Append({a,b,d,a,d,c});
        else caras.Append({a,c,d,a,d,b});
    }
}
void CruceSinusal(Escena& e,double x)
{
    // Forma bilobulada momentánea en una pared esquemática, sin atribuir
    // al capilar humano la longitud ni la geometría del dispositivo.
    Ruta v;TArray<int32> caras;
    constexpr int32 H=64,N=32;
    Tramos(caras,H,N,true);
    const double activo=1.-Paso(FMath::Abs(x),1.36,3.92);
    for(int32 i=0;i<=H;++i)
    {
        const double u=Pi*(i/double(H)-.5),s=S(u),r=C(u);
        const double xx=x+s*(2.31+1.06*activo);
        const double cuello=Paso(FMath::Abs(xx),.63,1.65);
        const double estrecho=Mezcla(.319,2.11,cuello);
        for(int32 j=0;j<N;++j)
        {
            const double a=Tau*j/N;
            const double d=s*s+r*r*S(a)*S(a);
            const double forma=.207+2.003*d-1.123*d*d;
            const double fondo=(1.15*forma+.23*activo)*r*C(a);
            v.Add({xx,fondo,r*S(a)*estrecho});
        }
    }
    e.Malla(v,caras,0xD8534A);
}
void Sinusoide(Escena& e)
{
    e.Anatomia({},{.0,.0,.0},44.,-92.+3.*S(e.T*.21),5.);
    const bool ambiente=e.Frase==1 || e.Frase==17;
    const double u=ambiente?Frac(.123*e.T):e.Frase==3?Paso(e.Fase,.03,.98):.51;
    // Trama de sostén y células fagocíticas de la pulpa roja.
    for(int32 i=0;i<7;++i)
    {
        for(int32 j:{-1,1})
        {
            const double z=-4.7+1.46*i;
            const Ruta fibra={{-9.4,-1.77,z},{-7.24,-1.58,z+.44*j},
                {-4.37,-1.85,z+1.36*j},{-2.26,-1.62,z+.71*j},{-.43,-1.48,z+.23*j}};
            Curva(e,fibra,.082,0x865961,16,6);
        }
    }
    Fagocito(e,{-6.35,-.48,-3.07});
    for(int32 i=0;i<7;++i)
    {
        const double k=Frac(.096*e.T+i*.271);
        const double z=(i%2?-1.:1.)*(2.75+.67*S(Tau*k));
        const V p(-8.71+6.5*k,-.69,z);
        if(p.Z<0. && p.X< -4.68)continue;
        e.Hematie(p,.64,.68,FRotator(18.*S(i+.3*e.T),.0,50.+16.*C(k)));
    }
    // Seno venoso abierto en sección. La parte posterior es visible.
    const Ruta seno={{1.27,-1.34,-4.93},{1.17,-1.34,-2.41},{1.22,-1.34,.0},
                     {1.43,-1.34,2.38},{1.31,-1.34,4.95}};
    for(int32 j=0;j<4;++j)
    {
        Ruta pared;
        for(int32 k=0;k<=23;++k)
        {
            const V p=Seguir(seno,k/23.)+V(1.52*j,-1.29,.0);
            pared.Add(p);
        }
        e.Tubo(pared,.813,0x6F3548,14);
    }
    for(int32 lado:{-1,1})
    {
        e.Bola({.0,.0,lado*2.86},{.722,1.77,2.403},0xBF766B,FRotator::ZeroRotator,30);
        e.Bola({.0,1.55,lado*2.59},{.354,.292,.84},0x88566F,FRotator::ZeroRotator,16);
        e.Tubo({{-.4,.0,4.86*lado},{-.52,.0,2.62*lado},{-.39,.0,.95*lado}},.115,0xCE947A,9);
    }
    const V semieje(6.92,-.4,.0);
    e.Bola(semieje,{.737,1.36,5.12},0xB26B66,FRotator::ZeroRotator,18);
    for(int32 k=0;k<4;++k)
    {
        const double s=Frac(.153*e.T+k*.25);
        e.Hematie({4.41+.44*S(Tau*s),-1.13,4.84-9.68*s},.81*Ventana(s),.74,FRotator(8.,.0,57.+17.*S(k+s*Pi)));
    }
    CruceSinusal(e,Mezcla(-5.29,4.36,u));
    e.Rotulo({-6.32,.54,-3.01},TEXT("Macrófago"),-1,-3.74,Verde);
    e.Rotulo({-5.18,-1.68,2.31},TEXT("Cordón esplénico"),-1,4.12,Rosado);
    e.Rotulo({.0,.69,.38},TEXT("Rendija endotelial"),1,2.3,Marfil);
    e.Rotulo({4.38,-.44,-2.49},TEXT("Sinusoide venoso"),1,-3.46,Rosado);
    e.Dato(TEXT("Pulpa roja"),TEXT("Corte ampliado"));
    e.Dato(TEXT("Tránsito"),TEXT("Esquema sin escala"),Ocre);
}

// Hematíe que atraviesa el S-Chip. Coordenadas en micrómetros.
// Perfil de referencia de Evans y Fung. Para cada fracción de deformación
// se ajusta el semieje longitudinal por bisección y se obtiene el espesor
// imponiendo volumen constante en la malla discreta de 40 x 28 segmentos.
// Tabla generada por deformacion.py. No es un cálculo de presión o tiempo.
void HematieChip(Escena& e,double x,double escala)
{
    constexpr double Longitud[]={
        3.90000000000, 3.93570797695, 3.97103945892, 4.00603475743, 4.04072993374, 4.07515742606,
        4.10934657073, 4.14332400900, 4.17711405153, 4.21073896224, 4.24421921680, 4.27757371031,
        4.31081993100, 4.34397412552, 4.37705142181, 4.41006594775, 4.44303093287, 4.47595880157,
        4.50886122822, 4.54174923035, 4.57463320685, 4.60752300569, 4.64042795789, 4.67335691988,
        4.70631832429, 4.73932019277, 4.77237017401, 4.80547556081, 4.83864333658, 4.87188016693,
        4.90519242934, 4.93858623006, 4.97206741688, 5.00564160026, 5.03931413642, 5.07309017396,
        5.10697462838, 5.14097221605, 5.17508743722, 5.20932460143, 5.24368780637, 5.27818096327,
        5.31280778842, 5.34757179897, 5.38247632561, 5.41752449139, 5.45271923291, 5.48806327488,
        5.52355914712, 5.55920916330, 5.59501541676, 5.63097978472, 5.66710390286, 5.70338917803,
        5.73983675437, 5.77644751752, 5.81322208615, 5.85016077808, 5.88726361026, 5.92453028606,
        5.96196016562, 5.99955224465, 6.03730515442, 6.07521711518, 6.11328591071, 6.15150889256,
        6.18988289954, 6.22840428315, 6.26706882282, 6.30587172592, 6.34480755571, 6.38387022289,
        6.42305290503, 6.46234801700, 6.50174715156, 6.54124101582, 6.58081936347, 6.62047094391,
        6.66018340476, 6.69994322411, 6.73973560454, 6.77954441383, 6.81935203238, 6.85913927695,
        6.89888526928, 6.93856728780, 6.97816063203, 7.01763847847, 7.05697167725, 7.09612858682,
        7.13507486209, 7.17377322139, 7.21218321337, 7.25026093312, 7.28795872973, 7.32522488432,
        7.36200324129, 7.39823281853, 7.43384737941, 7.46877493272, 7.50293720304, 7.53624904593,
        7.56861778689, 7.59994247551, 7.63011307619, 7.65900954851, 7.68650081758, 7.71244362565,
        7.73668120997, 7.75904184091, 7.77933713538, 7.79736014996, 7.81288319435, 7.82565530580,
        7.83539935490, 7.84180866401, 7.84454304520, 7.84322418561, 7.83743011323, 7.82668862874,
        7.81046935595, 7.78817406329, 7.75912468438, 7.72254833835, 7.67755830344, 7.62312932070,
        7.55806496516, 7.48095338065, 7.39010548415
    };
    static_assert(sizeof(Longitud)/sizeof(double)==129);
    constexpr int32 H=28,N=40;
    constexpr double Volumen=92.48010347090027;
    const double u=1.-Paso(FMath::Abs(x),11.5,16.);
    const double k=128.*u;
    const int32 m=FMath::Min(127,static_cast<int32>(k));
    const double a=Mezcla(Longitud[m],Longitud[m+1],k-m);
    const double c=Mezcla(3.9,1.42,u);
    const double b=Volumen/(a*c*Mezcla(1.5590300489033937,2.07923535332551,u));
    Ruta v;TArray<int32> caras;
    v.Reserve((H+1)*N);
    Tramos(caras,H,N,false);
    for(int32 i=0;i<=H;++i)
    {
        const double theta=(double(i)/H-.5)*Pi;
        const double t=C(theta),p=t*t;
        const double espesor=.5*S(theta)*Mezcla(.207+2.003*p-1.123*p*p,1.,u);
        for(int32 j=0;j<N;++j)
        {
            const double ang=Tau*j/N;
            v.Add(escala*V(x+a*t*C(ang),b*espesor,c*t*S(ang)));
        }
    }
    e.Malla(v,caras,0xDB534D);
}
void PasoEnChip(Escena& e)
{
    const bool avanza=e.Frase>=7;
    const double t=avanza?Paso(e.Fase,.0,1.):.0;
    const double x=avanza?Mezcla(-18.67,18.67,t):-17.2;
    const double giro=1.-Progreso(e,6.14,6.96);
    e.Anatomia({},{.0,.0,.0},45.,-90.+12.*giro,2.+11.*giro);
    constexpr double escala=.478;
    // Dimensiones internas de la ranura fabricada en el artículo de Qiang.
    const V r(7.5*escala,2.5*escala,1.5*escala);
    e.Caja({.0,-r.Y-.10,.0},{r.X,.10,r.Z},0x233F51);
    for(int32 lado:{-1,1})
    {
        const double z=(r.Z+1.17)*lado;
        e.Caja({.0,.0,z},{r.X,r.Y,1.17},0x4D8194);
        e.Caja({.0,r.Y+.005,z},{r.X-.149,.05,1.04},0x335971);
        e.Caja({.0,r.Y+.02,lado*r.Z},{r.X,.066,.049},Cielo);
        e.Caja({.0,r.Y+.02,lado*(r.Z+2.29)},{r.X,.066,.049},0x84B5C0);
        for(int32 i=0;i<7;++i)
        {
            const double xx=Mezcla(-r.X+.61,r.X-.61,i/6.);
            e.Caja({xx,r.Y+.07,z},{.015,.019,.82},0x568398);
        }
    }
    HematieChip(e,x,escala);
    if(!avanza)
    {
        const double z=3.61;
        e.Tubo({{-r.X,.0,z},{r.X,.0,z}},.039,Verde,6);
        for(int32 j:{-1,1})e.Tubo({{j*r.X,.0,z-.215},{j*r.X,.0,z+.215}},.046,Verde,7);
        const double xl=r.X+.54;
        e.Tubo({{xl,.0,-r.Z},{xl,.0,r.Z}},.041,Verde,6);
        for(int32 j:{-1,1})e.Tubo({{xl-.135,.0,j*r.Z},{xl+.135,.0,j*r.Z}},.043,Verde,6);
        e.Rotulo({.0,.0,z},TEXT("Longitud · 15 µm"),1,4.42,Verde);
        e.Rotulo({xl,.0,.01},TEXT("Ancho · 3 µm"),1,-1.42,Verde);
        e.Rotulo({r.X,-r.Y,-r.Z},TEXT("Fondo · 5 µm"),-1,-3.95,Cielo);
        e.Rotulo({x*escala,.0,.0},TEXT("Hematíe"),-1,2.96,Rosado);
    }
    else
    {
        e.Rotulo({x*escala,.98,.0},TEXT("Hematíe flexible"),x<.0?-1:1,3.94,Rosado);
        e.Rotulo({.0,.0,-r.Z},TEXT("Microcanal"),x<.0?1:-1,-3.91,Cielo);
    }
    e.Dato(TEXT("Dispositivo"),TEXT("S-Chip"),Cielo);
    e.Dato(TEXT("Deformación"),TEXT("Modelo geométrico"),Ocre);
    e.Dato(TEXT("Tiempo"),TEXT("Cámara lenta"),Plata);
}
void Fila(Escena& e)
{
    const bool bloqueado=e.Frase>=13;
    const double oxigeno=bloqueado?Paso(e.Fase,.28,.89):.0;
    e.Anatomia({},{.0,.0,.0},44.,-91.+3.*e.Fase,8.+4.*e.Fase);
    // Longitud 15, ancho 3 y fondo 5 micrómetros. La distancia entre
    // ranuras, su curvatura y los tiempos de tránsito son ilustrativos.
    constexpr double m=.094;
    constexpr double paso=6.1*m;
    for(int32 j=0;j<33;++j)
    {
        const double x=(j-16.)*paso,z=.022*x*x-.85;
        e.Caja({x,.0,z},{.5*(paso-3.*m),2.5*m,7.5*m},0x6893AC);
        e.Caja({x,.24,z},{.041,.01,7.24*m},0x9AC6D1);
    }
    for(int32 j=0;j<32;++j)
    {
        const double x=(j-15.5)*paso,z=.022*x*x-.85;
        const double u=Frac(.26*e.T+j*.378);
        const double detencion=1.-Paso(oxigeno,.44,.94);
        const bool libera=((j*7)%32)<13;
        const double parada=bloqueado?(libera?detencion:1.):.0;
        const double h=Mezcla(2.71-5.42*u,1.039,parada);
        const double dentro=1.-Paso(FMath::Abs(h),.91,1.43);
        const double r=Mezcla(.216,.103,dentro*(1.-parada));
        const V pos(x,.02,z+h);
        e.Bola(pos,{r,.172,.289+.204*dentro},bloqueado?0xAD4A59:0xE35A53,
               FRotator(5.*parada,.0,.0),10);
        const double zz=z+1.41+.63*Frac(.28*e.T+j*.481);
        if(j%2==1 || bloqueado)e.Hematie({x,.12,zz},.223,.62,FRotator(.0,.0,58.));
    }
    e.Rotulo({-6.72,.09,.0},TEXT("Fila de 32 pasos"),-1,-2.82,Cielo);
    e.Rotulo({6.11,.13,1.42},bloqueado?TEXT("Retención"):TEXT("Entrada de sangre"),1,3.88,Rosado);
    e.Dato(TEXT("Ensayo"),TEXT("Microfluídica"));
    e.Dato(TEXT("Oxígeno"),bloqueado?TEXT("Reoxigenación"):TEXT("Referencia"),Cielo);
    e.Dato(TEXT("Secuencia"),TEXT("Esquema"),Ocre);
}


void HemoglobinaS(Escena& e)
{
    e.Anatomia({},{.0,.0,.0},43.,-91.,3.);
    const double u=Paso(e.Fase,.03,.64);
    const V centro(4.83,.12,-.09);
    const V izquierda(-4.78,.02,-.09);
    // Corte sagital ilustrativo. Las fibras se agrupan en haces al
    // desoxigenarse la hemoglobina S. No se mide una rigidez por la silueta.
    constexpr int32 N=18,H=48;
    Ruta piel,arriba,abajo;TArray<int32> tri;
    auto Centro=[&centro,u](double x)
    {
        return centro+V((3.16+.86*u)*x,.0,u*(3.07*x*x-1.40));
    };
    auto Grosor=[u](double x)
    {
        const double t=FMath::Max(.0,1.-x*x);
        return Mezcla(2.55*FMath::Sqrt(t),1.36*t,u);
    };
    for(int32 i=0;i<=H;++i)
    {
        const double x=i*2./H-1.;
        const double r=Grosor(x);
        const V p=Centro(x);
        for(int32 j=0;j<=N;++j)
        {
            const double a=.5*Pi+Pi*j/N;
            const V q=p+V(.0,.63*r*C(a),r*S(a));
            piel.Add(q);
            if(!j)arriba.Add(q);
            else if(j==N)abajo.Add(q);
            const int32 k=piel.Num()-1;
            if(i && j)tri.Append({k-N-2,k-N-1,k,k-N-2,k,k-1});
        }
    }
    e.Malla(piel,tri,Vino);e.Tubo(arriba,.119,0xCB655B,9);e.Tubo(abajo,.119,0xCB655B,9);
    for(int32 i=0;i<7;++i)
    {
        const double t=.76*(i-3.)/3.;
        Ruta fibra;
        for(int32 j=0;j<=26;++j)
        {
            const double x=(j/13.-1.)*(.34+.51*u);
            const V q=Centro(x)+V(.0,.08*S(13.*x+i+.19*e.T),Grosor(x)*t);
            fibra.Add(q);
            if(j%3==0)
            {
                const double d=1.-u;
                const V libre=q+d*V(.23*S(7.*x+i+e.T),.19*C(2.*x+i),.19*S(31.*x+e.T));
                Punto(e,libre,.128-.07*u,i%2?Ocre:Marfil,8);
            }
        }
        e.Tubo(fibra,.069*u,i%2?Ocre:Marfil,7);
    }
    e.Hematie(izquierda,3.14,.91,FRotator(7.,.0,54.+12.*S(.41*e.T)));
    e.Rotulo(izquierda,TEXT("Hematíe de referencia"),-1,3.77,Rosado);
    e.Rotulo(Centro(.72),TEXT("Hematíe falciforme"),1,3.78,Rosado);
    e.Rotulo(Centro(-.31),TEXT("Hemoglobina S"),1,-3.6,Ocre);
    e.Dato(TEXT("Oxígeno"),TEXT("Disminuido"),Cielo);
    e.Dato(TEXT("Interior"),TEXT("Fibras de Hb S"),Ocre);
    e.Dato(TEXT("Vista"),TEXT("Corte ilustrativo"),Plata);
}
void Bazo(Escena& e)
{
    if(e.Frase==0){BazoTC(e);return;}
    if(e.Frase<=4 || e.Frase>=15){Sinusoide(e);return;}
    if(e.Frase==6 || e.Frase==7){PasoEnChip(e);return;}
    if(e.Frase>=8 && e.Frase<=10){HemoglobinaS(e);return;}
    Fila(e);
}

// Ventanas sobre las láminas completas. Los límites se expresan en un sistema
// de coordenadas de referencia y se convierten al tamaño real de la textura.
// No se remuestrea ni se guarda una imagen nueva al cambiar el encuadre.
struct FCaja
{
    double X,Y,W,H;
};
struct FPanel
{
    Pintor& P;
    FCaja Area;
    double BaseX,BaseY;
    Par Origen{.0,.0},Escala{1.,1.};
    FCaja Imagen{.0,.0,.0,.0};
    FPanel(Pintor& pantalla,FCaja area,double ancho,double alto)
        :P(pantalla),Area(area),BaseX(ancho),BaseY(alto){}
    void Abrir(const FCaja& fuente,const FString& titulo,const FString& pie,uint32 color,bool activo,double altoComun=.0)
    {
        const double x=Area.X,y=Area.Y,w=Area.W,h=Area.H;
        P.Caja(x,y,w,h,Marco);
        P.Caja(x,y,w,3.,activo?color:Banda);
        P.Txt(x+17.,y+13.,titulo,16,activo?color:Papel,true,w-34.);
        const double ancho=(P.A.Foto->GetSizeX()/BaseX)*fuente.W;
        const double alto=(P.A.Foto->GetSizeY()/BaseY)*fuente.H;
        // La lámina de biopsias A y B usa una escala común aunque las ventanas tengan diferente altura.
        const double altoEscala=FMath::Max(alto,altoComun*(P.A.Foto->GetSizeY()/BaseY));
        const double k=FMath::Min((w-28.)/ancho,(h-128.)/altoEscala);
        const double wi=ancho*k,hi=alto*k;
        const double ix=x+.5*(w-wi),iy=y+49.+.5*(h-128.-hi);
        Imagen={ix,iy,wi,hi};
        P.Caja(ix-1.,iy-1.,wi+2.,hi+2.,0x42566B);
        const double ratio=double(P.A.Foto->GetSizeX())/P.A.Foto->GetSizeY();
        const double zoom=FMath::Clamp(P.A.Zoom,1.,5.);
        Escala={wi*zoom/fuente.W,hi*zoom/fuente.H};
        const double dx=.5*wi*(zoom-1.),dy=.5*hi*(zoom-1.);
        const Par pan(FMath::Clamp(P.A.MoverFoto.X,-dx,dx),FMath::Clamp(P.A.MoverFoto.Y,-dy,dy));
        const Par desplazamiento((.5*BaseX-fuente.X-.5*fuente.W)*Escala.X+pan.X,
                                  (.5*BaseY-fuente.Y-.5*fuente.H)*Escala.Y+pan.Y);
        const double aumento=BaseX*Escala.X/FMath::Min(wi,hi*ratio);
        P.Imagen(P.A.PincelFoto,ix,iy,wi,hi,ratio,aumento,desplazamiento);
        Origen={ix+.5*wi-.5*BaseX*Escala.X+desplazamiento.X,iy+.5*hi-.5*BaseY*Escala.Y+desplazamiento.Y};
        P.Parrafo(x+16.,y+h-63.,w-32.,pie,12.,Plata,3,false,false);
    }
    Par En(double x,double y)const{return Origen+Par(x*Escala.X,y*Escala.Y);}
    void Aro(double x,double y,double rx,double ry,uint32 rgb)
    {
        P.L.PushClip(FSlateClippingZone(P.Geo(Imagen.X,Imagen.Y,Imagen.W,Imagen.H)));
        for(int32 j=0;j<48;++j)
        {
            const double a=Tau*j/48.,b=Tau*(j+1.)/48.;
            const Par p=En(x+rx*C(a),y+ry*S(a)),q=En(x+rx*C(b),y+ry*S(b));
            P.Linea2(p.X,p.Y,q.X,q.Y,Tinta,4.,.78f);
            P.Linea2(p.X,p.Y,q.X,q.Y,rgb,2.);
        }
        P.L.PopClip();
    }
};
void Tejido(Pintor& p,FCaja izq,FCaja der)
{
    const auto& e=p.A.E;
    const int32 n=e.Frase;
    const double pulso=1.+.045*S(e.T*2.7);
    if(n<=4)
    {
        FPanel a(p,izq,661.,172.),b(p,der,661.,172.);
        if(n==4)
        {
            a.Abrir({337.,.0,158.,172.},TEXT("C    Corte digital"),TEXT("Microtomografía de la biopsia. Los tonos grises muestran el contraste del tejido."),Cielo,true);
            b.Abrir({502.,.0,159.,172.},TEXT("D    Volumen reconstruido"),TEXT("El marco naranja delimita la región de análisis en el volumen."),Ocre,true);
        }
        else
        {
            a.Abrir({.0,.0,158.,172.},TEXT("A    Corte oblicuo"),TEXT("Las criptas se ven de través. La orientación dificulta medir su profundidad."),Ocre,n==2);
            b.Abrir({169.,.0,158.,172.},TEXT("B    Corte longitudinal"),TEXT("Biopsia teñida con hematoxilina y eosina. Las criptas se ven a lo largo."),Verde,n==3);
            if(n==2)a.Aro(102.,118.,21.*pulso,14.*pulso,Ocre);
            else b.Aro(242.,89.,18.*pulso,59.*pulso,Verde);
        }
    }
    else
    {
        FPanel a(p,izq,708.,601.),b(p,der,708.,601.);
        if(n==6)
        {
            a.Abrir({.0,.0,226.,320.},TEXT("A    Mucosa conservada"),TEXT("Biopsia sin celiaquía. La barra negra mide un milímetro."),Verde,true);
            b.Abrir({.0,340.,226.,261.},TEXT("B    Lesión avanzada"),TEXT("Biopsia con lesión celíaca. Ambas muestras tienen la misma escala."),Rosado,true,320.);
        }
        else
        {
            a.Abrir({242.,.0,466.,312.},TEXT("A    Base de 1 mm²"),TEXT("La superficie azul separada del volumen suma 5,973 mm²."),Cielo,true);
            b.Abrir({242.,330.,466.,271.},TEXT("B    Base de 1 mm²"),TEXT("Con menor relieve, la superficie azul suma 1,548 mm²."),Cielo,true,312.);
        }
    }
}
void DatosEstudio(Pintor& p,const FCaja& area,bool reapertura)
{
    const double x=area.X,y=area.Y,w=area.W,h=area.H;
    p.Caja(x,y,w,h,Marco);
    p.Caja(x,y,w,3.,Verde);
    p.Txt(x+20.,y+18.,reapertura?TEXT("Después del bloqueo"):TEXT("Porcentaje de ranuras abiertas"),16,Papel,true,w-40.);
    const FString a=reapertura?
        TEXT("Cinco ensayos de reoxigenación con glóbulos rojos de personas con anemia falciforme."):
        TEXT("Cada punto es la media de varios ensayos. Las barras muestran la desviación estándar.");
    p.Parrafo(x+20.,y+56.,w-40.,a,12.,Plata,3);
    if(reapertura)
    {
        p.Txt(x+20.,y+.381*h,TEXT("≈ 40 %"),28,Verde,true,w-40.);
        p.Txt(x+20.,y+.381*h+51.,TEXT("de las ranuras se reabrieron"),13,Papel,true,w-40.);
        p.Txt(x+20.,y+.381*h+78.,TEXT("en unos 20 segundos."),13,Papel,true,w-40.);
        p.Parrafo(x+20.,y+.79*h,w-40.,TEXT("La entrada de más células volvió a bloquear parte de las ranuras."),12.,Plata,3);
        return;
    }
    constexpr uint32 tintes[]={0xD2D6DC,0xB3A9FF,0xFF8479};
    const TCHAR* titulos[]={TEXT("AA-Oxy    ·    Control"),TEXT("SS-Oxy    ·    Falciformes"),TEXT("SS-DeOxy    ·    Falciformes")};
    const TCHAR* notas[]={TEXT("Con oxígeno, 7 ensayos"),TEXT("Con oxígeno, 11 ensayos"),TEXT("Con poco oxígeno, 8 ensayos")};
    for(int32 j=0;j<3;++j)
    {
        const double z=y+h*(.313+.192*j);
        p.Caja(x+21.,z,5.,43.,tintes[j]);
        p.Txt(x+36.,z,titulos[j],13,tintes[j],true,w-51.);
        p.Txt(x+36.,z+23.,notas[j],12,Plata,false,w-51.);
    }
    p.Txt(x+20.,y+h-37.,TEXT("Tres de las cinco condiciones del gráfico."),11,Plata,false,w-40.);
}
void FotosDeBazo(Pintor& p,FCaja izq,FCaja der)
{
    const int32 n=p.A.E.Frase;
    FPanel a(p,izq,790.,820.),b(p,der,790.,820.);
    const double pulso=1.+.038*S(p.A.E.T*2.4);
    if(n==8)
    {
        a.Abrir({12.,31.,246.,113.},TEXT("A    Glóbulos de control"),TEXT("A la izquierda, con oxígeno. A la derecha, tras reducirlo. Color añadido por los autores."),Verde,true);
        b.Abrir({12.,146.,246.,115.},TEXT("A    Anemia falciforme"),TEXT("Las flechas negras indican células falciformes con poco oxígeno. Barra de 10 µm."),Rosado,true);
    }
    else if(n==10)
    {
        a.Abrir({.0,286.,394.,241.},TEXT("F    Fila de microcanales"),TEXT("De izquierda a derecha, dispositivo, control y dos condiciones de anemia falciforme."),Cielo,true);
        b.Abrir({395.,316.,124.,211.},TEXT("G    Una ranura ampliada"),TEXT("Arriba, un hematíe en tránsito. Debajo, distintos modos de bloqueo. Barra de 10 µm."),Ocre,true);
    }
    else if(n==11 || n==12 || n==14)
    {
        const bool reapertura=n==14;
        if(reapertura)
        {
            a.Abrir({548.,583.,242.,237.},TEXT("L    Vuelta del oxígeno"),TEXT("La flecha roja indica la reapertura inicial. El eje horizontal marca los segundos."),Verde,true);
            a.Aro(673.,700.,19.*pulso,22.*pulso,Verde);
        }
        else
        {
            a.Abrir({537.,337.,253.,215.},TEXT("K    Cambio durante un minuto"),TEXT("Eje horizontal en segundos. Las líneas discontinuas son ajustes matemáticos."),Cielo,true);
            if(n==12)a.Aro(697.,510.,36.*pulso,14.*pulso,Ocre);
        }
        DatosEstudio(p,der,reapertura);
    }
    else if(n==2)
    {
        a.Abrir({27.,594.,150.,226.},TEXT("H    Pulpa roja humana"),TEXT("Corte de un bazo normal perfundido fuera del cuerpo con glóbulos de control."),Verde,true);
        b.Abrir({27.,594.,150.,170.},TEXT("Detalle    Cordón y sinusoide"),TEXT("La flecha blanca indica el sentido del paso de las células desde el cordón."),Ocre,true);
        b.Aro(74.,614.,17.*pulso,11.*pulso,Ocre);
    }
    else
    {
        a.Abrir({27.,594.,150.,226.},TEXT("H    Glóbulos de control"),TEXT("Bazo perfundido fuera del cuerpo. Barra de 20 µm."),Verde,true);
        b.Abrir({190.,594.,150.,226.},TEXT("I    Mezcla de glóbulos"),TEXT("Hematíes de control y falciformes. Hay congestión y células deformadas. Barra de 10 µm."),Ocre,true);
    }
}
} // namespace AstraEvidenciaNativa

FString AstraLaminaVisceral(const FAstraEscena& E)
{
    if(E.Id==TEXT("v_digestivo_mucosa"))
    {
        if(E.Frase>=2 && E.Frase<=4)return TEXT("ev_visceral_corte");
        if(E.Frase==6 || E.Frase==7)return TEXT("ev_visceral_relieve");
    }
    else if(E.Id==TEXT("v_linfa_filtrado"))
    {
        switch(E.Frase)
        {
            case 2:case 8:case 10:case 11:case 12:case 14:case 15:case 16:
                return TEXT("ev_visceral_bazo");
            default:break;
        }
    }
    return FString();
}
void FAstraPintor::PintarVisceral(double Iz,double T,double An,double B)
{
    using namespace AstraEvidenciaNativa;
    if(!A.Foto.IsValid())return;
    const bool intestino=A.E.Id==TEXT("v_digestivo_mucosa");
    const double y=T+(A.VistaLimpia?113.:58.);
    const double pie=B-36.;
    const double alto=pie-y-9.;
    const double x=Iz+24.,w=An-48.,margen=23.;
    Caja(Iz,T,An,B-T,Tinta);
    if(!A.VerCapas || alto<310. || w<740.)
    {
        const double proporcion=double(A.Foto->GetSizeX())/A.Foto->GetSizeY();
        Imagen(A.PincelFoto,x,y,w,alto,proporcion,A.Zoom,A.MoverFoto);
    }
    else
    {
        const double mitad=(w-margen)*.5;
        const FCaja izq{x,y,mitad,alto},der{x+mitad+margen,y,mitad,alto};
        if(intestino)Tejido(*this,izq,der);
        else FotosDeBazo(*this,izq,der);
    }
    const FString origen=intestino?
        (A.E.Frase<=4?TEXT("Virta y col.    /    Frontiers in Immunology, 2022    /    Fig. 1"):
                      TEXT("Virta y col.    /    Scientific Reports, 2020    /    Fig. 4")):
        TEXT("Qiang y col.    /    PNAS, 2023    /    Fig. 2");
    Txt(x,pie+5.,origen+TEXT("    /    CC BY 4.0    /    ")+(A.VerCapas?TEXT("Paneles ampliados y anotados"):TEXT("Figura original")),10,Plata,false,w,1);
}
void AstraEvidenciaVisceral(FAstraEscena& E)
{
    if(E.Id==TEXT("v_digestivo_mucosa"))AstraEvidenciaNativa::Mucosa(E);
    else if(E.Id==TEXT("v_linfa_filtrado"))AstraEvidenciaNativa::Bazo(E);
}

