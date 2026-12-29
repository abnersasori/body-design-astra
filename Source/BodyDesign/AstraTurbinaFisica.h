#pragma once
// Leyes del ejemplo termodinámico y reloj de la animación. Sin estado global o I/O.
#include <cmath>

namespace AstraEnergiaTurbina
{
constexpr double Tau = 6.283185307179586476925286766559;
constexpr double F = 96485.33212331;       // C/mol, carga de un mol de protones
constexpr double R = 8.31446261815324;     // J/(mol K)
constexpr double T = 310.15;               // K
constexpr double NA = 6.02214076e23;
constexpr double Ln10 = 2.302585092994045684;
constexpr double Q = R*T*Ln10/1000.;     // kJ/mol por unidad de pH
constexpr double V = F*1.e-6;              // kJ/mol por mV
inline double Lim(double x,double a=0.,double b=1.){return x<a?a:x>b?b:x;}
inline double Fraccion(double x){return x-std::floor(x);}
inline double Curva(double x,double a,double b)
{
    const double t=Lim((x-a)/(b-a));
    return t*t*(3.-2.*t);
}
inline double Grados(double v)
{
    const double ang=360.*Fraccion(v);
    return ang>359.999999?0.:ang;
}
inline bool Bacteriana(int p){return p==128||(p>=131&&p<=133);}
inline bool Luz(int p){return p==98||p==99;}
inline bool Ensamble(int p){return p>=114&&p<=116;}
inline bool Hidrolisis(int p){return p==131||p==132;}
inline bool Acercamiento(int p){return p>=117&&p<=121;}
inline bool Cabeza(int p){return p>=126&&p<=129;}
inline bool Gradiente(int p){return p>=92&&p<=108&&!Luz(p);}
inline bool Disponible(int p){return p>=92&&p<=135&&(p<109||p>=114);}

struct FGradiente
{
    // Sentido de entrada H+ exterior -> matriz. Delta = matriz menos exterior.
    double pH=.5,mV=-150.;
    double Quimica() const {return -Q*pH;}
    double Electrica() const {return V*mV;}
    double Total() const {return Quimica()+Electrica();}
    double VoltajeNulo() const {return Q*pH/V;}
    double Actividad() const {return std::pow(10.,pH);}
    double Disponible() const {return Total()<0.?-Total():0.;}
    double TrabajoVuelta() const {return Disponible()*8.*1.e24/NA;}  // pN nm
    double ParMedio() const {return TrabajoVuelta()/Tau;}            // pN nm
    int Sentido() const {return Total()<=-.005?1:Total()>=.005?-1:0;}
    void Igualar() {mV=VoltajeNulo();}
    void MoverPH(double frac)
    {
        pH=std::round((Lim(frac)*3.-1.5)*100.)*.01;
    }
    void MoverMV(double frac)
    {
        mV=std::round((-200.+300.*Lim(frac))*10.)*.1;
        if(std::abs(mV-VoltajeNulo())<.70)Igualar();
        else if(std::abs(mV)<.65)mV=0.;
        else if(std::abs(mV+150.)<.65)mV=-150.;
        else if(std::abs(mV-50.)<.65)mV=50.;
    }
    void Caso(int p)
    {
        pH=p==104?0.:.5;
        mV=p==103?0.:p==108?50.:-150.;
        if(p==107)Igualar();
    }
};

struct FToma
{
    double X,Y,Z,Alto,Yaw,Eleva;
};
struct FClave
{
    double T;
    FToma Plano;
};
inline FToma Mezcla(const FToma& a,const FToma& b,double r)
{
    // Interpolación logarítmica del campo al encadenar escalas.
    return {a.X+(b.X-a.X)*r,a.Y+(b.Y-a.Y)*r,a.Z+(b.Z-a.Z)*r,
        a.Alto*std::pow(b.Alto/a.Alto,r),a.Yaw+(b.Yaw-a.Yaw)*r,a.Eleva+(b.Eleva-a.Eleva)*r};
}
inline FToma Camara(int paso,double u)
{
    if(Bacteriana(paso))
    {
        if(paso==128)return {.0,.0,1.,18.4,-90.,78.};
        if(paso==133)return {.0,.0,1.4,18.9,-90.,82.};
        const double q=paso==131?Curva(u,.65,.99):1.;
        return {.0,.0,1.4,18.9+5.1*q,-90.,82.};
    }
    if(Cabeza(paso))
    {
        const double s=paso==126?Curva(u,.0,.55):paso==127?1.-Curva(u,.6,.99):0.;
        return {-.85*s,.0,-10.06,18.7-4.6*s,-90.-8.*s,78.-10.*s};
    }
    if(paso>=134)
    {
        const double a=paso==134?Curva(u,.03,.61):1.;
        const double b=paso==134?0.:Curva(u,.06,.55);
        return {-4.8-3.6*a-2.9*b,.0,-5.8+4.8*a,28.-12.5*a+2.4*b,-87.-5.*a,7.+5.*a};
    }
    if(Luz(paso))
    {
        const double zoom=paso==98?Curva(u,.13,.60):1.-Curva(u,.04,.61);
        return {-3.2-4.8*zoom,.0,-7.+7.*zoom,30.7-15.4*zoom,-87.+6.*zoom,7.+5.*zoom};
    }
    // La aproximación conserva en cuadro la transición F₀ / eje / F₁.
    constexpr FClave pistas[]={
        {92., { .55,0.,-6.8,33.8,-78., 9.}},
        {93., { .45,0.,-3.1,23.8,-86., 6.}},
        {94.6,{ .00,0.,-.8,15.8,-97., 3.}},
        {96.5,{-.65,0.,-.8,16.8,-89., 5.}},
        {98., { .50,0.,-7.,30.6,-81.,13.}},
        {100.,{ .58,0.,-7.,30.7,-81., 9.}},
        {101.,{-.60,0.,-1.8,18.,-90., 7.}},
        {103.,{ .10,0.,-.80,15.8,-99., 4.}},
        {105.,{ .10,0.,-1.4,17.,-89., 6.}},
        {106.,{ .70,0.,-6.9,30.7,-82.,11.}},
        {107.,{ .30,0.,-.90,16.,-89., 5.}},
        {109.,{ .20,0.,-1.1,17.4,-94., 3.}},
        {114.,{ .70,0.,-7.2,36.,-81.,14.}},
        {115.,{1.0,0.,-7.,38.2,-96.,12.}},
        {116.,{1.0,0.,-7.,35.5,-105.,11.}},
        {116.57,{ .3,0.,-6.8,30.3,-93.,8.}},
        {117.,{1.0,0.,-2.7,19.5,-119.,11.}},
        {117.5,{1.95,0.,.0,10.8,-153.,15.}},
        {118.2,{1.96,.0,.0,8.8,-165.,12.}},
        {118.9,{2.0,.1,.0,5.9,-171.,11.}},
        {119.8,{2.0,.15,.0,5.6,-179.,10.}},
        {120.3,{.0,.0,.0,10.4,-123.,73.}},
        {120.71,{.0,.0,.0,10.4,-107.,78.}},
        {121.,{1.85,-.5,.0,8.8,-164.,14.}},
        {121.4,{2.0,-.23,.0,5.25,-186.,11.}},
        {121.87,{2.0,-.1,.0,5.25,-187.,10.}},
        {122.36,{.0,.0,.0,12.1,-90.,83.}},
        {122.91,{.0,.0,.0,12.1,-90.,83.}},
        {123.24,{.65,.0,-7.,30.,-81.,15.}},
        {123.84,{.65,.0,-7.,30.,-87.,12.}},
        {124.19,{.0,.0,.0,10.9,-90.,86.}},
        {124.87,{.0,.0,.0,10.9,-90.,86.}},
        {125.32,{.0,.0,-4.,21.8,-90.,52.}},
        {126.,{.0,.0,-7.,28.,-90.,31.}},
        {130.,{.0,.0,-7.,29.,-90.,34.}},
        {130.22,{.0,.0,-3.3,19.4,-90.,72.}},
        {131.,{.0,.0,-3.3,19.4,-90.,77.}}
    };
    const double t=paso+Lim(u);
    for(unsigned int i=1;i<sizeof(pistas)/sizeof(pistas[0]);++i)
    {
        if(t<=pistas[i].T)return Mezcla(pistas[i-1].Plano,pistas[i].Plano,Curva(t,pistas[i-1].T,pistas[i].T));
    }
    return pistas[0].Plano;
}

inline double UnGiro(double x)
{
    // Tres cambios de sitio por vuelta. Es un reloj de lectura, no una cinética medida.
    if(x<=0.)return 0.;
    if(x>=1.)return 1.;
    const double u=3.*x;
    return (std::floor(u)+.27*Fraccion(u)+.73*Curva(Fraccion(u),.08,.92))/3.;
}
inline double Vueltas(int p,double u,const double* angulos)
{
    u=Lim(u);
    if(p==99)return UnGiro(Curva(u,.14,.95));
    if(p<118)return 0.;
    if(p==118)return Curva(u,.06,.81)/8.;
    if(p==119)return .125;
    if(p==120)return .125+(.991-.125)*Curva(u,.13,.98);
    if(p==121)return .991+.032*Curva(u,.05,.78);
    if(p==122)return 1.023+.977*UnGiro(Curva(u,.28,.96));
    if(p==123)
    {
        double v=0.;
        for(int j=0;j<4;++j)v+=(angulos[j+1]-angulos[j])*Curva(u,.083+.227*j,.194+.227*j);
        return 2.+v/360.;
    }
    if(p==124)return 3.+.125*Curva(u,.36,.68);
    if(p==125)return 3.125+UnGiro(u);
    if(p==126)return 4.125+.875*UnGiro(u);
    if(p==127)return 5.+UnGiro(u);
    if(p==128)return UnGiro(Curva(u,.09,.93));
    if(p==129)return 6.+UnGiro(u);
    if(p==130)return 7.+UnGiro(Curva(u,.15,.98));
    if(p==131)return -UnGiro(Curva(u,.03,.96));
    if(p==132)return -1.-UnGiro(u);
    if(p==133)return UnGiro(Curva(u,.10,.95));
    return double(p-134)+UnGiro(u);
}

inline double FaseSitio(double giro,int sitio,bool inverso)
{
    const double x=giro-double(sitio)/3.;
    return Fraccion((inverso?-x:x)+.0000001);
}
inline int Etapa(double giro,int sitio,bool inverso)
{
    return int(FaseSitio(giro,sitio,inverso)*3.);
}
}
