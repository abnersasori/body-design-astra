#include "AstraEscena.h"

// Visualizaciones en el mismo viewport. Los diagramas de transporte y
// las secciones microscópicas usan escalas locales. Solo los modelos que
// tienen unidades declaradas se muestran como magnitudes físicas.
namespace AstraNeuroCine
{
using V = FVector;
using S = FAstraEscena;
constexpr double DosPi = 6.283185307179586;
constexpr uint32 Azul=0x71B4EA, Cian=0x77DAD8, Oro=0xEFB75C, Claro=0xE5DFC4, Rojo=0xD24A50;
constexpr uint32 Rosa=0xEB9287, Vino=0x97384B, Lila=0xB797D4, Hueso=0xD6BA91, Verde=0xA9D884;
static double Sat(double X){return FMath::Clamp(X,0.,1.);}
static double Frac(double X){return X-FMath::FloorToDouble(X);}
static double Mezcla(double A,double B,double U){return A+(B-A)*U;}
static double Suave(double X,double A,double B)
{
    const double U=Sat((X-A)/(B-A));
    return U*U*(3.-2.*U);
}
static double Intervalo(double X,double A,double B,double C,double D)
{
    return Suave(X,A,B)*(1.-Suave(X,C,D));
}
static double Plano(const S& E) { return E.Frase+Sat(E.Fase); }
static FString Num(double X,const TCHAR* Unidad,bool Dec=false)
{
    const FString Texto=Dec ? FString::Printf(TEXT("%.1f"),X) : FString::Printf(TEXT("%.0f"),X);
    return Texto.Replace(TEXT("."),TEXT(","))+Unidad;
}
static void Punto(S& E,V Pos,double R,uint32 C,int32 N=8)
{
    if(R>.002)E.Bola(Pos,V(R),C,FRotator::ZeroRotator,N);
}
static void Hilo(S& E,V A,V B,double R,uint32 C,int32 N=8)
{
    if(R>.002 && (A-B).SizeSquared()>1.e-7) E.Tubo({A,B},R,C,N);
}
static void Flecha(S& E,V A,V B,double R,uint32 C)
{
    if((A-B).SizeSquared()<R*R*4.)return;
    const V U=(B-A).GetSafeNormal();
    const V D(-U.Z,0,U.X);
    Hilo(E,A,B,R,C);
    E.Tubo({B-U*(5.*R)+D*(3.*R),B,B-U*(5.*R)-D*(3.*R)},R,C,7);
}
static void Curva(S& E,V A,V B,V C,double R,uint32 Tinte,int32 Pasos=16)
{
    TArray<V> P;P.Reserve(Pasos+1);
    for(int32 I=0;I<=Pasos;I++)
    {
        const double U=double(I)/Pasos;
        P.Add(A*((1-U)*(1-U))+B*(2*U*(1-U))+C*(U*U));
    }
    E.Tubo(P,R,Tinte,8);
}
static void Anillo(S& E,V C,V A,V B,double R,uint32 Color,int32 N=20)
{
    TArray<V> P;P.Reserve(N+1);
    for(int32 I=0;I<=N;I++)
    {
        const double U=DosPi*I/N;
        P.Add(C+A*FMath::Cos(U)+B*FMath::Sin(U));
    }
    E.Tubo(P,R,Color,7);
}
static void Corteza(S& E)
{
    const double Q=Plano(E);
    const bool Profundo=Q>1.56 && Q<2.84;
    const double Cerca=Intervalo(Q,1.35,2.12,2.65,3.3);
    const double Posterior=Suave(Q,3.36,4.62);
    TArray<int32> Piezas{1815,1818,1821,1823,1828,1831,1832,1835,1836,1837,1842,1843};
    if(!Profundo) Piezas.Append({1813,1817,1822,1844,1846,1848,1850,1852,1854,1858,1861,1892,1894,1896,1898,1900});
    E.Anatomia(Piezas,V(3.2-Cerca,-2.37-1.63*Posterior,76.28-.83*Posterior+.86*Cerca),
        53.2-20.6*Cerca+.32*Posterior,-187.-21.*E.U,10.1-6.3*Posterior);
    if(Profundo)
    {
        E.Rotulo(V(1.16,-1.99,77.39),TEXT("Tálamo"),-1,3.14,Oro);
        E.Rotulo(V(1.81,-.83,78.11),TEXT("Cápsula interna"),1,1.78,Cian);
        E.Rotulo(V(1.01,-2.04,73.7),TEXT("Puente"),-1,-3.77,Rosa);
    }
    else
    {
        E.Rotulo(V(4.73,-2.75,81.84),TEXT("Giro precentral"),-1,4.2,Oro);
        E.Rotulo(V(4.49,-4.6,81.45),TEXT("Giro poscentral"),1,4.17,Cian);
        E.Rotulo(V(2.61,-5.97,73.42),TEXT("Cerebelo"),1,-3.61,Rosa);
        E.Rotulo(V(.98,-2.03,73.63),TEXT("Tronco cerebral"),-1,-4.09,Claro);
    }
    E.Dato(TEXT("Capa"),Profundo ? TEXT("Estructuras profundas") : TEXT("Hemisferio izquierdo"),Claro);
    E.Dato(TEXT("Oferta cerebral"),Num(E.Flujo.OfertaCerebro,TEXT(" ml O₂/min")),Cian);
    E.Dato(TEXT("Consumo"),Num(E.Flujo.VO2Cerebro,TEXT(" ml O₂/min")),Oro);
}
// Las láminas se abren por delante para dejar el interior visible.
static void Lamina(S& E,double X0,double X1,double Z,double R,double Corte,uint32 Color)
{
    constexpr int32 N=20;
    TArray<V> P;
    TArray<int32> I;
    P.Reserve((N+1)*2);I.Reserve(N*6);
    for(int32 J=0;J<=N;++J)
    {
        const double A=Mezcla(Corte,DosPi-Corte,double(J)/N);
        const double Y=R*FMath::Cos(A), H=Z+R*FMath::Sin(A);
        P.Add(V(X0,Y,H));P.Add(V(X1,Y,H));
        if(J==0)continue;
        const int32 K=J*2;
        I.Append({K-2,K,K+1,K-2,K+1,K-1});
    }
    E.Malla(P,I,Color);
    for(int32 J : {-1,1})
    {
        const V D(0,R*FMath::Cos(Corte),Z+J*R*FMath::Sin(Corte));
        Hilo(E,D+V(X0,0,0),D+V(X1,0,0),.04,Color,6);
    }
}
static double Potencial(double F)
{
    return Intervalo(F,-.035,.058,.082,.19)-.18*Intervalo(F,.15,.225,.249,.356);
}
static void Axon(S& E,bool Lesion)
{
    const double Q=Plano(E);
    const double Perder=Lesion ? Suave(Q,.02,2.86) : 0;
    const double T=Frac(E.T/7.8)*1.38;
    const double Z=1.32;
    // Modelo relativo de propagación nodo a nodo. Menos aislamiento
    // acorta el alcance pasivo y puede llevar la señal bajo el umbral.
    const double Alcance=1.9-1.39*Perder;
    const double Paso=FMath::Exp(-1./Alcance);
    const bool Bloqueo=Paso<.34;
    Hilo(E,V(-10.16,0,Z),V(10.16,0,Z),.76,0xBC785D,18);
    for(int32 I=0;I<4;++I)
    {
        const double X0=(I-2)*4.55+.39, X1=(I-1)*4.55-.39;
        const double Perdida=I==2 ? Perder : 0;
        for(int32 J=0;J<6;++J)
        {
            const double L=.5*(X1-X0)*(1.-Sat(Perdida*(1.06+.089*J)));
            if(L<.041)continue;
            const double X=(X1+X0)*.5;
            Lamina(E,X-L,X+L,Z,.87+.126*J,.66+.044*J,J%2 ? 0xC4AB83 : 0xE8CD92);
        }
        if(Perdida>.2)
        {
            for(int32 H=0;H<8;++H)
            {
                const double F=.24*E.T+.8*H;
                E.Bola(V(X0+.44*H,.53+.24*FMath::Cos(F),Z+(H%2 ? 1.6 : -1.32)*Perder+.16*FMath::Sin(F)),
                    V(.26,.17,.12),Hueso,FRotator(F*19.3,0,0),8);
            }
        }
    }
    for(int32 I=0;I<5;++I)
    {
        const double X=(I-2)*4.55;
        const double Inicio=.093+.164*I+(I>2 ? Perder*.21 : 0.);
        const double U=T-Inicio;
        const bool Pasa=I<3 || !Bloqueo;
        const double Vmem=Pasa ? Potencial(U) : 0.;
        for(int32 J : {-1,1})
        {
            E.Bola(V(X,.36,Z+J*.71),V(.272,.39,.21),Vmem>.42 ? Cian : 0x536B95,FRotator::ZeroRotator,9);
            if(Vmem>.11)
            {
                const double A=Suave(U,-.03,.15);
                Flecha(E,V(X,1.31,Z+J*2.42),V(X,1.31,Z+J*.69),.058,Azul);
                Punto(E,V(X,1.44,Z+J*(2.33-1.93*A)),.17,Azul);
            }
        }
        if(Pasa && U>=0 && U<.17 && I<4)
        {
            const double A=Sat(U/.16);
            const double G=FMath::Exp(-A/(I==2 ? Alcance : 1.9));
            E.Bola(V(X+4.55*A,1.2,Z),V(.81,.22,.31)*G,Cian,FRotator::ZeroRotator,12);
        }
    }
    if(Perder>.31)
    {
        for(int32 I=0;I<4;++I)
        {
            const double A=Frac(E.T*1.1+.25*I);
            const double X=.86+.83*I;
            Punto(E,V(X,.78,Z+(.87+1.42*A)*(I%2 ? 1 : -1)),.163*Perder,Azul);
        }
    }
    // Una traza por nodo sobre una misma escala relativa. La última
    // refleja que al fallar la regeneración ya no se propaga el impulso.
    const double X0=-9.36, L=18.72;
    for(int32 I=0;I<2;++I)
    {
        const double Base=-2.74-I*1.87, Retraso=I==0 ? .26 : .75+Perder*.21;
        const uint32 C=I==0 ? Cian : Bloqueo ? Rosa : Oro;
        TArray<V> P;
        for(int32 H=0;H<=115;H++)
        {
            const double A=H/115.;
            const double Vmem=(I==1 && Bloqueo) ? 0 : Potencial(1.38*A-Retraso);
            P.Add(V(X0+L*A,.43,Base+Vmem*1.33));
        }
        E.Tubo(P,.055,C,6);
        const double Vmem=(I==1 && Bloqueo) ? 0 : Potencial(T-Retraso);
        Punto(E,V(X0+L*T/1.38,.51,Base+Vmem*1.33),.128,C);
    }
    E.Rotulo(V(-6.72,.91,Z+1.2),TEXT("Mielina"),-1,4.58,Hueso);
    E.Rotulo(V(4.55,.7,Z+.65),TEXT("Nodo"),1,4.28,Azul);
    E.Rotulo(V(-7.72,.43,-2.74),TEXT("Antes"),-1,-2.48,Cian);
    E.Rotulo(V(7.6,.43,-4.64),TEXT("Después"),1,-4.69,Bloqueo ? Rosa : Oro);
    E.Dato(TEXT("Cubierta"),Lesion ? TEXT("Pérdida local") : TEXT("Conservada"),Hueso);
    E.Dato(TEXT("Conducción"),Bloqueo ? TEXT("Bloqueada") : Perder>.19 ? TEXT("Más lenta") : TEXT("Saltatoria"),Bloqueo ? Rosa : Cian);
    E.Dato(TEXT("Trazas"),TEXT("Voltaje relativo"),Claro);
}
struct FCorrientes
{
    double Na,K;
};
struct FCompuerta
{
    double A,B;
    double Reposo()const{return A/(A+B);}
    double Evolucion(double Inicial,double Ms)const
    {
        const double Eq=Reposo();
        return Eq+(Inicial-Eq)*FMath::Exp(-(A+B)*Ms);
    }
};
// Hodgkin-Huxley con voltaje absoluto, corriente positiva hacia fuera.
// Escalón −65 a −20 mV a 6,3 °C. Con V fijo, la solución de cada
// compuerta es exponencial y no requiere integrar con el delta del juego.
static FCompuerta PuertaM(double X){return {.1*(X+40.)/(1.-FMath::Exp(-(X+40.)*.1)),4.*FMath::Exp(-(X+65.)/18.)};}
static FCompuerta PuertaH(double X){return {.07*FMath::Exp(-(X+65.)/20.),1./(1.+FMath::Exp(-(X+35.)*.1))};}
static FCompuerta PuertaN(double X){return {.01*(X+55.)/(1.-FMath::Exp(-(X+55.)*.1)),.125*FMath::Exp(-(X+65.)/80.)};}
static FCorrientes Corrientes(double Ms)
{
    constexpr double Inicial=-65.,Final=-20.;
    const double X=PuertaM(Final).Evolucion(PuertaM(Inicial).Reposo(),Ms);
    const double Y=PuertaH(Final).Evolucion(PuertaH(Inicial).Reposo(),Ms);
    const double Z=PuertaN(Final).Evolucion(PuertaN(Inicial).Reposo(),Ms);
    return {120.*X*X*X*Y*(Final-50.),36.*Z*Z*Z*Z*(Final+77.)};
}
static void Voltaje(S& E)
{
    const double Q=Plano(E);
    const double T=9.*Frac(E.T/12.5);
    const V C(-5.36,0,-.62);
    Hilo(E,C-V(4.37,0,0),C+V(4.36,0,0),1.32,0xB4715D,23);
    Hilo(E,C+V(-4.47,.86,0),C+V(4.4,.86,0),.63,0xE8B475,14);
    for(int32 I=0;I<2;++I)
    {
        const double X=-7.43+I*3.98;
        const double Z=I==0 ? .15 : -.27;
        const uint32 Color=I==0 ? Cian : Oro;
        E.Tubo({V(X,-.06,3.87),V(X,1.4,C.Z+Z),V(-8.96+I*2.34,1.56,C.Z+Z),V(-5.44+I*2.47,1.56,C.Z+Z)},.071,Color,7);
        E.Caja(V(X,0,4.12),V(1.16,.55,.74),0x3D5766);
        Hilo(E,V(X-.75,.62,4.12),V(X+.75,.62,4.12),.1,Color);
    }
    E.Tubo({V(-7.43,0,4.9),V(-7.43,0,5.47),V(-3.45,0,5.47),V(-3.45,0,4.9)},.085,Claro,8);
    Flecha(E,V(-6.3,.16,5.47),V(-4.95,.16,5.47),.079,Claro);
    const FCorrientes Act=Corrientes(T);
    for(int32 I=0;I<7;++I)
    {
        const double X=-8.89+I*1.1;
        const bool Entra=I%2==0;
        const double Amp=Entra ? -Act.Na/1500.0 : Act.K/950.0;
        const double A=Frac(E.T*.53+I*.321);
        if(Amp>.055)Punto(E,V(X,1.63,C.Z+(Entra ? 2.78-2.34*A : -.44-2.34*A)),.199*FMath::Sqrt(Amp),Entra ? Cian : Oro);
    }
    const auto Grafica=[](double Ms,double Valor){return V(.41+Ms*1.02,.2,.31+Valor*.00285);};
    Hilo(E,V(.14,0,.31),V(9.86,0,.31),.045,0x596B7D);
    Hilo(E,V(.41,0,-4.44),V(.41,0,3.83),.043,0x596B7D);
    for(int32 I=0;I<=9;++I)
    {
        const V A=Grafica(I,0);
        Hilo(E,A-V(0,0,.087),A+V(0,0,.087),.036,Claro);
    }
    TArray<V> Sodio,Potasio;Sodio.Reserve(126);Potasio.Reserve(126);
    for(int32 I=0;I<=125;++I)
    {
        const double A=9.0*I/125.0;
        const FCorrientes F=Corrientes(A);
        Sodio.Add(Grafica(A,F.Na));Potasio.Add(Grafica(A,F.K));
    }
    E.Tubo(Sodio,.068,Cian,7);E.Tubo(Potasio,.068,Oro,7);
    Hilo(E,Grafica(T,-1420),Grafica(T,1100),.024,0x70808A);
    Punto(E,Grafica(T,Act.Na),.174,Cian);
    Punto(E,Grafica(T,Act.K),.174,Oro);
    E.Tubo({V(.04,.26,4.28),V(.4,.26,4.28),V(.4,.26,5.16),V(9.67,.26,5.16)},.079,Claro,7);
    E.Rotulo(V(-7.43,.45,2.4),TEXT("Voltaje"),-1,2.75,Cian);
    E.Rotulo(C,TEXT("Axón de calamar"),-1,-3.55,Hueso);
    E.Rotulo(Grafica(.76,Corrientes(.76).Na),TEXT("Na⁺ hacia dentro"),1,-3.93,Cian);
    E.Rotulo(Grafica(7.45,Corrientes(7.45).K),TEXT("K⁺ hacia fuera"),1,3.58,Oro);
    E.Dato(TEXT("Escalón"),TEXT("−65 a −20 mV"),Claro);
    E.Dato(TEXT("Tiempo"),Num(T,TEXT(" ms"),true),Cian);
    E.Dato(Q<4.7 ? TEXT("Modelo") : TEXT("Corrientes"),Q<4.7 ? TEXT("Calamar, 6,3 °C") : TEXT("Escala común"),Oro);
}
static void Tractos(S& E)
{
    const double Q=Plano(E),Aparece=Suave(Q,2.74,3.83),Duda=Suave(Q,3.82,4.72);
    for(int32 I=-5;I<=5;++I)
    {
        const double X=1.64*I;
        Hilo(E,V(X-.82,-.74,-4.92),V(X-.82,-.74,4.92),.025,0x30495C,5);
        for(int32 J=-2;J<=2;++J)
        {
            const double Z=J*1.98;
            const double A=FMath::Abs(Z-.435*X), B=FMath::Abs(Z+.435*X);
            const double Peso1=FMath::Exp(-A*A/1.52), Peso2=FMath::Exp(-B*B/1.52);
            const double P=FMath::Max(Peso1,Peso2);
            const double Ambigua=FMath::Min(Peso1,Peso2);
            // Segundo momento de la mezcla de dos orientaciones simétricas.
            const double Angulo=.5*FMath::Atan2(.73*(Peso1-Peso2),.68*(Peso1+Peso2)+1.e-9);
            const V Centro(X,0,Z);
            E.Bola(Centro,V(.29+.61*P,.28,.26+.16*Ambigua),
                Ambigua>.51 ? Lila : P<.25 ? 0x384B62 : Peso1>Peso2 ? 0x368D9A : 0xB67B41,FRotator(Angulo*57.296,0,0),10);
            if(Q<2.7)
            {
                const double U=E.T*.91+I*2.34+J;
                const V W(.18*FMath::Cos(3*U)+.63*P*FMath::Sin(U),0,.14*FMath::Sin(3.7*U));
                Punto(E,Centro+V(0,.53,0)+FRotator(Angulo*57.296,0,0).RotateVector(W),.082,Claro);
            }
        }
    }
    Hilo(E,V(9.02,-.74,-4.92),V(9.02,-.74,4.92),.025,0x30495C,5);
    for(int32 I=0;I<=5;++I)Hilo(E,V(-9.02,-.73,-4.95+1.98*I),V(9.02,-.73,-4.95+1.98*I),.022,0x30495C,5);
    if(Aparece>.02)
    {
        for(int32 J : {-1,1})
        {
            for(int32 H=-1;H<=1;++H)
            {
                TArray<V> P;
                for(int32 I=0;I<=36;++I)
                {
                    const double X=-8.9+17.8*Aparece*I/36.0;
                    const double Z=J*X*.435+H*.21;
                    P.Add(V(X,.66+.15*J,Z));
                }
                E.Tubo(P,.055,J==1 ? Cian : Oro,6);
            }
        }
    }
    if(Duda>.02)
    {
        Anillo(E,V(0,1.03,0),V(1.38,0,0),V(0,0,1.38),.075*Duda,Lila);
        for(int32 I=0;I<17;++I)
        {
            const double X=I*.97-8.1;
            const auto Falso=[](double U){return V(U,1.05,-.435*FMath::Sqrt(.47+U*U)-.32);};
            Hilo(E,Falso(X),Falso(X+.59),.088*Duda,Lila,7);
        }
    }
    E.Rotulo(V(-6.51,.27,3.94),TEXT("Vóxel"),-1,4.77,Claro);
    E.Rotulo(V(6.62,.33,3.64),TEXT("Eje de difusión"),1,4.6,Cian);
    E.Rotulo(V(.1,.58,.08),TEXT("Cruce ambiguo"),-1,-2.62,Lila);
    if(Duda>.2) E.Rotulo(V(5.76,1.08,-2.87),TEXT("Posible error"),1,-4.08,Lila);
    E.Dato(TEXT("Medición"),TEXT("Difusión del agua"),Cian);
    E.Dato(TEXT("Modelo"),TEXT("Tensor por vóxel"),Oro);
    E.Dato(TEXT("Trayectorias"),TEXT("Hipótesis"),Lila);
}

// Ojo izquierdo del atlas. Se quitan las superficies anteriores por
// etapas, conservando una única cámara y el marco de referencia anatómico.
static void Ojo(S& E)
{
    const double Q=Plano(E);
    const double B=Suave(Q,.45,2.73);
    const double Fondo=Suave(Q,2.75,4.15);
    const double Ambos=Suave(Q,3.28,4.45);
    TArray<int32> Ids{1770,1768};
    if(Q<3.64) Ids.Append({466,468,1905});
    if(Q<2.08) Ids.Append({464,467});
    if(Q<1.02) Ids.Add(463);
    if(Q>=4.15) Ids.Append({1833,1879,1786,1788,1925,1927});
    const V C(2.94-2.92*Ambos,5.56+.32*B-1.14*Fondo-2.34*Ambos,73.8+.32*Fondo+.93*Ambos);
    E.Anatomia(Ids,C,11.17-3.22*B+3.84*Fondo+12.64*Ambos,-75.-54.*B+39.*Fondo-6.4*Ambos,3.4+37.*Ambos);
    if(Q<1.02)
    {
        E.Rotulo(V(2.98,6.53,73.78),TEXT("Córnea"),-1,3.03,Cian);
        E.Rotulo(V(3.94,5.67,73.45),TEXT("Esclera"),1,-2.56,Claro);
    }
    else if(Q<2.08)
    {
        // Delimita la apertura de la pupila en una capa de anotación
        // independiente. No modifica ni ocluye la geometría del iris.
        Anillo(E,V(2.978,6.305,73.773),V(.167,0,0),V(0,0,.167),.012,Cian,36);
        Anillo(E,V(2.978,6.305,73.773),V(.613,0,0),V(0,0,.613),.012,Oro,44);
        E.Rotulo(V(2.53,6.19,73.82),TEXT("Iris"),-1,2.45,Oro);
        E.Rotulo(V(2.97,6.23,73.79),TEXT("Pupila"),1,-1.84,Cian);
    }
    else if(Q<3.64)
    {
        E.Rotulo(V(2.96,5.93,73.79),TEXT("Cristalino"),-1,1.25,Claro);
        E.Rotulo(V(3.49,5.91,74.14),TEXT("Fibras de sostén"),1,3.47,Oro);
        E.Rotulo(V(3.2,4.44,73.4),TEXT("Retina"),1,-2.74,Rosa);
    }
    else if(Q<4.15)
    {
        E.Rotulo(V(3.47,4.11,73.84),TEXT("Retina"),1,1.59,Rosa);
        E.Rotulo(V(2.48,3.48,74.06),TEXT("Nervio óptico"),-1,-2.16,Oro);
    }
    else
    {
        E.Rotulo(V(2.96,4.83,73.83),TEXT("Retina izquierda"),1,-3.38,Rosa);
        E.Rotulo(V(1.46,2.3,75.02),TEXT("Nervio óptico"),1,2.19,Oro);
        E.Rotulo(V(-.34,.53,75.98),TEXT("Quiasma"),-1,3.61,Cian);
    }
    E.Dato(TEXT("Nivel"),Q<2.08 ? TEXT("Capa anterior") : Q<3.64 ? TEXT("Enfoque") : TEXT("Vía óptica"),Claro);
    E.Dato(TEXT("Entrada"),TEXT("Luz"),Oro);
    E.Dato(TEXT("Salida"),TEXT("Señal neural"),Cian);
}
static void Baston(S& E)
{
    const double Q=Plano(E);
    const double F=Q<4 ? Q*.25 : Frac((Q-4)*.86);
    const double Activo=Intervalo(F,.29,.67,.89,1);
    const double Cierre=Intervalo(F,.51,.7,.935,1);
    const double Llega=Suave(F,.2,.35);
    const V Eje(-3.61,0,0);
    // Bastón en sección. Los discos se apilan en el segmento externo.
    E.Bola(Eje+V(0,-.28,2.61),V(1.42,.92,2.78),0x574978,FRotator::ZeroRotator,16);
    for(int32 I=0;I<17;++I)
    {
        const double Z=.51+.263*I;
        const bool Captura=I==11 && Activo>.1;
        E.Bola(Eje+V(0,.35,Z),V(1.09,.47,.113),Captura ? Oro : I%2 ? Lila : 0x947ABC,FRotator::ZeroRotator,10);
    }
    E.Bola(Eje+V(0,0,-1.03),V(1.13,.72,1.36),0xB5726D);
    E.Bola(Eje+V(0,.46,-1.3),V(.7,.41,.64),0x724D78);
    Hilo(E,Eje+V(0,0,-2.08),Eje+V(0,0,-3.08),.34,Rosa,10);
    E.Bola(Eje+V(0,0,-3.24),V(1.3,.68,.62),Rosa);
    if(F>.13 && F<.43)
    {
        const V A(-9.65,1.05,5.45);
        const V B=Eje+V(0,1.12,3.41);
        const V Pos=A*(1.-Llega)+B*Llega;
        Hilo(E,A,Pos,.047,Oro);
        Punto(E,Pos,.23,Oro);
    }
    for(int32 I=0;I<6;++I)
    {
        const double Z=.74+.66*I;
        const double Corta=I<5 ? Cierre : .78*Cierre;
        for(int32 J : {-1,1})
            E.Bola(Eje+V(1.37,.21,Z+J*(.174-.094*Corta)),V(.38,.22,.095),Cian,FRotator(J*20*Corta,0,0),8);
        const double D=Frac(E.T*.49+I*.28);
        if(Cierre<.71)
        {
            Punto(E,Eje+V(3.5-2.65*D,.49,Z),.141*(1.-Cierre),Azul,8);
            Punto(E,Eje+V(.97,.89,Z-.14),.086,Verde,7);
        }
    }
    const double Entrega=1.-.85*Cierre;
    for(int32 I=0;I<15;++I)
    {
        const double A=Frac(E.T*.79+.72*I);
        if(I<15.*Entrega)
            Punto(E,Eje+V(.89*FMath::Sin(I*2.84+A*.56),.57,-3.34-1.15*A),.107,Oro);
    }
    Curva(E,Eje+V(-2.56,0,-3.92),Eje+V(0,0,-5.68),Eje+V(2.56,0,-3.92),.172,Azul);
    Hilo(E,Eje+V(0,0,-4.86),Eje+V(0,0,-5.76),.166,Azul);
    // Circuito paralelo que sitúa la sinapsis de la izquierda en la retina.
    for(int32 I=0;I<3;++I)
    {
        const double X=2.11+I*2.46;
        E.Bola(V(X,0,3.56),V(.57,.61,1.36),I==1 ? Lila : 0x927FAB,FRotator::ZeroRotator,12);
        E.Bola(V(X,.18,.07),V(.56,.6,.78),I==1 ? Cian : 0x367B89,FRotator::ZeroRotator,12);
        Hilo(E,V(X,.1,2.48),V(X,.1,.72),.119,Cian);
        Curva(E,V(X,0,-.4),V(X,0,-1.6),V(4.56,0,-2.23),.11,Azul);
    }
    Hilo(E,V(1.42,.41,1.58),V(7.69,.41,1.58),.098,Verde);
    E.Bola(V(4.56,0,-2.46),V(.86,.89,.83),0x6578AA);
    E.Tubo({V(4.56,0,-2.45),V(4.61,0,-4.23),V(5.76,0,-4.98),V(9.48,0,-4.98)},.222,Azul,10);
    if(Cierre>.39)
    {
        const double A=Frac(E.T*.85);
        const V Pos(4.61+4.83*Suave(A,.33,1),.31,-2.46-2.52*Suave(A,0,.47));
        Punto(E,Pos,.28,Verde);
    }
    E.Rotulo(Eje+V(.19,.84,3.38),TEXT("Discos del bastón"),-1,4.49,Lila);
    E.Rotulo(Eje+V(.47,.47,-4.05),TEXT("Glutamato"),-1,-3.34,Oro);
    E.Rotulo(V(6.98,.21,.19),TEXT("Célula bipolar"),1,1.22,Cian);
    E.Rotulo(V(4.56,.68,-2.41),TEXT("Ganglionar"),1,-2.74,Azul);
    E.Dato(TEXT("Luz"),Activo>.26 ? TEXT("Rodopsina activa") : TEXT("Sin estímulo"),Oro);
    E.Dato(TEXT("Canales"),Cierre>.49 ? TEXT("Cerrándose") : TEXT("Abiertos"),Cian);
    E.Dato(TEXT("Glutamato"),Cierre>.49 ? TEXT("Menor liberación") : TEXT("Liberación basal"),Lila);
}
static double PerfilRetina(double X,double Edema)
{
    return 1.91-1.39*FMath::Exp(-X*X/3.72)+2.07*Edema*FMath::Exp(-X*X/8.91);
}
static void Retina(S& E)
{
    const double Q=Plano(E),Edema=Suave(Q,.9,3.4);
    const double Flujo=Frac(.22*E.T);
    // Sección de mácula. El edema cambia el espesor interno de las capas.
    for(int32 I=0;I<8;++I)
    {
        const double A=I/7.;
        TArray<V> P;
        for(int32 J=0;J<=48;++J)
        {
            const double X=Mezcla(-9.53,9.53,J/48.);
            const double Z=Mezcla(-2.75,PerfilRetina(X,Edema),A);
            P.Add(V(X,-.6+.04*I,Z));
        }
        E.Tubo(P,.42,I%2 ? 0xC67365 : 0x995464,8);
    }
    for(int32 I=-18;I<=18;++I)
    {
        const double X=.49*I;
        const double CurvaF=FMath::Exp(-X*X/5.81);
        E.Bola(V(X,.04,-3.48+.38*CurvaF),V(.19,.29,.73-.12*CurvaF),I%2 ? Oro : 0xD09862,
            FRotator(5.53*X*CurvaF,0,0),8);
        for(int32 J=0;J<3;++J)
        {
            const double Y=Mezcla(-2.4,PerfilRetina(X,Edema),.23+.29*J);
            E.Bola(V(X-.074*J,.08,Y),V(.158,.157,.221),0x804963,FRotator::ZeroRotator,7);
        }
    }
    Hilo(E,V(-9.68,-.34,-4.29),V(9.68,-.34,-4.29),.34,Vino,12);
    // La fóvea es avascular. El vaso de origen se ubica lateralmente.
    for(int32 L : {-1,1})
    {
        const auto Vaso=[L,Edema](double U)
        {
            const double X=L*(9.47-6.11*U);
            return V(X,.58,PerfilRetina(X,Edema)-.31+.16*FMath::Sin(U*5.1));
        };
        TArray<V> P;
        for(int32 I=0;I<=22;++I)P.Add(Vaso(I/22.0));
        E.Tubo(P,.261,Vino,9);
        for(int32 J=0;J<6;++J)
        {
            const double U=Frac(Flujo+J/6.);
            E.Hematie(Vaso(L<0 ? U : 1.-U)+V(0,.27,0),.179,.84,FRotator(0,0,65));
        }
    }
    if(Edema>.025)
    {
        for(int32 I=0;I<5;++I)
        {
            const double X=-2.71+I*1.31, Z=I%2 ? -.46 : .93;
            E.Bola(V(X,.47,Z),V(.56+.15*(I%3),.64,.47+.22*(I%2))*Edema,0x395776);
            E.Bola(V(X-.08,.79,Z+.05),V(.42,.48,.33)*Edema,0x527795,FRotator::ZeroRotator,12);
        }
        for(int32 I=0;I<9;++I)
        {
            const double U=Frac(.36*E.T+I*.117);
            const V A(-3.92,.95,1.81);
            const V B(-.49+1.39*FMath::Sin(I*2.71),1.05,.96*FMath::Cos(I*2.07));
            Punto(E,A*(1.-U)+B*U,.124*Edema,Azul);
        }
    }
    E.Rotulo(V(-4.1,.52,1.84),TEXT("Capilar retiniano"),-1,3.97,Rosa);
    E.Rotulo(V(.09,.36,PerfilRetina(0.,Edema)),TEXT("Fóvea"),1,4.38,Oro);
    E.Rotulo(V(-6.47,.26,-3.58),TEXT("Fotorreceptores"),-1,-3.24,Claro);
    if(Edema>.31)E.Rotulo(V(1.32,.83,-.46),TEXT("Líquido en retina"),1,-1.87,Azul);
    E.Dato(TEXT("Región"),TEXT("Mácula"),Oro);
    E.Dato(TEXT("Barrera"),Edema>.14 ? TEXT("Fuga de líquido") : TEXT("Conservada"),Edema>.14 ? Azul : Cian);
    E.Dato(TEXT("Corte"),TEXT("Esquemático"),Claro);
}
static void Optica(S& E)
{
    const double Q=Plano(E);
    const double F=Frac(.27*E.T);
    const double Desp=Suave(Q,2.84,5.95);
    const V Placa(-5.24,0,1.24);
    const V Laser(-9.46,0,1.24);
    const V Espejo(-5.24,0,4.76+.31*FMath::Sin(2.63*E.T));
    const V Detector(-1.36,0,1.24);
    const V Muestra(-5.24,0,-2.76);
    E.Caja(Laser,V(.66,.73,.53),0x4E6A80);
    E.Caja(Placa,V(.12,.65,.78),Cian,FRotator(-45,0,0));
    E.Caja(Espejo,V(.93,.64,.14),Claro);
    E.Caja(Detector,V(.47,.71,.86),0x50768D);
    Hilo(E,Laser,Detector,.058,Oro);
    Hilo(E,Espejo,Muestra,.056,Oro);
    for(int32 J : {-1,1})
    {
        const V Parada=J==1 ? Espejo : Muestra;
        const double Ida=F<.28 ? F/.28 : 1.0;
        const double Recorrido=Intervalo(F,.28,.55,.55,.81);
        const double Regreso=Suave(F,.81,.998);
        const V P=Laser*(1.-Ida)+Placa*Ida+(Parada-Placa)*Recorrido+(Detector-Placa)*Regreso;
        Punto(E,P+V(0,.76,0),.172,J>0 ? Cian : Oro);
    }
    for(int32 H=0;H<4;++H)
    {
        TArray<V> P;
        for(int32 I=0;I<=24;++I)
        {
            const double X=Mezcla(-3.46,3.46,double(I)/24);
            const double Ref=-2.19-.47*H-.86*FMath::Exp(-X*X/1.9)*(1.-H*.21);
            P.Add(V(Placa.X+X,.06,Ref));
        }
        E.Tubo(P,.23,H%2 ? Rosa : Vino,9);
    }
    // B-scan sintético con perfiles de retrodispersión por columna. La
    // depresión foveal se mantiene al reconstruir las columnas vecinas.
    E.Caja(V(5.18,-.53,.04),V(4.76,.26,3.82),0x152434);
    const int32 MaxColumnas=FMath::Clamp(FMath::RoundToInt32(6.+45.*Desp),6,51);
    for(int32 I=0;I<MaxColumnas;++I)
    {
        const double X=(I-25)*.178;
        const double Perfil=PerfilRetina(X*1.43,0.);
        for(int32 J=0;J<30;++J)
        {
            const double Z=-3.51+J*.24;
            const double Fondo=-2.72+.22*FMath::Exp(-X*X/3.);
            const double Prof=(Perfil-Z)/(Perfil-Fondo);
            if(Prof<-.09 || Prof>1.12)continue;
            const double Ruido=.12*FMath::Sin(24.83*X+4.12*Z)*FMath::Cos(2.14*X-10.42*Z);
            const double Reflejo=.14+Ruido+.42*FMath::Exp(-FMath::Square(Prof/.057))+
                .31*FMath::Exp(-FMath::Square((Prof-.24)/.092))+.19*FMath::Exp(-FMath::Square((Prof-.51)/.083))+
                .69*FMath::Exp(-FMath::Square((Prof-.9)/.056))+.38*FMath::Exp(-FMath::Square((Prof-1)/.049));
            const uint32 Brillo=uint32(FMath::RoundToInt32(25.+215.*Sat(Reflejo)));
            E.Caja(V(5.18+X,0,Z),V(.09,.13,.122),Brillo*0x010101u);
        }
    }
    const double X=.73+.178*(MaxColumnas-1);
    Hilo(E,V(X,.37,-3.42),V(X,.37,3.51),.044,Cian);
    if(Q>=5.0)
    {
        TArray<V> Prox,Distal;
        for(int32 I=0;I<MaxColumnas;++I)
        {
            const double Local=(I-25)*.178;
            Prox.Add(V(5.18+Local,.26,PerfilRetina(Local*1.43,0.)));
            Distal.Add(V(5.18+Local,.26,-2.72+.22*FMath::Exp(-Local*Local/3.)));
        }
        E.Tubo(Prox,.041,Cian,6);
        E.Tubo(Distal,.041,Oro,6);
    }
    E.Rotulo(Espejo,TEXT("Referencia"),-1,4.75,Cian);
    E.Rotulo(Muestra,TEXT("Tejido"),-1,-3.4,Rosa);
    E.Rotulo(V(X,.24,2.84),TEXT("Barrido"),1,3.34,Cian);
    if(MaxColumnas>=28) E.Rotulo(V(5.18,.26,.53),TEXT("Fóvea"),1,-1.72,Claro);
    E.Dato(TEXT("Corte OCT"),TEXT("Simulado"),Claro);
    E.Dato(TEXT("Estudio 1995"),TEXT("10 µm axiales"),Cian);
}

// Los tres segmentos pertenecen al mismo volumen axial s0667. Los centros
// y máximos se obtuvieron de TC/volumen.json, en milímetros. Una sola
// traslación y una sola escala conservan sus relaciones espaciales.
// El miembro inferior aparece truncado por el campo de adquisición.
static void Cadera(S& E)
{
    const double Q=Plano(E),Cerca=Suave(Q,4.15,5.71);
    const double K=.039+.037*Cerca;
    const V Origen(91.+15.*Cerca,-25.+12.*Cerca,-210.-29.*Cerca);
    const auto P=[K,Origen](V X){return (X-Origen)*K;};
    E.Tomografia(TEXT("hip_left"),P(V(72.75,-39.75,-202.5)),240.*K,0xB89F84);
    E.Tomografia(TEXT("femur_left"),P(V(124.5,-15.75,-278.25)),124.5*K,0xE8C694);
    if(Q>.83 && Q<3.11)
    {
        E.Tomografia(TEXT("gluteus_medius_left"),P(V(128.25,-33.75,-167.25)),145.5*K,0xBB655B);
        E.Rotulo(P(V(148,2,-165)),TEXT("Glúteo medio"),1,4.6,Rosa);
    }
    const double T=Frac(E.T/3.71);
    const double F=Intervalo(T,.04,.19,.42,.69);
    const V Cabeza=P(V(97.,17.,-239.));
    if(Q>1.45 && Q<5.)
    {
        // Vector orientativo. El dato publicado no corresponde al sujeto
        // de esta TC ni reconstruye un registro temporal de su prótesis.
        const V Entrada=Cabeza+V(-.6-.86*F,1.93,1.28+1.84*F);
        Flecha(E,Entrada,Cabeza+V(0,1.93,.21),.119,Oro);
    }
    E.Rotulo(Cabeza,TEXT("Cabeza femoral"),-1,-1.78,Oro);
    E.Rotulo(P(V(71.,5.,-182.-Cerca*6.)),TEXT("Hueso coxal"),-1,3.8,Hueso);
    E.Rotulo(P(V(138.,6.,-294.)),TEXT("Fémur proximal"),1,-3.51,Claro);
    E.Dato(TEXT("TC de referencia"),TEXT("s0667 · parcial"),Cian);
    if(Q>1.85)
    {
        E.Dato(TEXT("Estudio aparte"),TEXT("4 portadores"),Claro);
        E.Dato(TEXT("Marcha a 4 km/h"),TEXT("238 % del peso"),Oro);
    }
}
static double Superficie(double X,double Retira,double Repone)
{
    return .32+.12*FMath::Sin(1.3*X)-2.27*(Retira-Repone)*FMath::Exp(-X*X/8.21);
}
static void Remodelacion(S& E)
{
    const double Q=Plano(E);
    const double Quita=Suave(Q,2.85,3.96),Rellena=Suave(Q,4.14,5.83);
    TArray<V> P;
    TArray<int32> Tri;
    TArray<V> Super;
    constexpr int32 N=67;
    for(int32 I=0;I<=N;++I)
    {
        const double X=Mezcla(-9.62,9.62,double(I)/N);
        const double Z=Superficie(X,Quita,Rellena);
        P.Add(V(X,.1,-4.8));P.Add(V(X,.1,Z));P.Add(V(X,-1.91,Z+.42));
        Super.Add(V(X,.17,Z));
        if(I>0)
        {
            const int32 K=3*I;
            Tri.Append({K-3,K-2,K+1,K-3,K+1,K,K-2,K-1,K+2,K-2,K+2,K+1});
        }
    }
    E.Malla(P,Tri,0xBD9462);
    E.Tubo(Super,.119,Hueso);
    // Osteocitos y canalículos dentro de la matriz.
    for(int32 I=0;I<13;++I)
    {
        const double X=-8.8+1.47*I;
        const double Z=-3.81+1.65*(I%2)*(.36+.53*FMath::Abs(X)/9.0);
        const V C(X,.42,Z);
        const double Pulsa=Intervalo(Q,.71,1.16,1.89,2.44)*(.47+.44*FMath::Sin(E.T*3.31+X*.61));
        for(int32 J=0;J<8;++J)
        {
            const double A=DosPi*J/8+.24*I;
            const V B(FMath::Cos(A),0,FMath::Sin(A));
            const V W(B.Z,0,-B.X);
            E.Tubo({C,C+B*.52+W*.13,C+B*.94-W*.16},.034,0x795947,6);
        }
        E.Bola(C,V(.52,.29,.24),0x85575B,FRotator(17.*FMath::Sin(double(I)),0,0),8);
        Punto(E,C+V(0,.22,0),.161+Pulsa*.12,Pulsa>.4 ? Cian : 0x664462);
    }
    // Frente multinucleado de resorción, seguido por osteoblastos.
    if(Q<4.81)
    {
        const double X=-6.9*(1.-Suave(Q,2.22,3.08))+7.34*Suave(Q,3.86,4.76);
        const double Z=Superficie(X,Quita,Rellena);
        E.Bola(V(X,.7,Z+1.35),V(2.14,1.02,1.26),0xB56365,FRotator::ZeroRotator,18);
        for(int32 J=-2;J<=2;++J)
            E.Bola(V(X+.62*J,1.63,Z+1.36+.26*FMath::Cos(J*1.7)),V(.34,.2,.29),0x7C486A,FRotator::ZeroRotator,8);
        for(int32 J=-7;J<=7;++J)
        {
            const double B=X+.228*J;
            const double A=Superficie(B,Quita,Rellena);
            E.Tubo({V(B-.07,.82,A+.66),V(B,.86,A+.064),V(B+.088,.87,A+.68)},.076,Rosa,6);
            const double Av=Frac(.7*E.T+.21*J);
            if(Q>2.9 && Q<4.0)
                Punto(E,V(B,.92,A+.39-.86*Av),.086,Oro);
        }
        E.Rotulo(V(X,.85,Z+1.42),TEXT("Osteoclasto"),X<0 ? -1 : 1,3.57,Rosa);
    }
    if(Q>3.86)
    {
        for(int32 J=-5;J<=5;++J)
        {
            const double X=.81*J;
            const double Z=Superficie(X,Quita,Rellena);
            const V C(X,.53,Z+.55+3.1*(1.-Suave(Q,3.89,4.77)));
            E.Bola(C,V(.44,.53,.6),0x528A95,FRotator(6.*FMath::Sin(double(J)),0,0),10);
            Punto(E,C+V(0,.45,.14),.195,0x525572);
            const double Espesor=Rellena*(Superficie(X,0,0)-Superficie(X,1,0));
            if(Espesor>.024)
                E.Caja(V(X,.27,Z-Espesor*.5),V(.4,.11,.5*Espesor),0xDAB675);
        }
        E.Rotulo(V(-1.34,.76,-.57+Rellena*1.33),TEXT("Osteoblastos"),-1,2.6,Cian);
    }
    E.Rotulo(V(-5.81,.41,-3.84),TEXT("Osteocito"),-1,-3.62,Lila);
    E.Rotulo(V(6.67,.24,-1.41),TEXT("Matriz ósea"),1,-1.91,Hueso);
    E.Dato(TEXT("Etapa"),Q<2.8 ? TEXT("Señal mecánica") : Q<4 ? TEXT("Resorción") : TEXT("Formación"),Oro);
    E.Dato(TEXT("Ritmo"),TEXT("Acelerado"),Claro);
}
static V UnionRed(int32 I,int32 J,int32 H,double Offset)
{
    return V(Offset+1.89*I+.18*FMath::Sin(3.65*I+2.4*J+H),
        H*1.52+.21*FMath::Cos(.81*I+J),1.78*J+.25*FMath::Sin(.61*I+1.14*J+H));
}
static void Osteoporosis(S& E)
{
    const double Q=Plano(E),Tiempo=Suave(Q,.12,2.15);
    for(int32 L : {-1,1})
    {
        const double Offset=L*5.13;
        const double FracPerdida=L>0 ? Tiempo : 0.;
        for(int32 H=0;H<=1;++H)
        {
            for(int32 I=-2;I<=2;++I)
                for(int32 J=-2;J<=2;++J)
                {
                    const V A=UnionRed(I,J,H,Offset);
                    const int32 Clave=13*(I+2)+31*(J+2)+H*7;
                    const double R=.242-.109*FracPerdida;
                    const bool Borde=FMath::Abs(I)==2;
                    const auto Barra=[&E,A,FracPerdida,Clave,R](V B,int32 Codigo,bool Expuesta)
                    {
                        const bool Perfora=(Clave+Codigo*11)%7<3 && !Expuesta;
                        const double Corte=Perfora ? Suave(FracPerdida,.27,.97) : 0.;
                        const double Radio=Expuesta ? R*1.47 : R;
                        const uint32 C=Expuesta ? 0xBC945E : Hueso;
                        const V M=(A+B)*.5;
                        if(Corte>.001)
                        {
                            Hilo(E,A,M+(A-M)*(.76*Corte),Radio,C);
                            Hilo(E,B,M+(B-M)*(.76*Corte),Radio,C);
                        }
                        else Hilo(E,A,B,Radio,C);
                    };
                    if(I<2)Barra(UnionRed(I+1,J,H,Offset),1,false);
                    if(J<2)Barra(UnionRed(I,J+1,H,Offset),2,Borde);
                    if(I<2 && J<2 && Clave%2==0)Barra(UnionRed(I+1,J+1,H,Offset),3,false);
                    if(H==0)Barra(UnionRed(I,J,1,Offset),4,false);
                    Punto(E,A,R*1.27,Hueso,7);
                }
        }
        for(int32 I=-1;I<=1;++I)
        {
            const double X=Offset+I*2.68;
            const double Y=5.84+.19*FMath::Sin(E.T*1.84);
            Flecha(E,V(X,1.89,Y),V(X,1.89,4.23),.092,L<0 ? Cian : Oro);
        }
    }
    E.Rotulo(V(-5.17,1.63,1.52),TEXT("Conexiones"),-1,2.65,Cian);
    E.Rotulo(V(5.13,1.66,1.73),TEXT("Menor continuidad"),1,2.73,Oro);
    E.Rotulo(V(8.83,1.61,-2.57),TEXT("Corteza más fina"),1,-3.26,Hueso);
    E.Dato(TEXT("Comparación"),TEXT("Igual carga"),Claro);
    E.Dato(TEXT("Red derecha"),TEXT("Pérdida de hueso"),Oro);
    E.Dato(TEXT("Riesgo individual"),TEXT("Sin estimar"),Rosa);
}
static void Densitometria(S& E)
{
    const double Q=Plano(E);
    const double F=Frac(E.T/6.4);
    const bool Alta=F>.5;
    const uint32 C=Alta ? Cian : Oro;
    const double Arriba=Suave(Q,3.16,4.56);
    // Fantomas idealizados con el mismo trayecto de material para
    // cada rayo. Los coeficientes son demostrativos, sin dosimetría.
    for(int32 Par : {-1,1})
    {
        const double X=Par*5.22;
        const double D=Par<0 ? 0. : Arriba;
        E.Caja(V(X,0,5.1),V(3.62,.73,.32),0x48697D);
        E.Caja(V(X,0,-3.62),V(3.62,.82,.23),0x475E70);
        for(int32 I=-3;I<=3;++I)
        {
            const double Local=X+I*.93;
            const double H=.58+.38*FMath::Cos(I*.61);
            const double Franja=(I%2 ? -1. : 1.)*1.22*D;
            const double Mitad=H*.5;
            for(int32 L : {-1,1})
            {
                const double Separacion=.51*H+D*.63;
                E.Caja(V(Local,0,Franja*.34+L*Separacion),V(.391,.61,Mitad),Hueso);
            }
            E.Caja(V(Local,-.74,.1),V(.448,.09,2.91),0x7F4651);
            const double Transmision=FMath::Exp(-(Alta ? .23 : .46)*(2.*H)-(Alta ? .06 : .1)*(5.82-2.*H));
            Hilo(E,V(Local,.84,4.79),V(Local,.84,3.11),.079,C);
            Hilo(E,V(Local,.84,3.07),V(Local,.84,-3.25),.036+.039*Transmision,C);
            const double U=Frac(F*2.0+.09*I);
            Punto(E,V(Local,.95,4.79-8.04*U),.14*(1.-U*(1.-Transmision)),C);
            const double Tono=.18+1.34*Transmision;
            E.Caja(V(Local,.1,-4.02-Tono*.5),V(.35,.37,Tono*.5),C);
        }
        E.Rotulo(V(X,.5,.52),Par<0 ? TEXT("Juntas") : TEXT("Separadas"),Par,1.56,Hueso);
        E.Rotulo(V(X,.1,-4.53),TEXT("Misma transmisión"),Par,-4.67,C);
    }
    E.Dato(TEXT("Haz"),Alta ? TEXT("Mayor energía") : TEXT("Menor energía"),C);
    E.Dato(TEXT("Densidad areal"),TEXT("g/cm²"),Claro);
    E.Dato(TEXT("Ejemplo"),TEXT("Proyección ideal"),Rosa);
}
// Volumen artificial con una conexión más fina. El análisis de los
// 18 fémures se cita como estudio publicado, sin atribuirle esta malla.
static double Densidad(int32 I,int32 J,int32 H)
{
    const double X=I+.16*FMath::Sin(J*.84+H*.9);
    const double Y=J+.24*FMath::Cos(H*.57+I*.82);
    const double Z=H+.15*FMath::Sin(I*.52+J*1.5);
    const double Diagonal=FMath::Min(FMath::Abs(X*.63-Z),FMath::Abs(X*.63+Z));
    const double Borde=FMath::Abs(FMath::Abs(X)-6.);
    const double Puente=FMath::Abs(Z);
    const double Eje=FMath::Abs(Y);
    double D=.048+.026*FMath::Sin(I*1.67+J*2.87+H*5.41);
    if(Borde<.61 && Eje<2.6)D=.94;
    if(Diagonal<.58 && FMath::Abs(Eje-1.83)<.78) D=.89;
    if(Puente<.57 && Eje<.74)D=.53+.03*FMath::Sin(I*.75);
    if(FMath::Abs(Z)>3.78 && Eje<2.5)D=.9;
    if(FMath::Abs(X)<.56 && Eje<2.51 && FMath::Abs(Z)>1.1) D=.72;
    return D;
}
static void TomografiaOsea(S& E)
{
    const double Q=Plano(E);
    const double Vol=Suave(Q,.85,2.49);
    const double Umbral=.36+.35*Intervalo(Q,2.39,2.87,3.21,3.71);
    const double Separacion=.32+.61*Intervalo(Q,.84,1.75,2.1,2.8);
    const int32 Corte=FMath::Clamp(FMath::RoundToInt32(4.*FMath::Sin(E.T*.84)), -4,4);
    const double Gira=.16+.27*FMath::Sin(E.T*.31);
    const double C=FMath::Cos(Gira), D=FMath::Sin(Gira);
    for(int32 I=-6;I<=6;++I)
    {
        for(int32 J=-3;J<=3;++J)
        {
            const double Valor=Densidad(I,J,Corte);
            const uint32 G=uint32(36+FMath::RoundToInt32(181.*Valor));
            const uint32 Tono=Q>1.52 && Valor>=Umbral ? Cian : G*0x10101u;
            E.Caja(V(-5.93+I*.58,.02, .58*J+.28),V(.277,.23,.277),Tono);
            for(int32 H=-4;H<=4;++H)
            {
                const double A=Densidad(I,J,H);
                if(A<Umbral || (Vol<.91 && FMath::Abs(H-Corte)>8.5*Vol))continue;
                const double X=.61*I;
                const double Y=.61*J;
                const double Z=H*(.41+Separacion);
                const V Pos(4.78+X*C-Y*D,X*D+Y*C,Z+.23*(X*D+Y*C));
                const uint32 Color=H==Corte && Q<3.7 ? Cian : (FMath::Abs(I)==6 ? 0xB38B5D : Hueso);
                E.Caja(Pos,V(.292,.292,.301),Color,FRotator(0,57.296*Gira,0));
            }
        }
    }
    if(Q>3.17)
    {
        for(int32 I=-1;I<=1;++I)
        {
            const double X=4.74+I*2.7;
            Flecha(E,V(X,1.41,5.15),V(X,1.41,3.71),.088,Oro);
            E.Caja(V(X,1.18,-3.81),V(.65,.82,.12),0x618799);
        }
    }
    E.Rotulo(V(-6.1,.3,.24),TEXT("Corte sintético"),-1,3.19,Cian);
    E.Rotulo(V(5.1,.31,.08),TEXT("Red tridimensional"),1,2.17,Hueso);
    E.Rotulo(V(-5.91,.33,-1.37),TEXT("Vóxeles"),-1,-2.91,Claro);
    E.Dato(TEXT("Plano"),FString::Printf(TEXT("%d de 9"),Corte+5),Cian);
    E.Dato(TEXT("Umbral relativo"),Num(100.*Umbral,TEXT(" %")),Oro);
    E.Dato(TEXT("Estudio citado"),TEXT("18 fémures"),Claro);
}

// Sección de piel. La epidermis carece de vasos propios. Las asas del
// lecho dérmico permanecen bajo el límite basal a todas las escalas.
static double BasePiel(double X)
{
    return .42+.26*FMath::Cos(1.34*X)+.079*FMath::Sin(2.68*X);
}
static double SuperPiel(double X,double Lesion)
{
    return 3.19+.059*FMath::Sin(1.46*X)-1.24*Lesion*FMath::Exp(-X*X/10.4);
}
static void Piel(S& E,double Lesion,bool Calor)
{
    E.Caja(V(0,-1.37,-2.09),V(9.61,.64,2.51),0x99565B);
    for(int32 I=-8;I<=8;++I)
    {
        const double X=I*1.09;
        const double H=BasePiel(X);
        E.Bola(V(X,-.64,H-.52),V(.84,.62,.77),0xC18372,FRotator::ZeroRotator,9);
        E.Bola(V(X,-.31,-4.93+.13*FMath::Cos(2.*I)),V(.76,.56,.68),I%2 ? 0xD49755 : 0xE7B964,FRotator::ZeroRotator,9);
        E.Bola(V(X,-.21,-5.65+.16*FMath::Sin(1.9*I)),V(.71,.59,.58),I%2 ? 0xE3B574 : 0xC39053,FRotator::ZeroRotator,9);
    }
    for(int32 I=0;I<14;++I)
    {
        TArray<V> P;
        for(int32 J=0;J<=36;++J)
        {
            const double X=Mezcla(-9.61,9.61,J/36.);
            const double Z=-.35-.29*I+.13*FMath::Cos(X*1.36+I*2.12)+.151*FMath::Sin(.87*X+I);
            P.Add(V(X,-.58+.12*FMath::Cos(I*.93+X),Z));
        }
        E.Tubo(P,.061,I%2 ? 0xCA9383 : 0xB17672,6);
    }
    for(int32 I=0;I<5;++I)
    {
        for(int32 J=-8;J<=8;++J)
        {
            const double X=J*1.13+(I%2 ? .24 : -.19);
            const double H=BasePiel(X), Z=SuperPiel(X,Lesion);
            const double K=FMath::Exp(-X*X/10.4);
            const double D=Lesion*K;
            if(D>.68 && I>2)continue;
            const V C(X,.07,Mezcla(H,Z,(I+.5)*.2));
            const uint32 Tinte=D>.44 ? 0x80535A : I==0 ? 0xA55D61 : (I%2 ? 0xD9947F : 0xC3756A);
            E.Bola(C,V(.67,.46,.395-.019*I-.11*D),Tinte,FRotator(3.5*FMath::Sin(X),0,0),9);
            if(I<=3)E.Bola(C+V(.056,.39,0),V(.19,.115,.128),D>.44 ? Vino : 0x89546A,FRotator::ZeroRotator,7);
        }
    }
    TArray<V> Limite;
    for(int32 I=0;I<=64;++I)
    {
        const double X=Mezcla(-9.64,9.64,I/64.);
        Limite.Add(V(X,.53,BasePiel(X)));
    }
    E.Tubo(Limite,.072,0xD5A16F,7);
    for(int32 I=0;I<3;++I)
    {
        for(int32 J=-6;J<=6;++J)
        {
            const double X=J*1.46+(I%2 ? .3 : -.26);
            if(Lesion*FMath::Exp(-X*X/12.)>.41 || (Calor && FMath::Abs(X-3.42)<.55))continue;
            const double Z=SuperPiel(X,Lesion)+.21*I+.15;
            E.Bola(V(X,.34,Z),V(.74,.57,.129),I%2 ? 0xD8A465 : 0xEAC09A,FRotator(3.4*FMath::Sin(X*1.42),0,0),8);
        }
    }
}
static void RiegoPiel(S& E,double Dilata,double Fuga)
{
    const double R=.19+.103*Dilata-.05*Fuga;
    const double Vel=(.089+.056*Dilata)*(1.-.47*Fuga);
    for(int32 I=0;I<2;++I)
    {
        const auto Trayecto=[I](double U)
        {
            const double X=-9.53+19.06*U;
            const double Z=-3.41-.66*I+.16*FMath::Cos(.94*X+I);
            return V(X,.52,Z);
        };
        TArray<V> P;
        for(int32 J=0;J<=30;++J)P.Add(Trayecto(J/30.));
        E.Tubo(P,R,I==0 ? Vino : 0x424F88,10);
        for(int32 J=0;J<8;J++)
        {
            const double U=Frac(Vel*E.T+.125*J);
            const V C=Trayecto(I==0 ? U : 1.-U)+V(0,R*.98,0);
            E.Hematie(C,.91*R,I==0 ? E.Flujo.SaO2 : E.Flujo.SvO2,FRotator(0,0,62));
        }
    }
    for(int32 I=-2;I<=2;++I)
    {
        const double X=I*3.91-.14;
        const double H=BasePiel(X)-.46;
        TArray<V> P;
        for(int32 J=0;J<=24;++J)
        {
            const double U=J/24.;
            const double B=Intervalo(U,0,.45,.55,1.);
            P.Add(V(X-.64*FMath::Cos(U*DosPi*.5)+.1*FMath::Sin(13*U),.33,H*B+(-3.42-.65*U)*(1-B)));
        }
        E.Tubo(P,R*.56,I%2 ? 0x78445B : Vino,7);
        for(int32 J=0;J<3;++J)
        {
            const double U=Frac(E.T*Vel*2.51+J/3.+I*.19);
            const double B=Intervalo(U,0,.45,.55,1.);
            const V C(X-.64*FMath::Cos(U*DosPi*.5)+.1*FMath::Sin(13*U),.46,H*B+(-3.42-.65*U)*(1-B));
            Punto(E,C,R*.43,U<.42 ? Rosa : Rojo,7);
        }
    }
}
static void Sudor(S& E,double Intensidad,double Humedad)
{
    TArray<V> P;
    for(int32 I=0;I<=86;I++)
    {
        const double A=DosPi*I/19.2;
        P.Add(V(3.09+1.0*FMath::Cos(A),1.41+.47*FMath::Sin(A),-3.07+.028*I+.18*FMath::Cos(2.0*A)));
    }
    for(int32 I=0;I<=46;I++)
    {
        const double U=I/46.;
        P.Add(V(3.44+.221*FMath::Sin(U*DosPi*3),1.51+.15*FMath::Cos(U*12.),-.47+4.23*U));
    }
    E.Tubo(P,.211,0x4A96A3,9);
    for(int32 J=0;J<9;++J)
    {
        const double U=Frac(E.T*(.19+.076*Intensidad)+J/9.);
        const int32 K=FMath::Clamp(FMath::RoundToInt32(U*(P.Num()-1)),0,P.Num()-1);
        Punto(E,P[K]+V(0,.24,0),.114*Intensidad,Cian);
    }
    const double T=Frac(E.T*.34);
    const double Crece=Mezcla(.15,.86,Suave(T,0,.42));
    const double Evapora=Suave(T,.42,.96);
    const double Radio=Intensidad*Crece*(1.-Evapora*(1.-Humedad));
    const double Cae=Humedad*Suave(T,.54,.99);
    E.Bola(V(3.46+1.31*Cae,1.61+Cae,3.81+.36*Radio-4.18*Cae),V(.81,.67,.59)*Radio,0x6FB9D4,FRotator::ZeroRotator,13);
    for(int32 I=0;I<13;++I)
    {
        const double F=Frac(E.T*.62+I*.25);
        const V C(3.44+(I-6)*.184+F*FMath::Sin(I*1.56),1.64,4.08+1.77*F);
        Punto(E,C,.118*Intensidad*Evapora*(1.-Humedad)*(1.-F),Cian,7);
    }
}
static void Barrera(S& E)
{
    const double Q=Plano(E),Pasa=Suave(Q,1.56,5.81);
    Piel(E,0,false);
    RiegoPiel(E,0,0);
    Sudor(E,0.,0.);
    const V P(-4.42+.24*FMath::Sin(Pasa*7.82),1.04,.58+3.53*Pasa);
    E.Bola(P,V(.42+.32*Pasa,.49,.36-.23*Pasa),Verde,FRotator(7*Pasa,0,0),12);
    if(Pasa<.62)Punto(E,P+V(.04,.44,0),.158*(1.-Pasa),Lila);
    if(Q<3.1)
    {
        for(int32 I=0;I<8;++I)
        {
            const double U=Frac(E.T*.3+I*.407);
            Punto(E,V(-7.54+I*.47+.174*FMath::Sin(U*DosPi),.81,-.73+2.1*U),.103,Claro,7);
        }
    }
    E.Tubo({V(-9.24,.99,-4.53),V(-7.08,.82,-2.24),V(-7.1,.77,-1.07),V(-6.41,.92,.83)},.112,Oro,8);
    E.Tubo({V(-7.1,.77,-1.07),V(-7.97,.88,-.56),V(-8.42,.86,.66)},.072,Oro,8);
    E.Rotulo(V(-7.71,.47,3.6),TEXT("Estrato córneo"),-1,4.89,Hueso);
    E.Rotulo(V(7.86,.45,1.74),TEXT("Epidermis"),1,2.39,Rosa);
    E.Rotulo(V(-7.01,.85,-1.52),TEXT("Dermis"),-1,-2.09,Claro);
    E.Rotulo(V(3.18,1.18,-2.39),TEXT("Glándula"),1,-3.13,Cian);
    E.Dato(TEXT("Célula"),Pasa>.74 ? TEXT("Corneocito") : TEXT("Queratinocito"),Verde);
    E.Dato(TEXT("Vasos"),TEXT("En la dermis"),Rosa);
    E.Dato(TEXT("Renovación"),TEXT("Acelerada"),Claro);
}
static void Calor(S& E)
{
    const double Q=Plano(E);
    const double Solicitud=Sat((E.Flujo.Esfuerzo-1.)*.25);
    const double Ajuste=Suave(Q,1.44,3.25)*(.74+.26*Solicitud);
    const double Humedad=.84*Suave(Q,4.88,5.52);
    Piel(E,0,true);RiegoPiel(E,Ajuste,0.);Sudor(E,Ajuste,Humedad);
    for(int32 I=0;I<7;++I)
    {
        const double U=Frac(E.T*.23+I*.152);
        const double X=-8.4+1.25*I;
        const double Z=-3.14+6.94*U;
        Punto(E,V(X+.21*FMath::Cos(9*U+I),1.91,Z),.126*(.63+.37*Ajuste),Oro,8);
    }
    if(Q>=3.7)
    {
        for(int32 I=0;I<4;++I)
        {
            const double X=-6.14+2.66*I;
            Flecha(E,V(X,1.68,4.06),V(X+.12,1.68,4.45+1.33*(1-Humedad)),.076,Cian);
        }
    }
    E.Rotulo(V(-5.53,.61,-3.16),TEXT("Flujo cutáneo"),-1,-3.38,Rosa);
    E.Rotulo(V(-6.84,1.77,2.18),TEXT("Calor"),-1,2.52,Oro);
    E.Rotulo(V(3.03,1.58,-2.13),TEXT("Glándula ecrina"),1,-2.22,Cian);
    E.Rotulo(V(3.51,1.5,3.91),TEXT("Poro"),1,4.83,Azul);
    E.Dato(TEXT("Esfuerzo"),Num(E.Flujo.Esfuerzo,TEXT(" ×"),true),Oro);
    E.Dato(TEXT("Humedad"),Humedad>.36 ? TEXT("Alta") : TEXT("Moderada"),Azul);
    E.Dato(TEXT("Evaporación"),Humedad>.36 ? TEXT("Limitada") : Ajuste>.44 ? TEXT("Aumentada") : TEXT("Basal"),Cian);
}
static void Quemadura(S& E)
{
    const double Q=Plano(E);
    const double Lesion=Suave(Q,.07,1.57);
    const double Fuga=Suave(Q,1.19,2.97);
    const double Edema=Suave(Q,1.95,4.06);
    Piel(E,Lesion,false);
    RiegoPiel(E,.41*Lesion,Fuga);
    for(int32 I=-6;I<=6;++I)
    {
        const double X=I*.58;
        const double D=Lesion*FMath::Exp(-X*X/12.);
        if(D>.01)
            E.Bola(V(X,.71,2.13-.79*D),V(.5,.42,.79)*D,I%2 ? 0x9A4540 : 0x763940,FRotator(11*FMath::Sin(double(I)),0,0),9);
    }
    if(Fuga>.04)
    {
        for(int32 I=0;I<30;++I)
        {
            const double F=Frac(E.T*.26+I*.147);
            const double L=I%2==0 ? 1. : -1.;
            const V C(L*(.54+F*3.71)+FMath::Sin(I*2.31)*.68,1.1,-2.77+F*2.16+.61*FMath::Sin(F*8.+I));
            Punto(E,C,.142*Fuga,Azul);
        }
    }
    if(Edema>.02)
        for(int32 I=0;I<13;I++)
        {
            const V C(-5.5+.88*I,.1,-1.58+.71*FMath::Cos(I*1.56));
            E.Bola(C,V(.81,.63,.47)*Edema,0x5B7697,FRotator(11.0*FMath::Cos(double(I)),0,0),9);
        }
    E.Rotulo(V(-1.42,.86,1.57),TEXT("Barrera dañada"),-1,4.21,Rosa);
    E.Rotulo(V(6.21,.32,2.63),TEXT("Barrera vecina"),1,4.19,Claro);
    E.Rotulo(V(-3.76,.48,-1.57),TEXT("Edema"),-1,-1.83,Azul);
    E.Rotulo(V(4.83,.47,-3.41),TEXT("Volumen vascular"),1,-3.62,Rosa);
    E.Dato(TEXT("Lesión"),TEXT("Extensa"),Rosa);
    E.Dato(TEXT("Permeabilidad"),Fuga>.31 ? TEXT("Aumentada") : TEXT("Local"),Azul);
    if(Q>=3.51) E.Dato(TEXT("Riesgo"),TEXT("Menor perfusión"),Oro);
}
static uint32 TonoFlujo(double F)
{
    if(F<.19)return 0x42649A;
    if(F<.34)return 0x448EB1;
    if(F<.48)return 0x5BAE9C;
    if(F<.64)return 0xE3BD60;
    if(F<.82)return 0xD68950;
    return 0xBF5048;
}
static void Doppler(S& E)
{
    const double Q=Plano(E);
    const double T=Frac(.139*E.T);
    const double X=-8.98+7.43*T;
    const V Emisor(-8.31,0,4.56),Sensor(-2.08,0,4.48);
    const V Reflexion(X,.27,-.49);
    E.Caja(Emisor,V(1.03,.86,.61),0x4E6A7B);
    E.Caja(Sensor,V(1.05,.84,.59),0x4E6A7B);
    Hilo(E,Emisor,Reflexion,.062,Rosa);
    Hilo(E,Reflexion,Sensor,.069,Cian);
    E.Caja(V(-5.26,-.79,-1.51),V(4.1,.65,2.3),0x99545B);
    for(int32 I=0;I<12;++I)
    {
        const double A=-9.+I*.68;
        E.Bola(V(A,.06,.73),V(.43,.38,.25),I<5 ? Hueso : 0xA7655F,FRotator::ZeroRotator,8);
    }
    for(int32 J=0;J<3;++J)
    {
        const double Z=-.49-1.23*J;
        const double R=.24+.058*J;
        Hilo(E,V(-9.25,.16,Z),V(-1.29,.16,Z),R,Vino);
        for(int32 I=0;I<5;++I)
        {
            const double U=Frac((.227-.047*J)*E.T+I*.2);
            E.Hematie(V(-9.19+7.82*U,.46,Z),.92*R,.84,FRotator(5,0,67));
        }
    }
    for(int32 I=0;I<6;++I)
    {
        const double U=Frac(E.T*1.21+I/6.);
        Punto(E,U<.5 ? Emisor*(1.-2.*U)+Reflexion*(2.*U) : Reflexion*(2.-2.*U)+Sensor*(2.*U-1.),.1,U<.5 ? Rosa : Cian);
    }
    // Mapa ilustrativo relativo. Sin conversión a profundidad de la quemadura.
    const double Barrido=Q<3.01 ? Suave(Q,.62,3.01) : 1.;
    const int32 Columnas=FMath::Clamp(FMath::RoundToInt32(1.+26.*Barrido),1,27);
    E.Caja(V(5.1,-.45,0),V(4.44,.23,3.72),0x213345);
    for(int32 I=0;I<Columnas;++I)
        for(int32 J=0;J<21;++J)
        {
            const double A=(I-13)*.31, B=(J-10)*.337;
            const double Zona=FMath::Square((A-.72*FMath::Sin(B*1.61))/2.25)+FMath::Square(B/1.81);
            const double Ruido=.073*FMath::Sin(I*56.43+J*23.74);
            const double Color=Sat(.81-.76*FMath::Exp(-Zona*.81)+Ruido);
            E.Caja(V(5.1+A,.04,B),V(.151,.148,.164),TonoFlujo(Color));
        }
    const double Progreso=(Q<3.01 ? Barrido : T);
    Hilo(E,V(1.06+8.06*Progreso,.43,-3.52),V(1.06+8.06*Progreso,.43,3.52),.043,Claro);
    for(int32 I=0;I<20;++I)
        E.Caja(V(1.61+.36*I,.1,-4.61),V(.176,.18,.21),TonoFlujo(I/19.));
    E.Rotulo(Emisor,TEXT("Láser"),-1,4.9,Rosa);
    E.Rotulo(V(-6.15,.32,-1.81),TEXT("Glóbulos rojos"),-1,-2.42,Rosa);
    if(Columnas>=14) E.Rotulo(V(5.1,.3,0),TEXT("Menor señal"),1,1.26,Azul);
    if(Columnas>=24) E.Rotulo(V(8.33,.13,-2.64),TEXT("Mayor señal"),1,-3.13,Oro);
    E.Dato(TEXT("Mapa"),TEXT("Flujo relativo"),Cian);
    E.Dato(TEXT("Color"),TEXT("Escala simulada"),Oro);
    E.Dato(TEXT("Profundidad"),TEXT("Sin medir"),Claro);
}
}

