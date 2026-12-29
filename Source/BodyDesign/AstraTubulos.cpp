#include "AstraEscena.h"

// Comparaciones cualitativas a escala celular. Los iconos de solutos indican
// rutas y cambios de sentido o abundancia. No equivalen a una dosis ni a una
// cantidad concreta y no alteran los datos hemodinámicos del resto del atlas.
namespace AstraTransporteTubular
{
using V=FVector;
using Ruta=TArray<FVector>;
constexpr double Pi=UE_DOUBLE_PI;
constexpr uint32 Oro=0xFFBF4F, Agua=0x71DCEF, Menta=0x8EE5BC, Violeta=0xCF95EF;
constexpr uint32 Proton=0xFF7255, Tejido=0xDE8C81, Plasma=0xAB474D;
constexpr double Apical=2.05, Basal=-1.98;

static double Fase(double U) { return U-FMath::FloorToDouble(U); }
static double Paso(double U,double A,double B) { return FMath::SmoothStep(A,B,U); }
static double Onda(double X) { return .08*FMath::Sin(X*.97)+.028*FMath::Cos(2.1*X); }

struct FPlano
{
    FAstraEscena& D;
    double Esc;
    V Centro;
    FPlano(FAstraEscena& Mundo,double Aumento=1.,V Foco=V::ZeroVector)
        :D(Mundo),Esc(Aumento),Centro(Foco){}
    V Pos(V P)const{return (P-Centro)*Esc;}
    void Bola(V P,V R,uint32 Tinte,int32 N=12,FRotator Ang=FRotator::ZeroRotator)const
    {
        D.Bola(Pos(P),R*Esc,Tinte,Ang,N);
    }
    void Punto(V P,double R,uint32 Tinte,int32 N=8)const
    {
        Bola(P,V(R),Tinte,N);
    }
    void Tubo(Ruta P,double R,uint32 Tinte,int32 N=8)const
    {
        for(V& Q:P) Q=Pos(Q);
        D.Tubo(P,R*Esc,Tinte,N);
    }
    void Nombre(V P,const FString& Txt,int32 Lado,double Z,uint32 Color=Menta)const
    {
        D.Rotulo(Pos(P),Txt,Lado,Z,Color);
    }
    void Hematie(V P,double R,double F)const
    {
        D.Hematie(Pos(P),R*Esc,.77,FRotator(11.*FMath::Sin(F),14.,53.+16.*FMath::Sin(1.7*F)));
    }
};

static Ruta Elipse(V O,double A,double B,int32 N=32,double Ini=0.,double Amplitud=2.*Pi)
{
    Ruta R;R.Reserve(N+1);
    for(int32 j=0;j<=N;++j)
    {
        const double Ang=Ini+Amplitud*j/N;
        R.Add(O+V(A*FMath::Cos(Ang),0.,B*FMath::Sin(Ang)));
    }
    return R;
}
static V Trayectoria(const Ruta& R,double U)
{
    const double F=U*(R.Num()-1);
    const int32 I=FMath::Clamp(FMath::FloorToInt(F),0,R.Num()-2);
    return FMath::Lerp(R[I],R[I+1],F-I);
}
static void Solutos(const FPlano& P,const Ruta& R,double T,uint32 Color,int32 N,double Radio)
{
    for(int32 j=0;j<N;++j)
    {
        const double U=Fase(T+double(j)/N);
        const double Tam=Radio*(.1+.9*Paso(U,0.,.06)*(1.-Paso(U,.94,1.)));
        P.Punto(Trayectoria(R,U),Tam,Color,10);
    }
}
static void Flecha(const FPlano& P,V Inicio,V Fin,uint32 Tinte)
{
    const V Eje=(Fin-Inicio).GetSafeNormal(), Lado=Eje^V(0.,1.,0.);
    const V C=Fin-Eje*.33;
    P.Tubo({Inicio,Fin},.034,Tinte);
    P.Tubo({C+Lado*.15,Fin,C-Lado*.15},.048,Tinte);
}

// Corte longitudinal de una pared. Las células se apoyan sobre el intersticio.
// La cara apical mira al flujo tubular de izquierda a derecha.
static void Franja(const FPlano& P,double Z0,double Z1,double Y,uint32 Tinte)
{
    TArray<V> Vert;
    TArray<int32> Caras;
    for(int32 j=0;j<=64;++j)
    {
        const double X=-11.+22.*j/64.;
        for(int32 k=0;k<=6;++k)
        {
            const double F=double(k)/6.;
            Vert.Add(P.Pos(V(X,Y+.27*FMath::Sin(Pi*F)+.125*FMath::Cos(X*.52),
                             FMath::Lerp(Z0,Z1,F)+Onda(X))));
            if(!k||!j) continue;
            const int32 A=Vert.Num()-9;
            Caras.Append({A,A+1,A+7,A+7,A+1,A+8});
        }
    }
    P.D.Malla(Vert,Caras,Tinte);
}
static void Mitocondria(const FPlano& P,V O,double A)
{
    const FRotator Giro(A,0.,0.);
    P.Bola(O,V(.89,.38,.39),0xB35544,18,Giro);
    Ruta Crestas;
    for(int32 j=0;j<=10;++j)
    {
        const double X=(j-5.)*.132;
        Crestas.Add(O+Giro.RotateVector(V(X,.39-.25*X*X,(j%2?.18:-.15))));
    }
    P.Tubo(Crestas,.04,0xFFB478);
}
static void Epitelio(const FPlano& P,int32 Tipo)
{
    const double T=P.D.T;
    Franja(P,Basal,Apical,-.97,Tipo==1?0x514152:0x693F48);
    Franja(P,-4.24,-3.15,-.54,0x742E39);
    for(int32 j=0;j<4;++j)
    {
        const double Z=j==0?Apical:j==1?Basal:j==2?-3.15:-4.24;
        Ruta R;
        for(int32 k=0;k<=90;++k)
        {
            const double X=-11.+22.*k/90.;
            R.Add(V(X,-.13,Z+Onda(X)));
        }
        P.Tubo(R,j<2?.116:.078,j<2?Tejido:Plasma,10);
    }
    for(int32 k=0;k<85;++k)
    {
        const double X=(k-42.)*.253;
        const V Arriba(X,.01,Apical+Onda(X));
        P.Bola(Arriba,V(.112,.14,.122),k%3?0xECAD8D:0xDB9380,8);
        P.Bola(V(X,.01,Basal+Onda(X)),V(.11,.14,.117),0xCD8D87,8);
        if(!Tipo)
        {
            const double A=.56+.12*FMath::Cos(k*.9);
            P.Tubo({Arriba,Arriba+V(.01,.0,.26),Arriba+V(.10,.01,A)},.084,0xD4846B,6);
            P.Punto(Arriba+V(.10,.01,A),.085,0xEFB58C,6);
        }
    }
    for(double X:{-7.75,7.75})
    {
        Ruta Junta;
        for(int32 j=0;j<15;++j)
            Junta.Add(V(X+.075*FMath::Sin(j*2.7),-.3,Basal+(Apical-Basal)*j/14.));
        P.Tubo(Junta,.082,0xAC6864);
        P.Bola(V(X,-.22,Apical-.24),V(.21,.26,.2),0xF6BF98,10);
    }
    const double XN=Tipo==0?3.08:-5.75;
    const V Nucleo(XN,-.23,-.06);
    P.Bola(Nucleo,V(1.27,.48,1.04),0x81557D,20);
    P.Bola(Nucleo+V(-.3,.424,.16),V(.41,.14,.34),0xAC77A0,14);
    for(int32 k=0;k<10;++k)
    {
        const double U=2.*Pi*k/10.;
        P.Punto(Nucleo+V(.82*FMath::Cos(U),.37,.63*FMath::Sin(U)),.069,0xBE89AC,7);
    }
    Mitocondria(P,V(Tipo==0?-2.8:6.1,-.13,-.39),-26.);
    Mitocondria(P,V(Tipo==0?6.7:-2.7,-.16,.64),19.);
    for(int32 k=0;k<10;++k)
    {
        const double U=Fase(T*.085+k*.1),X=10.9-21.8*U;
        P.Hematie(V(X,.025,-3.69+Onda(X)+.088*FMath::Sin(19.*U)),.436,17.*U);
    }
    for(int32 k=0;k<29;++k)
    {
        const double U=Fase(k*.38197),X=U*21.-10.5;
        P.Punto(V(X,-.34,-1.5+3.*Fase(k*.713+.15)),.038+.025*FMath::Sin(k*.5),0xD39185,6);
    }
}
static void Transportador(const FPlano& P,V O,uint32 Tinte,bool Activo,double F)
{
    const uint32 C=Activo?Tinte:0x666B7D;
    const double A=Activo?(.29+.04*FMath::Sin(3.*F)):.17;
    P.Bola(O+V(-A,0.,.02),V(.19,.25,.55),C,14,FRotator(9.,.0,.0));
    P.Bola(O+V(A,0.,-.02),V(.19,.25,.55),C,14,FRotator(9.,.0,.0));
    P.Bola(O+V(.0,-.24,.0),V(.36,.14,.36),C,12);
    if(!Activo) P.Tubo({O+V(-.39,.32,-.36),O+V(.39,.32,.36)},.047,Proton);
}

static void CompararMuestras(FAstraEscena& E)
{
    const FPlano P(E);
    for(int32 Tipo=0;Tipo<2;++Tipo)
    {
        const double X=Tipo?3.45:-3.45;
        Ruta Arco=Elipse(V(X,0.,-2.34),1.47,1.38,40,Pi,Pi);
        Arco.Insert(V(X-1.47,0.,3.31),0);
        Arco.Add(V(X+1.47,0.,3.31));
        P.Tubo(Arco,.082,0xBADDE4,10);
        P.Tubo(Elipse(V(X,0.,3.31),1.47,.32),.09,0xCDEAF1,10);
        P.Tubo({V(X-1.15,.1,2.83),V(X-1.15,.1,-1.92)},.03,0xD6ECF1);
        for(int32 j=0;j<15;++j)
        {
            const double R=Fase(j*.618+.15),X0=X+.86*FMath::Cos(2.4*j+E.T*.09);
            const V Pos(X0,.48*FMath::Sin(j*2.4),-2.82+R*4.59+.14*FMath::Sin(E.T*.74+j));
            if(Tipo) P.Punto(Pos,.16,Agua,12);
            else P.Hematie(Pos,.385,j+E.T*.16);
        }
        for(int32 j=0;j<7;++j)
        {
            const double A=j*2.4+E.T*.15;
            P.Punto(V(X+.78*FMath::Sin(A),.9,-2.32+j*.67+.1*FMath::Cos(E.T*.91+j)),.158,Oro,12);
        }
        for(int32 j=0;j<7;++j)
            P.Tubo({V(X+1.14,.1,-1.9+j*.65),V(X+1.44,.1,-1.9+j*.65)},.03,0xA9C3CF,6);
    }
    P.Nombre(V(-3.43,.9,.3),TEXT("Glucosa en sangre"),-1,4.35,Oro);
    P.Nombre(V(3.43,.9,.3),TEXT("Glucosa en orina"),1,4.35,Oro);
    E.Dato(TEXT("Estudio de 2015"),TEXT("8 participantes"));
    E.Dato(TEXT("Tras una comida"),TEXT("Se compararon las muestras"));
    E.Dato(TEXT("Representación"),TEXT("Partículas sin escala"),Oro);
}
static void Glucosuria(FAstraEscena& E)
{
    if(E.Frase>=8){CompararMuestras(E);return;}
    const double T=E.T,U=E.Frase+E.Fase;
    const double Carga=Paso(U,3.,3.7)*(1.-Paso(U,6.,6.45));
    const double Perdida=Paso(U,6.15,6.9);
    const double Acerca=Paso(U,1.4,2.1)*(1.-Paso(U,4.4,5.));
    const FPlano P(E,1.+.132*Acerca,V(0.,0.,.55*Acerca));
    Epitelio(P,0);
    const double Ritmo=FMath::Clamp(E.Flujo.Filtrado/120.,.54,1.43);
    for(int32 k=0;k<3;++k)
    {
        const double X=-5.8+5.6*k;
        const bool Activo=k==0 || Perdida<.23+.34*k;
        const V A(X,.55,Apical+Onda(X)),B(X+.62,.55,Basal+Onda(X+.62));
        Transportador(P,A,0x68C5D2,Activo,T+k);
        Transportador(P,B,0xBA8CD2,true,T+.6*k);
        if(Activo)
        {
            const Ruta R={V(-10.8,.62,3.3+.315*k),V(-8.+k*3.,.8,3.58+.20*k),
                V(X-.49,.83,3.18),A+V(.0,.31,.0),V(X+.08,.84,.88),V(X+.54,.84,-.58),
                B+V(.0,.31,.0),V(X+.64,.81,-2.93),V(X+.25,.8,-3.61)};
            Solutos(P,R,T*.136*Ritmo+.21*k,Oro,5,.163);
            const Ruta Na={R[1]+V(.0,.0,.24),R[2]+V(.25,.0,.2),R[3]+V(-.18,.0,.0),R[4]+V(-.27,.0,.04)};
            Solutos(P,Na,T*.29*Ritmo+.25*k,Agua,2,.112);
        }
    }
    const double Exceso=FMath::Max(Carga,Perdida);
    for(int32 j=0;j<16;++j)
    {
        const double F=Fase(T*.156*Ritmo+j*.618034);
        if(Exceso>.03)
            P.Punto(V(-10.8+F*21.6,1.,3.63+.4*FMath::Sin(14.*F+3.7*j)),.163*Exceso,Oro,10);
        const double A=Fase(F+.29);
        P.Punto(V(-10.7+A*21.4,.35,3.62+.58*FMath::Sin(j*2.4+A*9.)),.07+.036*Carga,Agua,8);
    }
    if(Exceso>.5) Flecha(P,V(5.65,.85,4.01),V(8.63,.85,4.01),Oro);
    P.Nombre(V(-5.8,.7,2.1),TEXT("Sodio y glucosa"),-1,4.8,Agua);
    P.Nombre(V(-5.18,.7,-1.96),TEXT("Regreso a la sangre"),-1,-4.53,Violeta);
    P.Nombre(V(5.4,.7,2.1),Perdida>.6?TEXT("Menos transporte"):TEXT("Túbulo proximal"),1,2.3,
             Perdida>.6?Proton:Menta);
    if(Exceso>.5) P.Nombre(V(8.6,.85,4.01),TEXT("Glucosa hacia la orina"),1,5.35,Oro);
    E.Dato(TEXT("Glucemia del ejemplo"),Carga>.45?TEXT("Elevada"):TEXT("En rango habitual"),Oro);
    E.Dato(TEXT("Transporte tubular"),Perdida>.6?TEXT("Capacidad reducida"):
           Carga>.45?TEXT("Al límite"):TEXT("Capacidad suficiente"));
    E.Dato(TEXT("Salida de glucosa"),Exceso>.5?TEXT("Aumenta en la orina"):TEXT("Casi toda vuelve"),Oro);
}

static void Colector(FAstraEscena& E)
{
    const double T=E.T,U=E.Frase+E.Fase;
    const double Ligando=Paso(U,1.,1.72);
    const double Receptor=1.-Paso(U,7.1,7.68);
    const double Retirada=Paso(U,6.22,6.72)*(1.-Paso(U,7.,7.42));
    const double Senal=Ligando*(1.-Retirada);
    const double Respuesta=Paso(U,2.38,3.03)*Receptor*(1.-Retirada);
    const bool Observacion=E.Frase==5||E.Frase==6;
    const double Lente=Paso(U,4.68,5.2)*(1.-Paso(U,6.63,7.08));
    const FPlano P(E,1.+.43*Lente,V(.91*Lente,0.,1.49*Lente));
    Epitelio(P,1);
    const V Recept(-3.45,.65,Basal);
    Transportador(P,Recept,Violeta,Receptor>.44,T);
    if(Senal>.04)
    {
        Solutos(P,{V(-8.8,.82,-3.59),V(-4.8,.85,-3.68),V(-3.51,.84,-3.12),Recept+V(0.,.18,-.41)},
                T*.325,Violeta,3,.173*Senal);
        P.Punto(Recept+V(0.,.27,-.47),.21*Senal,Violeta,12);
    }
    for(int32 k=0;k<3;++k)
    {
        const double X=-.85+2.77*k;
        const double Fusion=Paso(U,2.95+.2*k,3.65+.23*k)*(1.-Retirada)*Receptor;
        const V A(X,.52,Apical+Onda(X));
        const V B(X+.17,.54,Basal+Onda(X+.17));
        const V Centro=FMath::Lerp(V(X-.23,.53,-.22+.19*k),A-V(.0,0.,.48),Fusion);
        const V Canal=FMath::Lerp(Centro+V(.0,.08,.5),A,Fusion);
        if(Fusion<.98)
        {
            P.Bola(Centro,V(.59,.19,.55)*(1.-.18*Fusion),0x385F7D,18);
            P.Tubo(Elipse(Centro+V(.0,.2,.0),.59,.55),.054,0x79B0C3);
        }
        Transportador(P,Canal,0x55C8D7,true,T+k);
        Transportador(P,B,0x599FB1,true,T+k*.5);
        if(Respuesta>.1)
        {
            Solutos(P,{Recept+V(.0,.23,.31),V(-2.72,.79,-.91),
                V(X-.48,.8,-.66),Centro+V(0.,.22,0.)},T*.274+k*.21,Menta,4,.079*Respuesta);
        }
        if(Fusion>.15)
        {
            const Ruta AguaCel={V(X-1.78,.86,3.74),V(X-.32,.89,3.39),A+V(0.,.34,0.),
                V(X,.88,.79),V(X+.08,.86,-.76),B+V(.0,.34,.0),V(X+.17,.86,-2.91),V(X+.08,.81,-3.67)};
            Solutos(P,AguaCel,T*.173+k*.13,Agua,6,.149*Fusion);
        }
        if(Observacion)
        {
            for(int32 j=0;j<5;++j)
                P.Punto(Canal+V((j-2.)*.13,.42,.04+.08*(j%2)),.06,Oro);
        }
    }
    for(int32 j=0;j<30;++j)
    {
        const double U0=Fase(T*.165+.618*j);
        const double X=-10.8+21.6*U0;
        const double R=.141*(1.-.81*Respuesta*Paso(X,-2.,6.));
        P.Punto(V(X,.44,3.61+.54*FMath::Sin(U0*11.+3.61*j)),R,Agua,8);
    }
    if(Observacion)
    {
        P.Nombre(V(-.85,.92,2.05),TEXT("Membrana apical"),-1,4.1,Agua);
        P.Nombre(V(1.92,.94,2.05-1.55*Retirada),TEXT("Marca del canal"),1,2.8,Oro);
        E.Dato(TEXT("Experimento de 1995"),TEXT("Conducto de rata"));
        E.Dato(TEXT("Marca de acuaporinas"),Retirada<.5?TEXT("En la membrana"):TEXT("En vesículas"),Oro);
        E.Dato(TEXT("Paso de agua"),Retirada<.5?TEXT("Aumenta"):TEXT("Disminuye"),Agua);
    }
    else
    {
        P.Nombre(Recept,Receptor>.44?TEXT("Receptor V2"):TEXT("Receptor alterado"),-1,-3.62,Violeta);
        P.Nombre(V(-4.83,.85,-3.65),Senal>.35?TEXT("Vasopresina"):TEXT("Capilar"),-1,-5.65,Violeta);
        P.Nombre(V(4.69,.7,.65+1.37*Respuesta),Respuesta>.5?TEXT("Acuaporina 2"):TEXT("Canales en vesículas"),1,3.27,Agua);
        P.Nombre(V(6.92,.48,3.67),TEXT("Conducto colector"),1,5.45,Agua);
        E.Dato(TEXT("Señal de vasopresina"),Senal<.35?TEXT("Al inicio"):TEXT("Llega por la sangre"),Violeta);
        E.Dato(TEXT("Paso de agua"),Respuesta>.7?TEXT("Hacia la sangre"):TEXT("Limitado"),Agua);
        E.Dato(TEXT("Orina"),Respuesta>.7?TEXT("Más concentrada"):TEXT("Más diluida"),Menta);
    }
}

static void Bomba(const FPlano& P,double X,bool Funciona,bool Tincion)
{
    const V Base(X,.56,Apical+Onda(X));
    if(!Funciona)
    {
        if(!Tincion)
        {
            P.Bola(Base,V(.43,.21,.28),0x76697B);
            P.Tubo({Base+V(-.36,.36,-.36),Base+V(.36,.36,.36)},.065,Proton);
        }
        return;
    }
    P.Bola(Base,V(.4,.25,.37),0x6779B0,14);
    P.Tubo({Base,Base-V(.0,.0,.74)},.102,0xCC9257);
    const V Cabeza=Base-V(.0,.0,.78);
    for(int32 j=0;j<6;++j)
    {
        const double A=j*Pi/3.+P.D.T*1.07;
        P.Bola(Cabeza+V(.29*FMath::Cos(A),.21*FMath::Sin(A),.0),V(.199,.165,.354),
               Tincion?Oro:j%2?0x74D7C4:0x419C9F,12);
    }
}
static void Dioxido(const FPlano& P,V Centro,double U)
{
    const V Lado(.18*FMath::Cos(U),0.,.18*FMath::Sin(U));
    P.Punto(Centro,.129,0x635579,10);
    P.Punto(Centro-Lado,.108,Proton,10);
    P.Punto(Centro+Lado,.108,Proton,10);
}
static void Respiracion(FAstraEscena& E)
{
    const double R=2.89+.32*FMath::Sin(1.98*E.T);
    const V Centro(.0,-.45,-.57);
    const FPlano P(E,1.+.07*Paso(E.Frase+E.Fase,7.25,8.68));
    // Corte del saco alveolar. El dióxido de carbono cruza desde la red capilar
    // hasta el espacio aéreo. La compensación no modifica el defecto tubular.
    for(int32 j=0;j<9;++j)
    {
        const double A=1.99+j*.68;
        const V O=Centro+V(R*1.21*FMath::Cos(A),-.98,R*.87*FMath::Sin(A));
        P.Bola(O,V(.44,.38,.35)*R,j%2?0xAD625F:0xD38178,20);
    }
    P.Bola(Centro-V(.0,.68,.0),V(1.22,.55,.975)*R,0xC47E71,30);
    P.Bola(Centro+V(.0,.51,.0),V(1.04,.17,.827)*R,0x703B4B,28);
    P.Tubo(Elipse(Centro+V(.0,.72,.0),R*1.045,R*.842,62,1.83,5.77),.156,0xFEBA97,12);
    for(int32 Lado:{-1,1})
    {
        const double X=Lado*.72;
        P.Tubo({V(X,.13,1.68),V(X,.12,3.02),V(X+.17,.03,4.05),V(X+.03,.0,5.04)},.21,0xD99B82,12);
    }
    for(int32 k=0;k<3;++k)
    {
        Ruta Ramo;
        for(int32 j=0;j<=60;++j)
        {
            const double A=2.21+5.06*j/60.;
            const double Q=R+.324*k+.14*FMath::Sin(8.*A+k*2.);
            Ramo.Add(Centro+V(Q*1.147*FMath::Cos(A),.91+.13*FMath::Cos(9.*A+k),Q*.9*FMath::Sin(A)));
        }
        P.Tubo(Ramo,.126,k==2?0xAA4759:0xB35360,8);
        for(int32 j=0;j<5;++j)
        {
            const double W=Fase(.11*E.T+j*.2+k*.037);
            P.Hematie(Trayectoria(Ramo,W)+V(0.,.245,.0),.21,38.*W);
        }
    }
    for(int32 j=0;j<13;++j)
    {
        const double A=2.68+4.22*Fase(j*.618034);
        const V Q=V(R*1.14*FMath::Cos(A),.0,R*.90*FMath::Sin(A));
        const V Inicio=Centro+Q+V(0.,1.66,0.);
        const Ruta Gas={Inicio,Inicio-Q*.32,Centro+Q*.39+V(.0,1.71,.0),
            V(.46*FMath::Cos(A),1.16,.77),V(.45*FMath::Cos(A),1.18,2.81),V(.41*FMath::Cos(A),1.16,4.92)};
        const double U=Fase(E.T*.165+j*.618034);
        Dioxido(P,Trayectoria(Gas,U),E.T*.99+3.1*j);
    }
    Flecha(P,V(1.32,.43,2.48),V(1.32,.43,4.71),Menta);
    P.Nombre(V(-3.91,.87,-.7),TEXT("Capilar pulmonar"),-1,-2.32,0xFF9882);
    P.Nombre(V(-1.72,1.24,.1),TEXT("CO₂ hacia el alvéolo"),-1,3.88,Oro);
    P.Nombre(V(.64,.92,3.35),TEXT("Aire espirado"),1,4.68,Agua);
    P.Nombre(V(2.68,.31,-1.2),TEXT("Pared alveolar"),1,-2.2,0xFFC29B);
    E.Dato(TEXT("Respuesta respiratoria"),TEXT("Más ventilación"),Agua);
    E.Dato(TEXT("CO₂ arterial"),TEXT("Disminuye"));
    E.Dato(TEXT("Defecto tubular"),TEXT("Persiste"),Proton);
}

static void Acidosis(FAstraEscena& E)
{
    if(E.Frase>=7){Respiracion(E);return;}
    const double U=E.Frase+E.Fase,T=E.T;
    const bool Tincion=E.Frase==4;
    const bool Menor=U>=3.35;
    const double Lente=Paso(U,.52,1.14)*(1.-Paso(U,2.27,3.02));
    const FPlano P(E,1.+.22*Lente,V(.0,.0,.94*Lente));
    Epitelio(P,2);
    for(int32 k=0;k<3;++k)
    {
        const double X=-3.55+k*3.55;
        const bool Activa=Tincion?k==0:!Menor||k==1;
        Bomba(P,X,Activa,Tincion);
        const V Abajo(X+.61,.62,Basal);
        Transportador(P,Abajo,0x619CC4,true,T+k);
        if(Activa&&!Tincion)
        {
            const Ruta R={V(X,.94,.1),V(X,.98,.92),V(X,.99,Apical),V(X,.97,2.79),V(X+.22,.95,3.49)};
            Solutos(P,R,T*.223+k*.21,Proton,4,.133);
            Solutos(P,{V(X+.13,.89,.08),V(X+.64,.87,-.91),Abajo+V(0.,.28,.0),V(X+.88,.83,-3.58)},
                    T*.181+k*.17,Agua,4,.16);
            Solutos(P,{V(X+.41,.87,-3.18),Abajo+V(-.15,.34,.0),V(X+.42,.81,-.75)},
                    T*.28+k*.25,Violeta,3,.09);
        }
    }
    if(Tincion)
    {
        P.Tubo({V(-1.53,1.3,3.51),V(-1.53,1.3,-1.51)},.026,0xEAD9AF);
        P.Nombre(V(-3.55,.87,1.35),TEXT("Control con marca"),-1,4.12,Oro);
        P.Nombre(V(3.55,.87,2.04),TEXT("Sin marca detectable"),1,4.12,Proton);
        E.Dato(TEXT("Tejido renal"),TEXT("Recreación de la tinción"),Oro);
        E.Dato(TEXT("Estudio de 1998"),TEXT("Dos personas afectadas"));
        E.Dato(TEXT("Proteína buscada"),TEXT("Bomba de protones"));
        return;
    }
    for(int32 k=0;k<17;++k)
    {
        const double A=Fase(T*.119+k*.618034);
        const V O(-10.7+A*21.4,.85,3.63+.245*FMath::Sin(14.*A+3.17*k));
        P.Punto(O,.162,Menta,10);
        if((!Menor&&O.X>-3.4)||(Menor&&O.X>.0&&k%3==0))
            P.Punto(O+V(-.11,.1,.13),.112,Proton);
    }
    P.Nombre(V(-3.55,.7,1.82),Menor?TEXT("Secreción reducida"):TEXT("Bomba de protones"),-1,3.59,Proton);
    P.Nombre(V(3.11,.89,3.66),TEXT("Fosfato en el túbulo"),1,4.47);
    P.Nombre(V(.62,.89,-2.05),TEXT("Bicarbonato"),1,-3.69,Agua);
    P.Nombre(V(-4.3,.10,-3.66),TEXT("Sangre"),-1,-4.62,0xFF998C);
    E.Dato(TEXT("Excreción de ácido"),Menor?TEXT("Disminuye"):TEXT("Conservada"),Proton);
    E.Dato(TEXT("Bicarbonato en sangre"),Menor?TEXT("Tiende a disminuir"):TEXT("Se repone"),Agua);
    E.Dato(TEXT("Orina"),Menor?TEXT("Poco ácida para la carga"):TEXT("Se acidifica"));
}
}

void AstraTubulos(FAstraEscena& E)
{
    if(E.Id==TEXT("r_glucosuria")) AstraTransporteTubular::Glucosuria(E);
    else if(E.Id==TEXT("r_concentracion")) AstraTransporteTubular::Colector(E);
    else if(E.Id==TEXT("r_acidosis")) AstraTransporteTubular::Acidosis(E);
}

