#include "AstraCoronariaFocal.h"
#include "AstraVolumen.h"
#include "Misc/FileHelper.h"
#include <cmath>
#include <cstring>

namespace AstraCoronariaFocal
{
namespace Detalle
{
using V=FVector;
constexpr double PiC=3.14159265358979323846;
constexpr double Vuelta=2.*PiC;
constexpr double R=1025.; // micras en la luz ideal de referencia
constexpr double Semiplaca=3095.669490557327;
constexpr double Hombro=.15*Semiplaca;
constexpr double Pico=900.;
constexpr double Esc=.0001; // micras -> cm
constexpr double Ciclo=.8;
constexpr double GiroCorte=-128.;
constexpr double ElevCorte=26.21108203721267;
const V Cero(1.81,1.90,45.04);
const V Uno(5.360598455864271,6.095793648734071,45.03572377678925);
const V Dos(5.279841694154,5.992429707340,44.971148261990);
const V U(.830435162195,-.512858976687,-.217607700740);
const V Ojo(.552354826757,.706981938510,.441679390485);
const V W(-.072674526124,-.486982760119,.870382791994);
inline double Menor(double A,double B){return A<B?A:B;}
inline double Mayor(double A,double B){return A>B?A:B;}
inline double Acota(double A,double B,double X){return Menor(B,Mayor(A,X));}
inline double Unitaria(double X){return Acota(0.,1.,X);}
inline double Suave(double A,double B,double X)
{
    const double T=Unitaria((X-A)/(B-A));
    return T*T*(3.-2.*T);
}
inline double Frac(double X){return X-std::floor(X);}
inline double Cuadrado(double X){return X*X;}
inline double Etapa(double I){return std::isfinite(I)?Unitaria(I):0.;}
inline double Fraccion(double H){return std::isfinite(H)?Acota(.35,.60,H):.45;}
inline double Ateroma(double I){return Suave(0.,.33,Etapa(I));}
inline double Abombamiento(double Z)
{
    const double A=Mayor(0.,1.-Cuadrado(Z/Semiplaca));
    return Pico*A*A*A;
}
inline V Vector(double X,double Y,double Z){return U*X+Ojo*Y+W*Z;}
inline V Desde(double X,double Y,double Z){return Dos+Vector(X,Y,Z)*Esc;}
inline double Contraccion(double Segundos)
{
    const double T=Frac(Segundos/Ciclo)*Ciclo;
    return (T>.19 && T<.48)?Cuadrado(std::sin(PiC*(T-.19)/.29)):0.;
}
inline double Desplazamiento(double Segundos)
{
    // Integral de una velocidad siempre anterógrada que disminuye durante la sístole.
    return Segundos-.58*Ciclo/Vuelta*std::sin((Segundos-.335)*Vuelta/Ciclo);
}
} // Detalle

FVector AnclaMicro(double Isquemia)
{
    using namespace Detalle;
    return Desde(-R+Ateroma(Isquemia)*Abombamiento(Hombro),0.,Hombro);
}
FVector NormalMicro(double Isquemia)
{
    using namespace Detalle;
    const double K=Ateroma(Isquemia)*6.*Pico*.15*Cuadrado(1.-.15*.15)/Semiplaca;
    return (U+W*K).GetSafeNormal();
}
FVector Centro(int32 Nivel)
{
    if (Nivel<=0) return Detalle::Cero;
    if (Nivel==1) return Detalle::Uno;
    if (Nivel==2) return Detalle::Dos;
    return AnclaMicro(1.);
}
double Alto(int32 Nivel)
{
    return Nivel<=0?19.8:Nivel==1?2.6:Nivel==2?.86:Nivel==3?.19:.0055;
}
double Giro(int32 Nivel){return Nivel<=0?-116.:Detalle::GiroCorte;}
double Elevacion(int32 Nivel){return Nivel<=0?12.:Detalle::ElevCorte;}

double FlujoRelativo(double Hematocrito)
{
    // Pries, Neuhaus y Gaehtgens (1992), modelo de tubo a cizallamiento alto.
    // D fijo en micras. Se compara la resistencia con H=.45 a presión y plasma constantes.
    constexpr double D=2.*Detalle::R;
    static const double Peso=1./(1.+std::pow(D,12.)/1.e11);
    static const double Exponente=Peso+(Peso-1.)*(.8+std::exp(-.075*D));
    static const double Eta45=3.2-2.44*std::exp(-.06*std::pow(D,.645))+220.*std::exp(-1.3*D);
    static const double Coef=(Eta45-1.)/(std::pow(.55,Exponente)-1.);
    const double Eta=1.+Coef*(std::pow(1.-Detalle::Fraccion(Hematocrito),Exponente)-1.);
    return Eta45/Eta;
}

namespace Detalle
{
// Una vista del anfitrión en el hilo de juego. Se integra el avance, nunca tiempo absoluto por velocidad cambiante.
struct FIntegrador
{
    double Tiempo=0.,VelAnterior=0.,Camino=0.,Paso=0.;
    bool Iniciado=false;
    bool Avanzar(double T,double Vel)
    {
        const double DT=T-Tiempo;
        const bool Primero=!Iniciado || DT<-.0000001 || DT>2.;
        if (Primero)
        {
            Camino=Desplazamiento(T)*Vel;Paso=0.;
        }
        else
        {
            const double Delta=Mayor(0.,Desplazamiento(T)-Desplazamiento(Tiempo));
            Paso=Vel>0.?.5*(VelAnterior+Vel)*Delta:0.;
            Camino+=Paso;
        }
        Tiempo=T;
        VelAnterior=Vel;
        Iniciado=true;
        return Primero;
    }
};
struct FMemoriaFlujo
{
    FIntegrador Proximal,Distal,Fluido;
    TArray<double> Z;
    void Reiniciar()
    {
        Proximal.Iniciado=false;
        Distal.Iniciado=false;
        Fluido.Iniciado=false;
        Z.Reset();
    }
};
static FMemoriaFlujo& FlujoVivo()
{
    static FMemoriaFlujo M;
    return M;
}
struct FLector
{
    const uint8* P;
    int32 N;
    bool Bien=true;
    template<class T> T Dato()
    {
        T A{};
        if (!Bien || N<int32(sizeof(T))) {Bien=false;return A;}
        std::memcpy(&A,P,sizeof(T));
        P+=sizeof(T);
        N-=int32(sizeof(T));
        return A;
    }
    double Real(double Limite)
    {
        const double X=Dato<float>();
        if (!std::isfinite(X) || std::abs(X)>Limite) {Bien=false;return 0.;}
        return X;
    }
    V Vector3(double Limite)
    {
        const double A=Real(Limite),B=Real(Limite),C=Real(Limite);
        return V(A,B,C);
    }
    V Direccion()
    {
        const V A=Vector3(1.001);
        if (std::abs((A|A)-1.)>.0001) Bien=false;
        return A;
    }
};
static uint32 Control(const uint8* P,int32 N)
{
    uint32 A=1,B=0;
    while (N>0)
    {
        int32 L=N>5552?5552:N;
        N-=L;
        while (L-->0) {A+=*P++;B+=A;}
        A%=65521u;
        B%=65521u;
    }
    return (B<<16)|A;
}

struct FPunto
{
    V P,N,D,DI,N0,N1;
    double Arco,Peso;
    FColor C{0,0,0,255};
    uint8 Tipo;
    uint16 Pieza=0;
};
struct FPerfil
{
    double DX,DY,Radio,Contorno[48];
};
struct FArchivo
{
    TArray<FPunto> Puntos;
    TArray<int32> Indices;
    TArray<FPerfil> Perfiles;
    bool Listo=false;
    FArchivo()
    {
        TArray<uint8> Datos;
        if (!FFileHelper::LoadFileToArray(Datos,*AstraDatos::Ruta(TEXT("origenes/coronaria_focal.bin")))) return;
        if (Datos.Num()<32 || Datos.Num()>5000000 || std::memcmp(Datos.GetData(),"ACORON03",8)) return;
        FLector A{Datos.GetData()+8,Datos.Num()-8};
        const int32 Bytes=A.Dato<int32>();
        const uint32 Sello=A.Dato<uint32>();
        if (Bytes!=A.N || Control(A.P,A.N)!=Sello) return;
        const int32 NP=A.Dato<int32>(),NT=A.Dato<int32>(),NC=A.Dato<int32>(),NA=A.Dato<int32>();
        // La tabla baricéntrica de la cámara está ligada a esta revisión y al orden de las piezas.
        if (NP!=40010 || NT!=73782 || NC!=121 || NA!=52 || A.N!=NP*84+NT*12+NC*NA*4) return;
        Puntos.Reserve(NP);
        for (int32 I=0;I<NP;++I)
        {
            FPunto Q;
            Q.P=A.Vector3(65.);
            Q.N=A.Direccion();
            Q.D=A.Vector3(1.1);
            Q.DI=A.Vector3(1.1);
            Q.N0=A.Direccion();
            Q.N1=A.Direccion();
            Q.Arco=A.Real(25.);
            Q.C.R=A.Dato<uint8>();Q.C.G=A.Dato<uint8>();Q.C.B=A.Dato<uint8>();
            const uint8 Clase=A.Dato<uint8>();
            if (Clase==0 || Clase==1 || Clase==2)
            {
                Q.Tipo=Clase==1?1:0;
                Q.C.A=Clase==2?231:232;
            }
            else if (Clase>=6 && Clase<=64)
            {
                Q.Pieza=1075+Clase;
                const uint16 Id=Q.Pieza;
                Q.Tipo=Id==1081?2:((Id>=1085 && Id<=1091) || Id==1096 || Id==1097 || Id==1134 || Id==1135)?3:4;
                Q.C.A=241;
            }
            else return;
            Q.Peso=A.Real(1.);
            if (!A.Bien || Q.Peso<0.) return;
            Puntos.Add(Q);
        }
        Indices.SetNumUninitialized(NT*3);
        for (int32 J=0;J<3*NT;J++)
        {
            const int32 I=A.Dato<int32>();
            if (I<0 || I>=NP) return;
            Indices[J]=I;
        }
        Perfiles.SetNumUninitialized(NC);
        for (int32 J=0;J<NC;J++)
        {
            auto& Perfil=Perfiles[J];
            if (A.Real(6000.)!=100.*J-6000.) return;
            Perfil.DX=A.Real(1600.);Perfil.DY=A.Real(1600.);
            Perfil.Radio=A.Real(1700.);
            if (Perfil.Radio<1150.) return;
            for (double& X:Perfil.Contorno)
            {
                X=A.Real(2150.);
                if (X<940.) return;
            }
        }
        Listo=A.Bien && A.N==0;
    }
};
static const FArchivo& Archivo()
{
    static const FArchivo Datos;
    return Datos;
}
inline uint8 Canal(double A){return uint8(Acota(0.,255.,A+.5));}
inline FColor Luz(FColor A,double K)
{
    return FColor(Canal(A.R*K),Canal(A.G*K),Canal(A.B*K),A.A);
}
inline FColor Mezcla(FColor A,FColor B,double K)
{
    return FColor(Canal(A.R+(B.R-A.R)*K),Canal(A.G+(B.G-A.G)*K),Canal(A.B+(B.B-A.B)*K),A.A);
}
static FColor Pigmento(uint32 Hex)
{
    // El material ProceduralMesh interpreta sRGB convertido a lineal, comparamos con AstraMalla::Tinte.
    static const struct FConversion
    {
        uint8 Tabla[256];
        FConversion()
        {
            for(int32 J=0;J<256;++J)
            {
                const double Q=J/255.;
                Tabla[J]=Canal(255.*(Q<=.04045?Q/12.92:std::pow((Q+.055)/1.055,2.4)));
            }
        }
    } Conversion;
    return FColor(Conversion.Tabla[(Hex>>16)&255],Conversion.Tabla[(Hex>>8)&255],Conversion.Tabla[Hex&255],255);
}
static FColor Material(FColor C,uint8 Uso){C.A=Uso;return C;}
static FColor Realce(const FPunto& Q)
{
    FColor M=Q.C;
    if(Q.Tipo==2) M=Mezcla(M,Pigmento(0xEF7041),.55);
    if(Q.Tipo==3) M=Mezcla(M,Pigmento(0xDF583D),.31);
    return M;
}
struct FCorteTerritorial
{
    V A,B,N;
    int32 Cant=0;
    void Arista(const FPunto& P,const FPunto& Q,V V0,V V1)
    {
        constexpr double Objetivo=.49;
        if ((P.Peso>=Objetivo)==(Q.Peso>=Objetivo)) return;
        const double K=(Objetivo-P.Peso)/(Q.Peso-P.Peso);
        const V Normal=(P.N+(Q.N-P.N)*K).GetSafeNormal();
        const V C=V0+(V1-V0)*K+Normal*.012;
        if (Cant==0) {A=C;N=Normal;}
        else B=C;
        ++Cant;
    }
    void Dibujar(FAstraPiel& G,FColor Color,double Ancho)
    {
        if(Cant!=2) return;
        const V L=B-A;
        if ((L|L)<1.e-8) return;
        const V Z=(L^N).GetSafeNormal()*Ancho;
        const int32 K=G.V.Num();
        G.Vertice(A+Z,N,Color);
        G.Vertice(B+Z,N,Color);
        G.Vertice(B-Z,N,Color);
        G.Vertice(A-Z,N,Color);
        G.Cara(K,K+1,K+2);G.Cara(K,K+2,K+3);
    }
};
static void Corazon(FAstraDibujo& E,double Nivel,double Segundos,double I,double H)
{
    const FArchivo& Datos=Archivo();
    if (!Datos.Listo) return;
    auto& G=E.Piel[0];
    const int32 B=G.V.Num(),P=B+Datos.Puntos.Num()+2000;
    G.V.Reserve(P);G.N.Reserve(P);G.C.Reserve(P);
    G.I.Reserve(G.I.Num()+Datos.Indices.Num()+9000);
    const double Dano=Suave(.49,1.,I);
    const double Fase=Contraccion(Segundos)*(1.-Suave(.48,1.,Nivel));
    const double Aislar=Suave(.79,1.47,Nivel);
    const double Foco=Suave(.3,.9,Nivel);
    auto& Memoria=FlujoVivo();
    const double Vel=FlujoRelativo(H)*4.16;
    Memoria.Proximal.Avanzar(Segundos,Vel);
    Memoria.Distal.Avanzar(Segundos,Vel*(1.-Dano));
    Memoria.Fluido.Iniciado=false;
    const double Prox=Frac(Memoria.Proximal.Camino/2.47);
    const double Dist=Frac(Memoria.Distal.Camino/2.47);
    const FColor Oxigenado=Pigmento(0xEA9165),Bajo=Pigmento(0x753E50),Vaso=Pigmento(0x7F333A);
    const FColor Pulso=Pigmento(0xFFAF6A);
    for (const FPunto& Q:Datos.Puntos)
    {
        const V DX=Q.D+(Q.DI-Q.D)*Dano;
        const V NS=Q.N0+(Q.N1-Q.N0)*Dano;
        const V Normal=(Q.N+(NS-Q.N)*Fase).GetSafeNormal();
        FColor M=Realce(Q);
        if (Q.Tipo==1 && Q.Peso>0.)
        {
            // Rampa de perfusión cualitativa sobre la pared, separada de la señal mecánica.
            M=Mezcla(M,Oxigenado,Q.Peso*(1.-Dano)*(.29-.16*Fase));
            M=Mezcla(M,Bajo,Q.Peso*.93*Dano);
        }
        if (Q.Tipo==2 || Q.Tipo==3)
        {
            const double VueltaSangre=Q.Arco/2.47-(Q.Peso>.5?Dist:Prox);
            const double D=Frac(VueltaSangre+.5)-.5;
            const double Tinte=Mayor(0.,1.-Cuadrado(3.96*D));
            M=Mezcla(M,Vaso,Q.Peso*Dano);
            M=Mezcla(M,Pulso,Cuadrado(Tinte)*(1.-Q.Peso*Dano)*(Q.Tipo==2?.74:.49));
        }
        if (Q.Tipo!=2) M=Luz(M,1.-Aislar*(Q.Tipo==3?.49:.67));
        G.Vertice(Q.P+DX*Fase,Normal,M);
    }
    const double Alfa=1.-Suave(.15,.65,Nivel);
    const FColor Limite=Mezcla(Pigmento(0xDCA77A),Pigmento(0xBB9CB5),Dano);
    for (int32 J=0;J<Datos.Indices.Num();J+=3)
    {
        const int32 I0=Datos.Indices[J],I1=Datos.Indices[J+1],I2=Datos.Indices[J+2];
        G.Cara(B+I0,B+I1,B+I2);
        if(Alfa<.03) continue;
        const FPunto& Q0=Datos.Puntos[I0];
        if (Q0.Tipo!=1) continue;
        const FPunto& Q1=Datos.Puntos[I1];const FPunto& Q2=Datos.Puntos[I2];
        FCorteTerritorial Banda;
        Banda.Arista(Q0,Q1,G.V[B+I0],G.V[B+I1]);
        Banda.Arista(Q1,Q2,G.V[B+I1],G.V[B+I2]);
        Banda.Arista(Q2,Q0,G.V[B+I2],G.V[B+I0]);
        Banda.Dibujar(G,Limite,.014*Alfa);
    }
    auto Punto=[&](int32 A,int32 D,int32 C,double X,double Y)->V {return G.V[B+A]*X+G.V[B+D]*Y+G.V[B+C]*(1.-X-Y);};
    const V Sitio=Punto(21651,21649,21582,.22848949598,.19207560319);
    // Cuatro arcos muy breves marcan el sitio seleccionado sin convertir el vaso en una línea.
    if (Nivel<1.34)
    {
        const V N=(G.N[B+21651]*.2284895+G.N[B+21649]*.1920756+G.N[B+21582]*.5794349).GetSafeNormal();
        const V X=(N^W).GetSafeNormal(),Z=X^N;
        const double Radio=.242-.151*Foco;
        for(int32 K=0;K<4;++K)
        {
            TArray<V> Curva;
            for (int32 J=0;J<8;++J)
            {
                const double A=.29+1.5707963*K+.138*J;
                Curva.Add(Sitio+N*.009+(X*std::cos(A)+Z*std::sin(A))*Radio);
            }
            E.Tubo(Curva,.018-.014*Foco,0xFFDE94,7);
        }
    }
    if (Nivel<.18)
    {
        E.Rotulo(Sitio,TEXT("Tramo de estudio"),-1,1.63,0xFFDA92);
        E.Rotulo(Punto(21663,21606,21608,.15074735,.65225756),TEXT("Descendente anterior"),-1,-2.67,0xF8916D);
        E.Rotulo(Punto(21886,21868,21889,.03468378,.78785067),TEXT("Rama diagonal"),1,1.28,0xF9AC82);
        E.Rotulo(Punto(12138,12136,12137,1./3.,1./3.),Dano>.38?TEXT("Menor contracción"):TEXT("Territorio aproximado"),1,-2.82,Dano>.38?0xD7ACC7:0xEBBD91);
    }
    else if(Nivel>.88 && Nivel<1.21)
    {
        E.Rotulo(Sitio,TEXT("Nivel del corte"),-1,.02,0xFFDA92);
        E.Rotulo(Punto(21588,21594,21653,.21021429,.22958404),TEXT("Descendente anterior"),1,2.55,0xF8916D);
        E.Rotulo(Punto(21851,21853,21856,.24961461,.57893763),TEXT("Rama diagonal"),1,-2.61,0xF9AC82);
    }
}
// El corte longitudinal usa micras y un único cambio rígido de base antes de enviar posiciones al atlas.
inline V Desde(V Q){return Desde(Q.X,Q.Y,Q.Z);}
inline V Vector(V Q){return Vector(Q.X,Q.Y,Q.Z);}
inline V Local(V P)
{
    const V Q=(P-Dos)*(1./Esc);
    return V(Q|U,Q|Ojo,Q|W);
}
inline double Interp(double A,double B,double K){return A+(B-A)*K;}
inline double Semilla(uint32 N)
{
    N^=N>>16;N*=0x7feb352du;N^=N>>15;N*=0x846ca68bu;N^=N>>16;
    return double(N>>8)/16777216.;
}
static double Ruido(double X,double Z)
{
    const double Ix=std::floor(X),Iz=std::floor(Z);
    const uint32 Clave=uint32(int32(Ix))*73856093u+uint32(int32(Iz))*19349663u;
    const double S=Suave(0.,1.,X-Ix),T=Suave(0.,1.,Z-Iz);
    const double A=Interp(Semilla(Clave),Semilla(Clave+73856093u),S);
    const double B=Interp(Semilla(Clave+19349663u),Semilla(Clave+93205756u),S);
    return Interp(A,B,T);
}
struct FEstado
{
    double Placa,Rotura,Agregado,Cierre;
    explicit FEstado(double I)
        :Placa(Ateroma(I)),Rotura(Suave(.41,.62,I)),Agregado(Suave(.54,.67,I)),Cierre(Suave(.67,1.,I)){}
};
struct FPlano
{
    double Z,X,Y,Req,Q,Cap,Grueso,Retiro,Tapon,Prof,Visible;
    int32 J;
    double T;
    FPlano()=default;
    FPlano(double Pos,const FEstado& S,double Abrir)
    {
        Z=Acota(-6000.,6000.,Pos);
        const double F=(Z+6000.)*.01;
        J=int32(Menor(119.,std::floor(F)));
        T=F-J;
        const auto& P=Archivo().Perfiles[J];
        const auto& P1=Archivo().Perfiles[J+1];
        // La zona inmediata del hombro es el plano de empalme con la vista del endotelio.
        const double B=1.-Abrir*(1.-Suave(950.,3450.,std::abs(Z)));
        X=Interp(P.DX,P1.DX,T)*B;
        Y=Interp(P.DY,P1.DY,T)*B;
        Req=Interp(P.Radio,P1.Radio,T);
        Q=S.Placa*Abombamiento(Z);
        const double Dist=Hombro-Z;
        const double Irregular=1.-.095*std::sin(Dist*.138)-.036*std::cos(Dist*.222);
        const double Fractura=S.Rotura*Suave(0.,42.,Dist)*(1.-Suave(71.,176.,Dist))*Irregular;
        const double Banda=1.-Suave(130.,820.,std::abs(Dist));
        const double Sano=147.+21.*std::sin(Z*.0033);
        const double Fino=48.+4.*std::sin(Z*.014);
        const double AltoCap=Menor(Q,Interp(Sano,Fino,S.Rotura*Banda));
        Grueso=AltoCap;
        Retiro=Fractura*(AltoCap+74.);
        Cap=Mayor(0.,AltoCap-Retiro);
        // Agregado mural en el hombro. La expansión final obtura toda la sección local.
        const double U0=Z-(Hombro-123.);
        const double Semilongitud=(U0>0.?332.:421.)*(1.+2.10*S.Cierre);
        const double Delta=Mayor(0.,std::abs(U0)-(32.+69.*S.Cierre))/Semilongitud;
        const double Base=std::sqrt(Mayor(0.,1.-Delta*Delta));
        const double Heterog=.062*std::sin(.023*Z)+.036*std::sin(.047*Z+.37)+.011*std::cos(.11*Z)+.065*std::sin(.008*Z);
        const double Tope=.176*S.Agregado+.824*S.Cierre;
        Tapon=Unitaria(Tope*Base*(1.+Heterog*(1.-Suave(.78,1.,Tope*Base))));
        Prof=Suave(.88,1.,Tapon);
        Visible=Mayor(0.,(Derecha(1.)-Borde(1.,0.))/(2.*R));
    }
    double Radio(double Ang,double Abrir) const
    {
        const double A=Frac(Ang/Vuelta)*48.;
        const int32 K=int32(A)%48;
        const double S=A-std::floor(A);
        const auto& P=Archivo().Perfiles[J];
        const auto& P1=Archivo().Perfiles[J+1];
        const double R0=Interp(P.Contorno[K],P.Contorno[(K+1)%48],S);
        const double R1=Interp(P1.Contorno[K],P1.Contorno[(K+1)%48],S);
        const double Real=Interp(R0,R1,T);
        return Interp(Real,Req,.54*Abrir*(1.-Suave(3700.,5800.,std::abs(Z))));
    }
    inline double Desplaza(double A) const
    {
        // La fisura atraviesa el casquete sólo en el entorno del corte.
        const double K=1.-Suave(48.,253.,std::abs(A));
        return Q-K*Retiro;
    }
    inline double Izquierda(double C,double A) const {return X-R*C+Desplaza(A)*C*C;}
    inline double Derecha(double C) const {return X+R*C;}
    inline double Cubre(double C) const
    {
        // El primer agregado se concentra alrededor de la rotura. Al progresar aumenta
        // la fracción circunferencial comprometida y, al cerrarse, tampoco queda paso lateral.
        const double Ancho=.414+.586*Suave(.18,.945,Tapon);
        const double Y2=Mayor(0.,1.-C*C);
        const double Localizado=std::sqrt(Mayor(0.,1.-Y2/(Ancho*Ancho)));
        return Tapon*Interp(Localizado,1.,Prof);
    }
    inline double Borde(double C,double A) const
    {
        const double Base=Izquierda(C,A);
        // Al llenarse la fisura, el borde libre se regula por el perfil anterior al desgarro.
        const double Rellena=(Q-Desplaza(A))*C*C*Suave(0.,.13,Tapon);
        return Interp(Base+Rellena,Derecha(C),Cubre(C));
    }
    V P(double X0,double Y0) const {return V(X+X0,Y+Y0,Z);}
};
struct FMuestra
{
    V Q;
    FColor C;
    FMuestra():Q(0.,0.,0.),C(0,0,0,255){}
    FMuestra(V A,FColor Col):Q(A),C(Col){}
};
struct FSuperficies
{
    FAstraPiel& G;
    TArray<FMuestra> M;
    int32 Ancho=0,Alto=0;
    uint8 Acabado=241;
    explicit FSuperficies(FAstraPiel& Grupo):G(Grupo){}
    void Empezar(int32 NX,int32 NZ)
    {
        Ancho=NX;Alto=NZ;M.Reset();M.Reserve(NX*NZ);
    }
    void Punto(V P,FColor C){M.Add(FMuestra(P,Material(C,Acabado)));}
    void Pintar(bool Invertir,V Defecto=V(0.,1.,0.))
    {
        if (M.Num()!=Ancho*Alto || Ancho<2 || Alto<2) return;
        const int32 B=G.V.Num();
        for(int32 J=0;J<Alto;++J)
        {
            for(int32 I=0;I<Ancho;++I)
            {
                const int32 K=J*Ancho+I;
                const V L=M[K+(I+1<Ancho?1:0)].Q-M[K-(I>0?1:0)].Q;
                const V S=M[K+(J+1<Alto?Ancho:0)].Q-M[K-(J>0?Ancho:0)].Q;
                V N=Invertir?(S^L):(L^S);
                N=(N|N)<1.e-16?Defecto:N.GetSafeNormal(1.e-17);
                G.Vertice(Desde(M[K].Q),Vector(N),M[K].C);
            }
        }
        auto Cara=[&](int32 A,int32 D,int32 C)
        {
            const V N=(M[D].Q-M[A].Q)^(M[C].Q-M[A].Q);
            if ((N|N)<1.e-9) return;
            if (Invertir) G.Cara(B+A,B+C,B+D);else G.Cara(B+A,B+D,B+C);
        };
        for(int32 J=0;J<Alto-1;++J)
        {
            for(int32 I=0;I<Ancho-1;++I)
            {
                const int32 K=J*Ancho+I;
                Cara(K,K+1,K+1+Ancho);
                Cara(K,K+1+Ancho,K+Ancho);
            }
        }
    }
};

struct FSecciones
{
    TArray<FPlano> P;
    TArray<double> Integral;
    double Longitud=0.,FactorVelocidad=0.;
    FSecciones(const FEstado& Estado,double Abertura)
    {
        P.Reserve(160);
        auto Rango=[&](double A,double B,int32 N)
        {
            for(int32 J=0;J<N;++J) P.Add(FPlano(Interp(A,B,double(J)/N),Estado,Abertura));
        };
        Rango(-6000.,-1200.,32);
        Rango(-1200.,Hombro-210.,36);
        Rango(Hombro-210.,Hombro+40.,25);
        Rango(Hombro+40.,1800.,33);
        Rango(1800.,6000.,28);
        P.Add(FPlano(6000.,Estado,Abertura));
        Integral.Reserve(P.Num());Integral.Add(0.);
        double Rels=0.;
        bool Cerrado=false;
        for (int32 K=1;K<P.Num();++K)
        {
            const double DZ=P[K].Z-P[K-1].Z;
            const double A=P[K-1].Visible,B=P[K].Visible;
            Longitud+=DZ*.5*(A+B);
            Integral.Add(Longitud);
            Cerrado|=(A<.0001 || B<.0001);
            Rels+=DZ*.5*(1./Mayor(A*A,1.e-8)+1./Mayor(B*B,1.e-8));
        }
        // Sección central de paso como indicador ilustrativo. Sin resolver flujo 3D distal.
        FactorVelocidad=Cerrado?0.:12000./Rels;
    }
    int32 IndiceZ(double Z) const
    {
        int32 A=0,B=P.Num()-1;
        while(B>A+1)
        {
            const int32 K=(A+B)/2;
            if (P[K].Z>Z) B=K;
            else A=K;
        }
        return A;
    }
    double Distancia(double Z) const
    {
        const int32 A=IndiceZ(Z);
        const double K=Unitaria((Z-P[A].Z)/(P[A+1].Z-P[A].Z));
        return Interp(Integral[A],Integral[A+1],K);
    }
    int32 Indice(double Dist) const
    {
        int32 A=0,B=P.Num()-1;
        while(B>A+1)
        {
            const int32 K=(A+B)/2;
            if (Integral[K]>Dist) B=K;
            else A=K;
        }
        return A;
    }
};
struct FAbertura
{
    double A;
    explicit FAbertura(double K):A(K){}
    double Apertura(double Z) const{return A*(1.-Suave(4650.,5950.,std::abs(Z)));}
    double Angulo(double Z,double K) const
    {
        const double M=.5*PiC*(1.+Apertura(Z));
        return Interp(M,3.*PiC-M,K);
    }
};

static void ParedExterna(FSuperficies& G,const FSecciones& S,const FAbertura& F)
{
    const int32 Pasos=F.A>.92?22:40;
    const int32 Paso=F.A>.92?2:1;
    G.Empezar(Pasos+1,1+(S.P.Num()-1)/Paso);
    const FColor Fibra=Pigmento(0xC8735F),Rojo=Pigmento(0xAD473A),Naranja=Pigmento(0xE26742);
    for (int32 K=0;K<S.P.Num();K+=Paso)
    {
        const auto& P=S.P[K];
        for (int32 J=0;J<=Pasos;++J)
        {
            const double A=F.Angulo(P.Z,double(J)/Pasos);
            const double L=P.Radio(A,F.A);
            const double C=std::cos(A),T=std::sin(A);
            const double Ruga=std::sin(A*9.3+.0018*P.Z)+.54*std::sin(A*16.-.0034*P.Z);
            const double Radio=L+Ruga*2.2;
            const FColor B=Mezcla(Rojo,Fibra,.54+.17*Ruga);
            G.Punto(P.P(C*Radio,T*Radio),Mezcla(Naranja,B,.18+.82*F.A));
        }
    }
    G.Pintar(false);
}
static void ParedInterior(FSuperficies& G,const FSecciones& S,const FAbertura& F)
{
    // El lecho rojo se ve a través del plano de corte. La mitad posterior queda detrás de la sangre.
    constexpr int32 Pasos=16;
    const int32 Paso=F.A>.92?2:1;
    G.Empezar(Pasos+1,1+(S.P.Num()-1)/Paso);
    const FColor Rosa=Pigmento(0xCC7161),Fino=Pigmento(0xE4B185),Abierto=Pigmento(0xAC562D);
    for(int32 K=0;K<S.P.Num();K+=Paso)
    {
        const auto& P=S.P[K];
        for(int32 J=0;J<=Pasos;++J)
        {
            const double A=F.Angulo(P.Z,double(J)/Pasos);
            const double C=std::cos(A),T=std::sin(A),Y=T*R;
            const double X=C<0.?P.Izquierda(-C,Y)-P.X:C*R;
            FColor B=Mezcla(Rosa,Fino,Unitaria((-C)*P.Q/900.));
            if(C<-.96 && std::abs(Y)<210.) B=Mezcla(B,Abierto,Suave(0.,58.,P.Retiro));
            G.Punto(P.P(X,Y),B);
        }
    }
    G.Pintar(true);
}
static void Estratos(FSuperficies& G,const FSecciones& S,const FAbertura& F,bool Izquierda)
{
    // Orden desde adventicia hasta la superficie luminal. Las franjas son materiales de un corte docente.
    constexpr int32 Capas=12,Nucleo=7,Casco=4;
    static const double Fracciones[Capas]={1.,.90,.78,.68,.64,.57,.48,.38,.27,.17,.14,0.};
    static const uint32 Colores[Capas]={0xAA5247,0xD7937D,0xB57060,0xDB926D,0x854842,0xC26D63,0xAE5251,0xCD6D64,0xB85B53,0xC97866,0x814544,0xECB78F};
    G.Empezar(Capas+(Izquierda?Nucleo+Casco:0),S.P.Num());
    for(const FPlano& P:S.P)
    {
        const double Ang=F.Angulo(P.Z,Izquierda?0.:1.);
        const double C=std::cos(Ang),T=std::sin(Ang);
        const double Lateral=Izquierda?C*C:0.;
        const double Rext=P.Radio(Ang,F.A);
        const double D=Rext-R;
        for (int32 J=0;J<Capas;++J)
        {
            const double Fr=Fracciones[J];
            const double Veta=std::sin(P.Z*.011+Fr*4.1)+.44*std::sin(P.Z*.027-Fr*7.);
            const double Q=R+D*(Fr+.026*Veta*std::sin(PiC*Fr));
            const double M=std::sin(P.Z*.041+Fr*12.7);
            const double Relieve=2.4*M*std::sin(PiC*Fr);
            G.Punto(P.P(C*Q,T*Q+Relieve),Luz(Pigmento(Colores[J]),.98+.071*Veta+.042*M));
        }
        if (!Izquierda) continue;
        const double Densidad=P.Desplaza(T*R);
        const double Espesor=Menor(P.Cap,Densidad);
        const double Centro=Mayor(0.,Densidad-Espesor);
        for (int32 J=1;J<=Nucleo;++J)
        {
            const double K=double(J)/Nucleo;
            const double Suma=K*Centro;
            const double Ondas=.12+.43*Ruido(Suma*.005,P.Z*.003)+.45*Ruido(Suma*.012,P.Z*.019);
            const double Zar=std::sin(PiC*K)*Unitaria(Centro/70.);
            const FColor B=Mezcla(Pigmento(0xA34924),Pigmento(0xFBC975),Ondas);
            const double Altura=(1.+11.*Ondas)*Zar;
            G.Punto(P.P(C*R+Lateral*Suma,T*R+Altura),Luz(B,1.-.15*Suave(5.,65.,P.Retiro)*K));
        }
        for (int32 J=1;J<=Casco;++J)
        {
            const double K=double(J)/Casco;
            const double Suma=Centro+K*Espesor;
            const FColor Medio=Pigmento(J==Casco?0xE58F70:J==2?0xE2AE91:0xEDD0A1);
            const double Relieve=2.5*std::sin(PiC*K)*Unitaria(Espesor/44.);
            G.Punto(P.P(C*R+Lateral*Suma,T*R+Relieve),Luz(Medio,.95+.08*std::sin(P.Z*.032+K*1.63)));
        }
    }
    G.Pintar(Izquierda);
}
struct FMarco
{
    V P,N;
    FColor C;
    int32 Referencia=-1;
};
static double Dejar(const FMarco& Q,int32 Modo)
{
    const V P=Local(Q.P);
    if (Modo==0) return -6000.-P.Z;
    if (Modo==1) return P.Z-6000.;
    const double Ind=Acota(0.,120.,(P.Z+6000.)*.01);
    const int32 K=int32(Menor(119.,Ind));
    const auto& A=Archivo().Perfiles[K];
    const auto& B=Archivo().Perfiles[K+1];
    const double S=Ind-K;
    const double X=Interp(A.DX,B.DX,S);
    const double R0=Interp(A.Radio,B.Radio,S);
    return (Modo==2?P.X-X:X-P.X)-R0*.935;
}
struct FVecindad
{
    struct FTriangle
    {
        int32 A,B,C;
        double MinAlto,Profundidad;
    };
    TArray<FMarco> Verts;
    TArray<int32> Asignado;
    TArray<FTriangle> Caras;
    int32 Agrega(const FMarco& P)
    {
        const int32 Id=P.Referencia;
        if (Id>=0 && Asignado[Id]>=0) return Asignado[Id];
        const int32 J=Verts.Num();
        Verts.Add(P);
        if (Id>=0) Asignado[Id]=J;
        return J;
    }
    void Recorta(FMarco A,FMarco B,FMarco C,int32 Modo)
    {
        FMarco Pol[4]={A,B,C,A};
        FMarco Orig[3]={A,B,C};
        int32 N=0;
        for (int32 K=0;K<3;K++)
        {
            const FMarco& X=Orig[K];
            const FMarco& Y=Orig[(K+1)%3];
            const double D0=Dejar(X,Modo),D1=Dejar(Y,Modo);
            if (D0>=0.) Pol[N++]=X;
            if ((D0<0.)!=(D1<0.))
            {
                const double T=D0/(D0-D1);
                Pol[N++]=FMarco{X.P+(Y.P-X.P)*T,(X.N+(Y.N-X.N)*T).GetSafeNormal(),Mezcla(X.C,Y.C,T)};
            }
        }
        for (int32 K=1;K+1<N;++K)
        {
            const V Q=(Pol[K].P-Pol[0].P)^(Pol[K+1].P-Pol[0].P);
            if ((Q|Q)<1.e-20) continue;
            const V Base=Pol[0].P-Dos,Otro=Pol[K].P-Dos,Ult=Pol[K+1].P-Dos;
            const V Der(.788010753607,-.615661475326,0.);
            const V Arriba=Der^Ojo;
            const double Prof=Mayor(Base|Ojo,Mayor(Otro|Ojo,Ult|Ojo));
            const auto Prioridad=[&](V Eje,double Margen,double FraccionEje)
            {
                const double A0=Base|Eje,B0=Otro|Eje,C0=Ult|Eje;
                const double X0=Menor(A0,Menor(B0,C0)),X1=Mayor(A0,Mayor(B0,C0));
                const double Dist=Mayor(X0,-X1)-Margen;
                return Dist/FraccionEje+Prof/2.8;
            };
            const double Requerido=Mayor(Prioridad(Der,.038,1.12),Prioridad(Arriba,.094,.77));
            Caras.Add(FTriangle{Agrega(Pol[0]),Agrega(Pol[K]),Agrega(Pol[K+1]),Requerido,Prof});
        }
    }
    FVecindad()
    {
        const auto& F=Archivo();
        Asignado.SetNumUninitialized(F.Puntos.Num());
        for (auto& X:Asignado) X=-1;
        Verts.Reserve(16000);Caras.Reserve(22000);
        for (int32 J=0;J<F.Indices.Num();J+=3)
        {
            const FPunto& A=F.Puntos[F.Indices[J]];
            const FPunto& B=F.Puntos[F.Indices[J+1]];
            const FPunto& C=F.Puntos[F.Indices[J+2]];
            if (A.Tipo==0) continue;
            const V P=Local(A.P),Q=Local(B.P),M=Local(C.P);
            if (Menor(P.X,Menor(Q.X,M.X))>21500. || Mayor(P.X,Mayor(Q.X,M.X))<-21500. ||
                Menor(P.Y,Menor(Q.Y,M.Y))>7800. || Mayor(P.Y,Mayor(Q.Y,M.Y))<-12600. ||
                Menor(P.Z,Menor(Q.Z,M.Z))>13800. || Mayor(P.Z,Mayor(Q.Z,M.Z))<-13800.) continue;
            auto Punto=[&](const FPunto& V0)
            {
                const double K=V0.Tipo==2?.77:V0.Tipo==1?.31:.45;
                return FMarco{V0.P,V0.N,Luz(Realce(V0),K),int32(&V0-F.Puntos.GetData())};
            };
            const FMarco V0=Punto(A),V1=Punto(B),V2=Punto(C);
            const int32 K=A.Tipo==2?0:2;
            Recorta(V0,V1,V2,K);Recorta(V0,V1,V2,K+1);
        }
        Asignado.Empty();
    }
};
static void Vecindad(FAstraPiel& G,double Nivel)
{
    // Las caras adyacentes son las del GLB. Se quita la franja central para que la pared no tape el corte.
    if (Nivel>=2.91) return;
    static const FVecindad Datos;
    const double T=1.-.55*Suave(1.54,2.,Nivel)-.44*Suave(2.58,2.91,Nivel);
    const double Limite=Interp(8800.,2450.,Suave(2.05,2.8,Nivel));
    const double Hcam=Nivel<2.?2.6*std::pow(.86/2.6,Nivel-1.):.86*std::pow(.19/.86,Nivel-2.);
    const int32 B=G.V.Num();
    for (const FMarco& M:Datos.Verts) G.Vertice(M.P,M.N,Luz(M.C,T));
    for (const auto& Q:Datos.Caras)
    {
        if(Q.Profundidad>Limite*Esc || Q.MinAlto>Hcam) continue;
        G.Cara(B+Q.A,B+Q.B,B+Q.C);
    }
}
static double FormaFluida(double T,double Ancho)
{
    // Menisco gráfico para mostrar la profundidad del corte. Se mantiene dentro de la concavidad de la luz.
    return -4.-(.177*Ancho)*std::sin(PiC*T);
}
static void Sangre(FSuperficies& G,const FSecciones& S,double Fase,double H)
{
    constexpr int32 M=24;
    const FColor Rojo=Pigmento(0xA72028),Bajo=Pigmento(0x540F1B),Vivo=Pigmento(0xD94B38);
    G.Empezar(M,S.P.Num());
    for (int32 K=0;K<S.P.Num();++K)
    {
        const auto& A=S.P[K];
        for (int32 J=0;J<M;++J)
        {
            const double T=double(J)/(M-1);
            const double Z=A.Z+Fase;
            const double Q=.66*std::sin(28.*T+Z*.0037)+.41*std::sin(87.*T+.0024*Z)+.38*std::cos(62.*T-Z*.0051);
            const double Izq=A.Borde(1.,0.),Der=A.Derecha(1.);
            const double Proporcion=std::sin(PiC*T);
            const double X=Interp(Izq,Der,T);
            const double Y=FormaFluida(T,Der-Izq)+Q*9.*Proporcion*Suave(0.,106.,Der-Izq);
            const double Ondas=.4+.19*Q+.027*std::cos(73.*T+Z*.013);
            const double Grano=Semilla(1097u*uint32(K)+uint32(J))-.5;
            const double Cen=Unitaria(.19+.29*Proporcion+.68*Ondas+.15*Grano);
            const FColor V0=Mezcla(Bajo,Rojo,Cen);
            const FColor V1=Mezcla(V0,Vivo,Unitaria((Q-.18)*.17)*Proporcion);
            G.Punto(V(X,A.Y+Y,A.Z),Luz(V1,1.-.97*(H-.45)));
        }
    }
    G.Pintar(true);
}
static double RelieveTrombo(double X,double Z)
{
    return 4.+18.*Ruido(X*.015,Z*.014)+12.*Ruido(X*.027+9.,Z*.036);
}
static void Trombo(FSuperficies& G,const FSecciones& S)
{
    int32 Inicio=-1,Fin=0;
    for (int32 K=0;K<S.P.Num();++K)
    {
        if (S.P[K].Tapon>.0005)
        {
            if (Inicio<0) Inicio=K-1;
            Fin=K+1;
        }
    }
    if (Inicio<0) return;
    const FColor Ag=Pigmento(0xEDC0A2),Rico=Pigmento(0x701523),Rosado=Pigmento(0xB43237);
    constexpr int32 Pasos=19,Tramos=21;
    // Cara de contacto con la corriente. En el cierre el rango libre llega a cero a toda profundidad.
    G.Empezar(Pasos+1,Fin-Inicio+1);
    for(int32 K=Inicio;K<=Fin;K++)
    {
        const auto& P=S.P[K];
        for (int32 J=0;J<=Pasos;++J)
        {
            const double A=.5*PiC*J/Pasos;
            const double C=std::cos(A),Y=-R*std::sin(A);
            const double T=Unitaria(.53+.25*std::sin(A*23.+P.Z*.018)+.22*std::sin(A*22.-P.Z*.052));
            const FColor Mat=Mezcla(Rico,Ag,T);
            G.Punto(V(P.Borde(C,Y),P.Y+Y,P.Z),Mat);
        }
    }
    G.Pintar(true,V(1.,0.,0.));
    // Superficie del corte y bandas de composición irregular.
    G.Empezar(Tramos+1,Fin-Inicio+1);
    for(int32 K=Inicio;K<=Fin;K++)
    {
        const auto& P=S.P[K];
        for (int32 J=0;J<=Tramos;++J)
        {
            const double T=double(J)/Tramos;
            const double X=Interp(P.Izquierda(1.,0.),P.Borde(1.,0.),T);
            const double A=Ruido(X*.015,P.Z*.0049);
            const double B=Ruido(X*.021+.004*P.Z,A*3.35+P.Z*.019);
            const double Grano=Ruido(X*.033,P.Z*.045);
            const double Veta=Suave(.27,.78,.42*A+.29*B+.29*Grano);
            const double Pared=1.-Suave(0.,.56,P.Tapon);
            const FColor Base=Mezcla(Rico,Rosado,.24+.61*Grano);
            const FColor Mat=Mezcla(Base,Ag,Unitaria(.87*Veta+.28*Pared));
            const double Y=RelieveTrombo(X,P.Z)*std::sin(PiC*T)*Suave(0.,.04,P.Tapon);
            G.Punto(V(X,P.Y+Y,P.Z),Luz(Mat,.80+.31*Grano));
        }
    }
    G.Pintar(true);
}
// Grano del corte. Los relieves grandes indican agregados de material, no células individuales.
static void Islote(FAstraPiel& G,V C,double RX,double RZ,double Altura,double GiroLocal,FColor Pig,uint32 Sem,int32 Pasos=7)
{
    if (RX<.16 || RZ<.16) return;
    const V EjeX(std::cos(GiroLocal),0.,std::sin(GiroLocal)),EjeZ(-std::sin(GiroLocal),0.,std::cos(GiroLocal));
    const int32 B=G.V.Num();
    Pig.A=233;
    G.Vertice(Desde(C+V(0.,Altura,0.)),Ojo,Luz(Pig,1.08));
    for (int32 K=0;K<Pasos;++K)
    {
        const double A=Vuelta*K/Pasos;
        const double R0=.78+.32*Semilla(Sem+uint32(7*K+2));
        const double DX=R0*std::cos(A),DZ=R0*std::sin(A);
        const V P=C+EjeX*(DX*RX)+EjeZ*(DZ*RZ);
        const V N=V(0.,1.,0.)+EjeX*(DX*Altura*1.5/RX)+EjeZ*(DZ*Altura*1.5/RZ);
        G.Vertice(Desde(P),Vector(N.GetSafeNormal()),Luz(Pig,.55+.24*Semilla(Sem+uint32(K+31))));
        G.Cara(B,B+(K+1)%Pasos+1,B+K+1);
    }
}
static void Tejido(FSuperficies& G,const FSecciones& S,const FEstado& Estado,double Nivel)
{
    const double Visible=Nivel<=2.?5900.:Nivel<3.?5500.*std::pow(.274,Nivel-2.):1507.*std::pow(.124,Nivel-3.)+95.;
    const double Z0=Hombro*Suave(2.,3.,Nivel);
    auto Fuera=[&](double Z){return std::abs(Z-Z0)>Visible;};
    // Textura conjuntiva del casquete, en haces visibles. Se interrumpe donde se ha abierto la fisura.
    if(Estado.Placa>.01)
    {
        for(int32 J=0;J<5;++J)
        {
            G.Empezar(2,S.P.Num());
            const FColor B=Pigmento((J%2)==0?0xFCDAA6:0xB97E62);
            for(const auto& P:S.P)
            {
                const double K=.13+.176*J+.071*std::sin(P.Z*.017+J*2.21)+.021*std::sin(.039*P.Z+J);
                const double Ancho=Menor(2.21,P.Cap*.064);
                const double X=P.Izquierda(1.,0.)-K*P.Cap;
                const double Y=2.05+1.85*std::sin(PiC*K);
                G.Punto(V(X-Ancho,P.Y+Y,P.Z),Luz(B,.74));
                G.Punto(V(X+Ancho,P.Y+Y+.63,P.Z),B);
            }
            G.Pintar(true);
        }
    }
    // Relieve fino de media y adventicia. En la zona más fina la variación se ve como textura.
    for(uint32 K=0;K<630u;++K)
    {
        const uint32 B=401u+K*61u;
        const double Z=(Semilla(B+3u)-.5)*8660.;
        if(Fuera(Z)) continue;
        const FPlano P(Z,Estado,1.);
        const double Signo=(K%2)==0?1.:-1.;
        const double D=(P.Radio(Signo>0.?Vuelta:PiC,1.)-R);
        const double X=Signo*(R+D*(.12+.78*Semilla(B+4u)));
        const V Q=P.P(X,2.44);
        const double A=1.3+5.1*Semilla(B+8u);
        const double L=3.1+16.4*Semilla(B+14u);
        const bool Denso=(K%5u)==1u;
        const FColor Pig=Pigmento(Denso?0x87404A:K%2u==0u?0xE29A7F:0xD78372);
        Islote(G.G,Q,A,L,Denso?1.32:1.10,Semilla(B+7u)*2.1-1.05,Pig,B,5);
    }
    if (Estado.Placa>.02)
    {
        // Inclusiones del núcleo. Las formas claras alargadas aluden a cristales y a los espacios
        // que pueden quedar tras preparar una sección histológica, con escala e identidad ilustrativas.
        for(uint32 K=0;K<1040u;++K)
        {
            const uint32 B=7151u+K*47u;
            const double Z=(Semilla(B+3u)-.5)*4680.;
            if(Fuera(Z)) continue;
            const FPlano P(Z,Estado,1.);
            const double D=P.Q-P.Retiro-P.Cap;
            if(D<37.) continue;
            const double Q=.024+.946*Semilla(B+7u);
            const double X=-R+Q*D;
            const bool Filo=K%7u==1u;
            const double M=Menor(1.,Menor(Q*D,(1.-Q)*D)/39.);
            const double A=M*(Filo?2.1+Semilla(B+13u)*3.1:4.2+Semilla(B+13u)*15.4);
            const double L=M*(Filo?17.+42.*Semilla(B+9u):6.+22.*Semilla(B+9u));
            const double GiroLocal=(Semilla(B+2u)-.5)*2.94;
            const double Y=2.1+(8.8+Semilla(B+15u)*6.)*std::sin(PiC*Q);
            const FColor Tono=Mezcla(Pigmento(0xAF5E2D),Pigmento(0xFFE09A),Semilla(B+2u));
            const FColor C=Filo?Pigmento(0xF5DFAE):Tono;
            Islote(G.G,P.P(X,Y),A,L,M*(Filo?1.6:4.4),GiroLocal,C,B,Filo?4:7);
        }
    }
    if(Estado.Agregado>.003)
    {
        // Agregados pálidos y zonas más ricas en hematíes, con contorno rugoso hacia la luz.
        const uint32 Num=uint32(640.+740.*Estado.Cierre);
        for(uint32 K=0;K<Num;++K)
        {
            const uint32 B=77177u+K*43u;
            const double Z=Hombro-127.+(Semilla(B+5u)-.54)*(948.+1960.*Estado.Cierre);
            if(Fuera(Z)) continue;
            const FPlano P(Z,Estado,1.);
            const double X0=P.Izquierda(1.,0.),X1=P.Borde(1.,0.);
            const double D=X1-X0;
            if (D<8.) continue;
            const double Fr=K%6u==2u?.984:.02+.942*Semilla(B+8u);
            const double X=Interp(X0,X1,Fr);
            const double Y=RelieveTrombo(X,P.Z)*std::sin(PiC*Fr)+1.2;
            const double M=Menor(1.,D*.018);
            const double A=(3.1+12.6*Semilla(B+13u))*(1.+.76*Estado.Cierre)*M;
            const double L=(5.+11.5*Semilla(B+15u))*(1.+1.01*Estado.Cierre)*M;
            const double Rot=.76*std::sin(.01*Z)+.87*(Semilla(B+12u)-.5);
            const double Veta=Ruido(X*.015,P.Z*.0049);
            const FColor Mat=Mezcla(Pigmento(0x811D2A),Pigmento(0xF0C6A1),Suave(.21,.76,.44*Veta+.56*Semilla(B+14u)));
            if (X-A<X0-3. || X+A>P.Derecha(1.)) continue;
            Islote(G.G,V(X,P.Y+Y,Z),A,L,4.8*M,Rot,Mat,B,7);
        }
    }
}
// Eritrocitos trazadores.
// Eritrocitos trazadores. Cada pieza tiene dos concavidades, un borde y una orientación espacial propia.
static void Disco(FAstraPiel& G,V CentroLocal,double Radio,double Ang,double Inclinacion,int32 N,FColor Mat)
{
    const V CX(std::cos(Ang)*std::cos(Inclinacion),std::sin(Inclinacion),std::sin(Ang)*std::cos(Inclinacion));
    const V CZ(-std::sin(Ang),0.,std::cos(Ang));
    const V Eje=CZ^CX;
    const V C0=Desde(CentroLocal);
    const V A=Vector(CX),B=Vector(CZ),Normal=Vector(Eje);
    const double L=Radio*Esc;
    const int32 K=G.V.Num();
    Mat.A=241;
    const FColor CentroMat=Luz(Mat,.78),Lado=Luz(Mat,.87);
    G.Vertice(C0+Normal*(.115*L),Normal,CentroMat);
    G.Vertice(C0-Normal*(.115*L),Normal*(-1.),CentroMat);
    for (int32 J=0;J<N;++J)
    {
        const double T=Vuelta*J/N;
        const V X=A*std::cos(T)+B*std::sin(T);
        const V Z=X*.665;
        G.Vertice(C0+(Z+Normal*.312)*L,Normal,Mat);
        G.Vertice(C0+X*L,X,Lado);
        G.Vertice(C0+(Z-Normal*.312)*L,Normal*(-1.),Mat);
    }
    for(int32 J=0;J<N;++J)
    {
        const int32 A0=K+2+3*J,A1=K+2+3*((J+1)%N);
        G.Cara(K,A1,A0);
        G.Cara(A0,A1,A1+1);G.Cara(A0,A1+1,A0+1);
        G.Cara(A0+1,A1+1,A1+2);G.Cara(A0+1,A1+2,A0+2);
        G.Cara(K+1,A0+2,A1+2);
    }
}
static void Eritrocitos(FAstraPiel& G,const FSecciones& S,double Fase,double Nivel,double H,FMemoriaFlujo* Memoria=nullptr)
{
    const double Hcam=Nivel<2.?12600.:Nivel<3.?8600.*std::pow(1900./8600.,Nivel-2.):1900.*std::pow(55./1900.,Nivel-3.);
    const double Umbral=.5*Hcam;
    const double Objetivo=Hombro*Suave(2.,3.,Nivel);
    const int32 Veces=int32((470.+1500.*Suave(2.42,3.,Nivel)+4310.*Suave(3.,3.61,Nivel))*H/.45+.5);
    const int32 N=Nivel<2.43?5:Nivel<3.24?6:Nivel<3.48?8:10;
    const FColor A=Pigmento(0xDC4332),F=Pigmento(0xF46647);
    for(int32 K=0;K<Veces;++K)
    {
        const uint32 Sem=uint32(K)*31u+17u;
        const double V0=Semilla(Sem+3u);
        const double Perfil=.27+.73*(1.-Cuadrado(Cuadrado(2.*V0-1.)));
        // Mantener la coordenada física entre fotogramas. Al variar la placa, se evalúa la sección
        // actual en la Z anterior antes de avanzar el volumen. Así el glóbulo no retrocede por un cambio de escala.
        const bool Existente=Memoria && K<Memoria->Z.Num();
        const bool Inmovil=Existente && Memoria->Fluido.Paso<=0.;
        const double Anterior=Existente?Memoria->Z[K]:0.;
        double D=0.;
        if (!Inmovil)
        {
            D=Existente?S.Distancia(Anterior)-Memoria->Fluido.Paso*Perfil:Semilla(Sem)*S.Longitud-Fase*Perfil;
            D=Frac(D/S.Longitud)*S.Longitud;
        }
        const int32 J=Inmovil?S.IndiceZ(Anterior):S.Indice(D);
        const FPlano& P=S.P[J];
        const FPlano& Q=S.P[J+1];
        const double T=Inmovil?Unitaria((Anterior-P.Z)/(Q.Z-P.Z)):Unitaria((D-S.Integral[J])/Mayor(.00000001,S.Integral[J+1]-S.Integral[J]));
        const double Z=Inmovil?Anterior:Interp(P.Z,Q.Z,T);
        if (Memoria)
        {
            if (Existente) Memoria->Z[K]=Z;
            else Memoria->Z.Add(Z);
        }
        if (std::abs(P.Z-Objetivo)>Umbral*1.9+700.) continue;
        const double Izq=Interp(P.Borde(1.,0.),Q.Borde(1.,0.),T);
        const double Der=Interp(P.Derecha(1.),Q.Derecha(1.),T);
        if (Der-Izq<13.) continue;
        const double DZ=Q.Z-P.Z;
        const double Margen=6.+4.1*std::abs(Q.Borde(1.,0.)-P.Borde(1.,0.))/DZ;
        if (Der-Izq<Margen+7.) continue;
        const double X=Interp(Izq+Margen,Der-6.,V0);
        const double A0=(X-Izq)/(Der-Izq);
        const double Y=Menor(-3.8,FormaFluida(A0,Der-Izq)+18.+26.*Semilla(Sem+7u));
        const double XFoco=-R+S.P[89].Q;
        if(Nivel>3.04 && (X<XFoco-1.31*Hcam || X>Mayor(-184.,XFoco)+1.31*Hcam)) continue;
        if(std::abs(Z-Objetivo)>.99*Hcam+390.) continue;
        const double R0=3.63+.47*Semilla(Sem+5u);
        const double Ang=Vuelta*Semilla(Sem+6u)+Z*.0023;
        const double Tilt=1.27*std::sin(7.1*Semilla(Sem+8u)+.004*Z);
        const FColor Cl=Mezcla(A,F,Semilla(Sem+12u));
        Disco(G,V(X,Interp(P.Y,Q.Y,T)+Y,Z),R0,Ang,Tilt,N,Cl);
    }
}
static void Rotulos(FAstraDibujo& E,const FEstado& S,double Nivel,bool Cierre)
{
    const bool Placa=S.Placa>.32,Agr=S.Agregado>.25,Rota=S.Rotura>.75;
    auto P=[&](double Z){return FPlano(Z,S,1.);};
    auto Vaso=[&](double Z,double F)
    {
        const auto Q=P(Z);
        return Desde(Interp(Q.Borde(1.,0.),Q.Derecha(1.),F),Q.Y-33.,Z);
    };
    auto Intima=[&](double Z,double F)
    {
        const auto Q=P(Z);
        return Desde(Q.P(-R+Q.Desplaza(0.)*F,0.));
    };
    if (Nivel>1.89 && Nivel<2.14)
    {
        if (Placa)
        {
            E.Rotulo(Intima(-580.,.46),TEXT("Núcleo lipídico"),-1,-1.66,0xFFCA78);
            E.Rotulo(Intima(Hombro,.996),Rota?TEXT("Rotura del casquete"):TEXT("Casquete fibroso"),-1,1.80,0xFFDEAA);
        }
        else
        {
            E.Rotulo(Intima(1380.,0.),TEXT("Íntima"),-1,1.97,0xFEDDB0);
            E.Rotulo(Desde(P(-1090.).P(-R-139.,0.)),TEXT("Capa muscular"),-1,-1.73,0xF69B89);
        }
        if (Agr)
        {
            const auto Q=P(Hombro-72.);
            E.Rotulo(Desde(Q.Borde(1.,0.)-66.,Q.Y+1.,Q.Z),Cierre?TEXT("Trombo oclusivo"):TEXT("Trombo mural"),1,1.86,0xFFAB8B);
        }
        else E.Rotulo(Vaso(1430.,.59),TEXT("Luz arterial"),1,1.65,0xFFBCAF);
        E.Rotulo(Vaso(-1775.,.65),Cierre?TEXT("Sin paso distal"):TEXT("Flujo distal"),1,-2.32,0xF69E85);
    }
    else if (Nivel>2.91 && Nivel<3.095)
    {
        if (Placa)
        {
            E.Rotulo(Intima(Hombro,.999),Rota?TEXT("Borde de rotura"):TEXT("Casquete íntegro"),-1,1.16,0xFFDAA1);
            E.Rotulo(Intima(40.,.53),TEXT("Núcleo de la placa"),-1,-2.39,0xFFD27C);
        }
        else
        {
            E.Rotulo(Intima(Hombro,0.),TEXT("Superficie luminal"),-1,1.54,0xFFE1B6);
            E.Rotulo(Desde(P(127.).P(-R-154.,0.)),TEXT("Túnica media"),-1,-2.41,0xF6A98F);
        }
        if (Agr)
        {
            const auto A=P(Hombro-72.);
            E.Rotulo(Desde(Interp(A.Izquierda(1.,0.),A.Borde(1.,0.),.69),A.Y+8.,A.Z),Cierre?TEXT("Oclusión local"):TEXT("Agregado mural"),1,.79,0xFFB890);
            if (!Cierre) E.Rotulo(Vaso(52.,.48),TEXT("Paso residual"),1,-2.24,0xF99579);
        }
        else E.Rotulo(Vaso(230.,.39),TEXT("Sangre en movimiento"),1,-1.93,0xF79A79);
    }
}
static void Corte(FAstraDibujo& E,double Nivel,double Segundos,double I,double H)
{
    if (!Archivo().Listo) return;
    FAstraPiel& G=E.Piel[0];
    G.V.Reserve(G.V.Num()+56000);
    G.N.Reserve(G.N.Num()+56000);
    G.C.Reserve(G.C.Num()+56000);
    G.I.Reserve(G.I.Num()+296000);
    const FAbertura Abrir(Suave(1.47,1.95,Nivel));
    const FEstado Estado(I);
    const FSecciones S(Estado,Abrir.A);
    FSuperficies Formas(G);
    Vecindad(G,Nivel);
    if (Nivel<2.82) ParedExterna(Formas,S,Abrir);
    if (Abrir.A<=.001) return;
    ParedInterior(Formas,S,Abrir);
    Formas.Acabado=233;
    Estratos(Formas,S,Abrir,true);
    Estratos(Formas,S,Abrir,false);
    auto& Memoria=FlujoVivo();
    Memoria.Proximal.Iniciado=false;
    Memoria.Distal.Iniciado=false;
    if (Memoria.Fluido.Avanzar(Segundos,1890.*FlujoRelativo(H)*S.FactorVelocidad)) Memoria.Z.Reset();
    const double Camino=Memoria.Fluido.Camino;
    Formas.Acabado=241;
    Sangre(Formas,S,Camino,H);
    Trombo(Formas,S);
    Formas.Acabado=233;
    if(Abrir.A>.965) Tejido(Formas,S,Estado,Nivel);
    if(Abrir.A>.35) Eritrocitos(G,S,Camino,Nivel,H,&Memoria);
    Rotulos(E,Estado,Nivel,S.FactorVelocidad==0.);
}
} // Detalle

void ReiniciarFlujo()
{
    Detalle::FlujoVivo().Reiniciar();
}
bool SeccionOCT(double Isquemia,int32 Plano,FSeccionOCT& Salida)
{
    using namespace Detalle;
    if (!Archivo().Listo) return false;
    const FEstado Estado(Etapa(Isquemia));
    const double Z=Hombro-76.+500.*Acota(-1.,1.,Plano);
    const FPlano C(Z,Estado,1.);
    Salida.Longitudinal=Z;
    Salida.Radio=R;
    Salida.RadioSonda=450.;
    Salida.CentroSonda=.5*(C.Borde(1.,0.)-C.X+R);
    Salida.AreaPaso=0.;
    for(int32 J=0;J<192;++J) Salida.Exterior[J]=C.Radio(Vuelta*J/192.,1.);
    double Previo=0.;
    for(int32 J=0;J<=256;++J)
    {
        const double Y=R*J/256.;
        const double K=std::sqrt(Mayor(0.,1.-Cuadrado(Y/R)));
        const double Pared=C.Izquierda(K,Y)-C.X;
        const double Grosor=Mayor(0.,C.Grueso-(C.Q-C.Desplaza(Y)))*K*K;
        Salida.Cobertura[J]=-R*K+C.Q*K*K;
        Salida.Casquete[J]=Pared-Grosor;
        Salida.Pared[J]=Pared;
        Salida.Libre[J]=C.Borde(K,Y)-C.X;
        const double Ancho=R*K-Salida.Libre[J];
        if (J>0) Salida.AreaPaso+=(Previo+Ancho)*R/256.;
        Previo=Ancho;
    }
    // La anatomía permanece accesible al cerrarse el paso. Nunca se simula una sonda dentro del trombo.
    Salida.Cabe=true;
    for(double A=Z;A<=3650. && Salida.Cabe;A+=25.)
    {
        const FPlano F(A,Estado,1.);
        const double Centro=.5*(F.Borde(1.,0.)-F.X+R);
        for(int32 J=0;J<=32;++J)
        {
            const double Y=Salida.RadioSonda*J/32.;
            const double Cuerda=std::sqrt(Mayor(0.,Cuadrado(Salida.RadioSonda)-Y*Y));
            const double K=std::sqrt(Mayor(0.,1.-Cuadrado(Y/R)));
            if (F.Borde(K,Y)-F.X>Centro-Cuerda || R*K<Centro+Cuerda)
            {
                Salida.Cabe=false;break;
            }
        }
    }
    return true;
}
void MarcarPlanoOCT(FAstraDibujo& E,int32 Plano)
{
    using namespace Detalle;
    if(!Archivo().Listo)return;
    const double Z=Hombro-76.+500.*Acota(-1.,1.,Plano);
    const FPlano CorteR(Z,FEstado(0.),1.);
    auto& G=E.Piel[0];
    const FColor Marca=Pigmento(0xB1E8D7),Punta=Pigmento(0xFFF1BA);
    auto Linea=[&](double A,double B,double ZA,double ZB,FColor Tinta)
    {
        const int32 I=G.V.Num();
        G.Vertice(Desde(CorteR.X+A,CorteR.Y+76.,Z+ZA),Ojo,Tinta);
        G.Vertice(Desde(CorteR.X+B,CorteR.Y+76.,Z+ZA),Ojo,Tinta);
        G.Vertice(Desde(CorteR.X+B,CorteR.Y+76.,Z+ZB),Ojo,Tinta);
        G.Vertice(Desde(CorteR.X+A,CorteR.Y+76.,Z+ZB),Ojo,Tinta);
        G.Cara(I,I+2,I+1);G.Cara(I,I+3,I+2);
    };
    const double A=-CorteR.Radio(PiC,1.),B=CorteR.Radio(Vuelta,1.);
    for (int32 J=0;J<26;++J)
    {
        const double X0=Interp(A,B,J/26.),X1=Interp(A,B,(J+.56)/26.);
        Linea(X0,X1,-4.6,4.6,Marca);
    }
    Linea(A-82.,A+86.,-11.,11.,Punta);Linea(B-86.,B+82.,-11.,11.,Punta);
    Linea(A-11.,A+11.,-87.,87.,Punta);Linea(B-11.,B+11.,-87.,87.,Punta);
}
void Epicardio(FAstraDibujo& E)
{
    const auto& F=Detalle::Archivo();
    if (!F.Listo) return;
    auto& G=E.Piel[0];
    TArray<int32> Indice;
    Indice.SetNumUninitialized(F.Puntos.Num());
    G.V.Reserve(G.V.Num()+11500);
    G.N.Reserve(G.N.Num()+11500);
    G.C.Reserve(G.C.Num()+11500);
    G.I.Reserve(G.I.Num()+18485*3);
    for (int32 K=0;K<F.Puntos.Num();K++)
    {
        const auto& P=F.Puntos[K];
        if ((P.Pieza>=1081 && P.Pieza<=1133) || P.Pieza==1139)
        {
            Indice[K]=G.V.Num();
            G.Vertice(P.P,P.N,P.C);
        }
        else Indice[K]=-1;
    }
    for (int32 J=0;J<F.Indices.Num();J+=3)
    {
        const int32 A=Indice[F.Indices[J]],B=Indice[F.Indices[J+1]],C=Indice[F.Indices[J+2]];
        if(A>=0 && B>=0 && C>=0) G.Cara(A,B,C);
    }
}
void Construir(FAstraDibujo& E,double Nivel,double Segundos,double Isquemia,double Hematocrito)
{
    using namespace Detalle;
    const double L=std::isfinite(Nivel)?Acota(0.,4.,Nivel):0.;
    const double T=std::isfinite(Segundos)?Segundos:0.;
    const double I=Etapa(Isquemia),H=Fraccion(Hematocrito);
    if (L<1.46) Corazon(E,L,T,I,H);
    else Corte(E,L,T,I,H);
}
} // AstraCoronariaFocal


#include "AstraCasoCoronaria.inl"

#include "AstraInjerto.inl"