void AstraNeuro(FAstraEscena& E)
{
    using namespace AstraNeuroCine;
    if(E.Id==TEXT("n_nervio_corteza")) Corteza(E);
    else if(E.Id==TEXT("n_nervio_mielina")) Axon(E,false);
    else if(E.Id==TEXT("n_nervio_esclerosis")) Axon(E,true);
    else if(E.Id==TEXT("n_nervio_voltaje")) Voltaje(E);
    else if(E.Id==TEXT("n_nervio_difusion")) Tractos(E);
    else if (E.Id==TEXT("n_ojo_capas")) Ojo(E);
    else if (E.Id==TEXT("n_ojo_foton")) Baston(E);
    else if (E.Id==TEXT("n_ojo_edema")) Retina(E);
    else if (E.Id==TEXT("n_ojo_oct")) Optica(E);
    else if (E.Id==TEXT("n_hueso_cadera")) Cadera(E);
    else if (E.Id==TEXT("n_hueso_remodelado")) Remodelacion(E);
    else if (E.Id==TEXT("n_hueso_osteoporosis")) Osteoporosis(E);
    else if (E.Id==TEXT("n_hueso_dxa")) Densitometria(E);
    else if (E.Id==TEXT("n_hueso_tomografia")) TomografiaOsea(E);
    else if (E.Id==TEXT("n_piel_barrera")) Barrera(E);
    else if (E.Id==TEXT("n_piel_calor")) Calor(E);
    else if (E.Id==TEXT("n_piel_quemadura")) Quemadura(E);
    else if (E.Id==TEXT("n_piel_doppler")) Doppler(E);
}
