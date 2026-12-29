// Anatomy Astra · del capilar del sóleo al interior de un hematíe.
// Geometría didáctica y reversible. No estima saturación, flujo, riesgo ni respuesta clínica.
// Las envolventes de las cuatro cadenas proceden de 2HBS. No se reconstruye una fibra atómica.
#include "AstraDibujo.h"

void AstraViaMusculo(FAstraDibujo& E,double Nivel);

namespace AstraVivoHb
{
using V=FVector;
using Esc=FAstraDibujo;
constexpr double Tau=6.28318530717958647692;
constexpr uint32 Coral=0xFFA88B, Amarillo=0xFAD28C, Aqua=0x78D7CA, Lila=0xD2B7F0;
static double Unidad(double X){return FMath::Clamp(X,0.,1.);}
static double S(double X,double A,double B)
{
    const double Y=Unidad((X-A)/(B-A));
    return Y*Y*(3.-2.*Y);
}
static double Mezcla(double A,double B,double Q){return A+(B-A)*Q;}
static V Mezcla(const V& A,const V& B,double Q){return A+(B-A)*Q;}
static double Ciclo(double T){return T-FMath::FloorToDouble(T);}
static double Eje(double X){return 3.2+.16*FMath::Sin(.52*X);}
static FColor Tinta(const FLinearColor& C,double K=1.)
{
    return FLinearColor(float(C.R*K),float(C.G*K),float(C.B*K),1.f).ToFColor(false);
}
static FLinearColor Combina(const FLinearColor& A,const FLinearColor& B,double T)
{
    return FMath::Lerp(A,B,float(Unidad(T)));
}

// Se aprovecha la sección real de la escena m_paso. Solo se interceptan las siete
// llamadas Hematie y los rótulos. No se infiere dónde acaba la pared contando triángulos.
struct FAnterior
{
    V Centro=V::ZeroVector;
    double Radio=1.,Sat=.9;
    FRotator Ang=FRotator::ZeroRotator;
};
struct FSeccion final : FAstraEscena
{
    Esc& D;
    FAnterior Fila[7];
    int32 Num=0,FinPared=0;
    double Gas;
    FSeccion(Esc& Destino,double Nivel):D(Destino),Gas(1.-S(Nivel,5.31,5.63))
    {
        T=D.T;Flujo=D.Flujo;Id=TEXT("m_paso");
        Frase=0;Fase=0.;U=0.;
    }
    void Hematie(V Centro,double Radio,double Sat,FRotator Ang) override
    {
        if(Num==0)FinPared=D.Piel[0].V.Num();
        if(Num<7)Fila[Num++]={Centro,Radio,Sat,Ang};
    }
    void Bola(V Centro,V Radios,uint32 RGB,FRotator Ang,int32 N) override
    {
        const bool Oxigeno=RGB==0x82EAF5 || RGB==0x57D1EA;
        if(!Oxigeno || Gas>.003)D.Bola(Centro,Oxigeno?Radios*Gas:Radios,RGB,Ang,N);
    }
    void Tubo(const TArray<V>& P,double R,uint32 RGB,int32 N) override{D.Tubo(P,R,RGB,N);}
    void Caja(V P,V R,uint32 RGB,FRotator A) override{D.Caja(P,R,RGB,A);}
    void Malla(const TArray<V>& P,const TArray<int32>& I,uint32 RGB) override{D.Malla(P,I,RGB);}
    void Rotulo(V,const FString&,int32,double,uint32) override{}
    void Dato(const FString&,const FString&,uint32) override{}
    void Anatomia(const TArray<int32>&,V,double,double,double,int32) override{}
    void Tomografia(const FString&,V,double,uint32) override{}
};

// F transforma la bola unitaria en un disco bicóncavo o en una de las
// posibles morfologías falciformes. La línea de flexión se curva en tres
// dimensiones y el espesor se corrige con la integral del jacobiano.
// En C=0 reproduce exactamente el perfil empleado en FAstraDibujo::Hematie.
struct FDisco
{
    V P;
    FQuat Q;
    double R,C,L,K;
    FDisco(const V& Centro,const FQuat& Ang,double Radio,double Deformacion)
        :P(Centro),Q(Ang),R(Radio),C(Deformacion),L(1.+.54*C)
    {
        // Medias sobre la bola de H y de x² H para los perfiles extremos.
        constexpr double H0=.68*(.207+2.003*.4-1.123*8./35.);
        constexpr double H1=.70-.225*.2;
        constexpr double M0=.68*(.207*.2+2.003*4./35.-1.123*8./105.);
        constexpr double M1=.70*.2-.225*3./35.;
        K=H0/(L*((1.-.455*C)*Mezcla(H0,H1,C)-.215*C*Mezcla(M0,M1,C)));
    }
    V Local(double X,double Y,double Z,V* Normal=nullptr)const
    {
        const double XX=X*X,U=XX+Y*Y;
        const double B=1.-C*(.455+.215*XX);
        const double F=K*Mezcla(.68*(.207+2.003*U-1.123*U*U),.70-.225*XX,C);
        const double Arco=C*(.275-.940*XX-.170*XX*XX);
        const double Sesgo=C*.088*X*XX;
        if(Normal){
            // Inversa transpuesta del jacobiano triangular aplicada a la esfera.
            const double Fx=K*2.*X*Mezcla(.68*(2.003-2.246*U),-.225,C);
            const double Fy=K*2.*Y*(1.-C)*.68*(2.003-2.246*U);
            const double Nz=Z/F,Ny=(Y-Nz*Fy*Z)/B;
            const double Dxy=C*X*(-.430*Y-1.88-.68*XX);
            const double Nx=(X-Ny*Dxy-Nz*(Fx*Z+C*.264*XX))/L;
            *Normal=Q.RotateVector(V(Nx,Ny,Nz).GetSafeNormal());
        }
        return P+Q.RotateVector(V(X*L,Y*B+Arco,Z*F+Sesgo)*R);
    }
    V Linea(double X,double Desvio=0.,double Fondo=0.)const
    {
        const double A=X/L;
        return Local(A,0.,0.)+Q.RotateVector(V(0.,Desvio,Fondo)*R);
    }
    V Superficie(double Azimut,double Latitud)const
    {
        const double Rad=FMath::Cos(Latitud);
        return Local(Rad*FMath::Cos(Azimut),Rad*FMath::Sin(Azimut),FMath::Sin(Latitud));
    }
};

// Una única cima por polo, sin triángulos de área nula ni costura duplicada.
static void Unir(FAstraPiel& G,int32 A,int32 B,int32 M,bool Abajo,bool Arriba,bool Dentro)
{
    auto Tri=[&G,Dentro](int32 I,int32 J,int32 K){
        if(Dentro)G.Cara(I,K,J);
        else G.Cara(I,J,K);
    };
    for(int32 J=0;J<M;++J){
        const int32 K=(J+1)%M;
        if(Abajo)Tri(A,B+K,B+J);
        else if(Arriba)Tri(A+J,A+K,B);
        else{
            Tri(A+J,A+K,B+K);
            Tri(A+J,B+K,B+J);
        }
    }
}
static void Membrana(Esc& E,const FDisco& D,double Sat,double Detalle,double Abrir,bool Principal)
{
    auto& G=E.Piel[0];
    const bool Corte=Abrir>.002;
    const double Tope=Mezcla(.25*Tau,.332,Abrir);
    const int32 M=Principal?88:28,H=Principal?44:16;
    const FLinearColor Base=Combina(AstraColor(0x761C36),AstraColor(0xE13227),Sat);
    const FLinearColor Canto=AstraColor(0xF57960),Fondo=AstraColor(0x60152F);
    const FLinearColor Sangre=Combina(AstraColor(Principal?0xE4383A:0xB32639),
                                      AstraColor(Principal?0xCE2A47:0x9A1C35),D.C);
    int32 Labio[2]={0,0};
    for(int32 Cara=0;Cara<=(Corte?1:0);++Cara){
        const bool Dentro=Cara!=0;
        int32 Ant=0;
        for(int32 I=0;I<=H;++I){
            const int32 Inicio=G.V.Num();
            const bool Cima=I==H && !Corte;
            const double A=Mezcla(-.25*Tau,Tope,double(I)/H);
            const double Z=FMath::Sin(A),r=FMath::Cos(A);
            for(int32 J=0;J<(I==0 || Cima?1:M);++J){
                const double U=Tau*J/M;
                const double X=r*FMath::Cos(U),Y=r*FMath::Sin(U);
                V Normal;
                V P=D.Local(X,Y,Z,&Normal);
                const double Borde=S(r,.73,1.);
                const double Hondo=(1.-D.C)*(1.-S(r,.04,.71));
                const double Brillo=(.5+.5*FMath::Sin(5.*U+X*1.43+Z*3.84))*
                                    (.5+.5*FMath::Sin(3.*U-Y*2.13))*r;
                const double Luz=1.-.33*Hondo+.077*Brillo;
                FLinearColor Piel=Combina(Sangre,Canto,(.074+.12*Brillo)*Borde);
                if(Dentro){
                    // La lámina de corte se exagera para separar el borde de su contenido.
                    P=P-Normal*(D.R*.017);
                    Normal=-Normal;
                    Piel=Combina(Fondo,Sangre,.18*Borde+.08*Brillo);
                }
                G.Vertice(P,Normal,Tinta(Combina(Base,Piel,Detalle),Mezcla(1.,Luz,Detalle)));
            }
            if(I>0)Unir(G,Ant,Inicio,M,I==1,Cima,Dentro);
            Ant=Inicio;
        }
        Labio[Cara]=Ant;
    }
    if(Corte){
        const int32 B=G.V.Num();
        const FColor Color=Tinta(AstraColor(0xFF946F));
        for(int32 J=0;J<M;++J){
            const V P=G.V[Labio[0]+J],W=G.V[Labio[1]+J];
            const V Tang=G.V[Labio[0]+(J+1)%M]-G.V[Labio[0]+(J+M-1)%M];
            const V N=(Tang.GetSafeNormal()^(W-P)).GetSafeNormal();
            G.Vertice(P,N,Color);G.Vertice(W,N,Color);
        }
        for(int32 J=0;J<M;++J){
            const int32 A=B+2*J,K=B+2*((J+1)%M);
            G.Cara(A,K,K+1);G.Cara(A,K+1,A+1);
        }
    }
}

// Segundo plano del lecho, solo en el modelo local del fascículo. Los puntos
// de derivación están en los conductos de AstraViaMusculo. Las arcadas,
// distancias y velocidades son esquemáticas, no mediciones del sóleo.
// En el marco local X sigue el sentido del flujo y +Y mira al observador.
struct FVecindad
{
    V O,X,Y,Z;
    double K;
    FVecindad(const Esc& E,double N):O(E.CentroCam)
    {
        // En este intervalo la referencia de la cámara y el origen local coinciden.
        const FRotationMatrix G(FRotator(-E.PitchCam,E.YawCam,0.));
        const V R=G.GetScaledAxis(EAxis::Y),H=G.GetScaledAxis(EAxis::Z);
        const double A=Mezcla(.105,.25*Tau,S(N,2.39,3.09));
        const double B=.142*S(N,2.40,2.97)*(1.-S(N,3.42,4.07));
        const V L=R*FMath::Sin(A)-H*FMath::Cos(A),F=-G.GetScaledAxis(EAxis::X);
        X=L*FMath::Cos(B)+F*FMath::Sin(B);
        Y=F*FMath::Cos(B)-L*FMath::Sin(B);
        Z=R*FMath::Cos(A)+H*FMath::Sin(A);
        const double Amplitud=FMath::Exp(2.484906649788+1.07613943282*S(N,2.65,3.03));
        K=Mezcla(Mezcla(.00455*Amplitud,.43,S(N,3.46,4.06)),1.,S(N,4.06,4.96));
    }
    V Ejes(const V& P)const{return X*P.X+Y*P.Y+Z*P.Z;}
    V Punto(const V& P)const{return O+Ejes(P)*K;}
};
static V Derivacion(double X,int32 Fila)
{
    const double A=S(FMath::Abs(X),10.,30.);
    return V(X,Fila?7.5+.85*FMath::Sin(.128*X):A*(1.8+.78*FMath::Sin(.14*X)),
             Eje(X)+21.*Fila+A*1.40*FMath::Sin(.105*X+1.14*Fila));
}
static V Arcada(int32 J,double U)
{
    if(J>=2){
        // Dos enlaces transversales rodean la superficie de las fibras.
        const bool Alto=J==2;
        const V A=Alto?Derivacion(-43.,1):Derivacion(16.,0);
        const V B=Alto?Derivacion(-16.,0):Derivacion(41.,-1);
        const double T=Alto?U:1.-U;
        const double Panza=4.*U*(1.-U);
        const double X=Mezcla(A.X,B.X,U)+Panza*1.38*FMath::Sin(9.25*T+1.0*J);
        const double Y=Mezcla(A.Y,B.Y,U)+Panza*(Alto?8.35:10.3);
        const double Z=Mezcla(A.Z,B.Z,S(U,.07,.92))+.99*Panza*FMath::Sin(8.4*U+.67*J);
        return V(X,Y,Z);
    }
    // Tres ramales rodean las fibras, recorren el plano posterior y vuelven
    // a la misma red. Los extremos siguen la ondulación de los ejes originales.
    const V A=Derivacion(-51.4+1.7*J,J),B=Derivacion(50.5-2.5*J,J);
    const double X=Mezcla(A.X,B.X,U);
    const double Fondo=S(U,0.,.215)*(1.-S(U,.79,1.));
    const double Puente=S(U,.005,.077)*(1.-S(U,.925,.995));
    const double Y=Mezcla(Mezcla(A.Y,B.Y,U),-21.+2.14*FMath::Sin(.127*X+2.8*J),Fondo);
    const double Z=Mezcla(Mezcla(A.Z,B.Z,U),.92+21.*J+.67*FMath::Sin(.22*X+J),Puente);
    return V(X,Y,Z);
}

// Los perfiles secundarios se mantienen pequeños y menos contrastados.
// Hay un único vértice por polo. El disco se orienta siguiendo cada curva.
static void DiscoLejano(FAstraPiel& G,const V& P,const V& T,double R,double U,bool Cerca)
{
    if(R<.002)return;
    const V Q=(V(0.,1.,.26)^T).GetSafeNormal(),W=T^Q;
    const uint32 Vivo=Cerca?0xFF5F42:0xC0434A,Vuelta=Cerca?0xE92B48:0x882F49;
    const FLinearColor Base=Combina(AstraColor(Vivo),AstraColor(Vuelta),U);
    constexpr int32 M=8,H=6;
    int32 B=0;
    for(int32 I=0;I<=H;++I){
        const int32 C=G.V.Num();
        const double A=(.5*I/H-.25)*Tau,Seno=FMath::Sin(A),Rad=FMath::Cos(A);
        const double V2=Rad*Rad;
        const double Forma=.68*(.207+V2*(2.003-1.123*V2));
        const double D=Rad*(Forma-1.36*Seno*Seno*(2.003-2.246*V2));
        const FColor RGB=Tinta(Base,.70+.30*V2);
        for(int32 J=0;J<(I==0||I==H?1:M);++J){
            const double Ang=Tau*J/M;
            const V L=T*FMath::Cos(Ang)+Q*FMath::Sin(Ang);
            G.Vertice(P+(L*Rad+W*(Seno*Forma))*R,(L*D+W*Seno).GetSafeNormal(),RGB);
        }
        if(I>0)Unir(G,B,C,M,I==1,I==H,false);
        B=C;
    }
}
static void Enlace(Esc& E,int32 J,double Presencia)
{
    const bool Cerca=J>=2;
    const int32 P=Cerca?21:42;
    const double R=Presencia*(Cerca?1.17:1.14);
    TArray<V> Curva,Trasera;Curva.Reserve(P+1);Trasera.Reserve(P+1);
    for(int32 I=0;I<=P;++I){
        const V Q=Arcada(J,double(I)/P);
        Curva.Add(Q);Trasera.Add(Q-V(0.,.51*R,0.));
    }
    E.Capa=1;
    E.Tubo(Curva,R,Cerca?0xF38767:0xA74D55,8);
    E.Capa=0;
    E.Tubo(Trasera,.64*R,Cerca?0xB6383B:0x592B3D,6);
    const int32 M=Cerca?5:7;
    for(int32 I=0;I<M;++I){
        const double U=Ciclo((I+J*.171+E.T*(Cerca?.493:.284))/M);
        const double Borde=S(U,.015,.095)*(1.-S(U,.905,.985));
        const V Q=Arcada(J,U),T=(Arcada(J,U+.001)-Arcada(J,U-.001)).GetSafeNormal();
        DiscoLejano(E.Piel[0],Q,T,.76*R*Borde,S(Q.X,-54.,54.),Cerca);
    }
}
// En el extremo visible del corte transversal se distingue el interior
// de cada fibra. Los haces dibujados a este tamaño no se pueden contar.
static void Extremo(FAstraPiel& G,const V& P,double R,double Tono,bool Sombra)
{
    const V X(1.,0.,0.);
    auto Disco=[&](const V& Centro,double Radio,int32 M,uint32 Tinta1,uint32 Tinta2){
        const int32 B=G.V.Num();
        const FColor Luz=Tinta(AstraColor(Tinta1),Tono),Canto=Tinta(AstraColor(Tinta2),Tono);
        G.Vertice(Centro,X,Luz);
        for(int32 J=0;J<M;++J){
            const double Vuelta=Tau*J/M;
            const V D(0.,FMath::Cos(Vuelta),FMath::Sin(Vuelta));
            G.Vertice(Centro+D*Radio,(X+D*.32).GetSafeNormal(),Canto);
        }
        for(int32 J=0;J<M;++J)G.Cara(B,B+J+1,B+(J+1)%M+1);
    };
    Disco(P+X*.028,R*.968,22,Sombra?0x985668:0xCC7564,Sombra?0x623544:0x924650);
    auto Haz=[&](const V& Centro,double Radio,bool Claro){
        Disco(Centro+X*.053,Radio,7,Claro?0xD98975:0xC77163,Claro?0xA95551:0x94454D);
    };
    Haz(P,R*.181,true);
    for(int32 J=0;J<18;++J){
        const bool Interior0=J<6;
        const double A=(J+(Interior0?.0:.5))*Tau/(Interior0?6.:12.);
        const V D(0.,FMath::Cos(A),FMath::Sin(A));
        Haz(P+D*(R*(Interior0?.369:.725)),R*(.153+.021*FMath::Cos(9.*A)),J%3==1);
    }
}
static void Estrato(Esc& E,int32 J,double Presencia)
{
    const double R=7.48*Presencia,Ancho=72.3-2.22*J;
    const V Centro(0.,-30.+.83*J,-9.58+21.*J);
    const V A=Centro-V(Ancho,0.,0.),B=Centro+V(Ancho,0.,0.);
    E.Tubo({A,B},R,J%2?0x482937:0x582D3B,18);
    Extremo(E.Piel[0],B,R,.34,true);
    for(int32 L=-3;L<=3;++L){
        const double T=.41*L;
        const V D(0.,R*FMath::Cos(T),R*FMath::Sin(T));
        E.Tubo({A+D,B+D},.097*Presencia,0x75414E,4);
    }
    for(int32 L=-9;L<=9;++L){
        TArray<V> Arco;
        for(int32 T=-2;T<=2;++T)
            Arco.Add(Centro+V(7.1*L+J*.8,R*FMath::Cos(.61*T),R*FMath::Sin(.61*T)));
        E.Tubo(Arco,.14*Presencia,0x542B40,4);
    }
}

static void Vecindad(Esc& E,double N)
{
    if(N<=2.79 || N>=4.055)return;
    const FVecindad F(E,N);
    const double Presencia=S(N,2.82,3.095)*(1.-S(N,3.54,3.925));
    if(Presencia>.001){
        const int32 Inicial=E.Capa;
        const int32 Inicio[2]={E.Piel[0].V.Num(),E.Piel[1].V.Num()};
        E.Capa=0;
        for(int32 J=-1;J<=2;++J){
            Estrato(E,J,Presencia);
            const V P(J?70.:71.,J?-5.8:-.48,-9.58+21.*J);
            Extremo(E.Piel[0],P,(J?7.75:8.2)*Presencia,J?.74:.95,false);
        }
        for(int32 J=-1;J<=3;++J)Enlace(E,J,Presencia);
        for(int32 J=0;J<2;++J){
            auto& G=E.Piel[J];
            for(int32 I=Inicio[J];I<G.V.Num();++I){
                G.V[I]=F.Punto(G.V[I]);
                G.N[I]=F.Ejes(G.N[I]);
            }
        }
        E.Capa=Inicial;
    }
    // Inclinación transitoria alrededor de la fibra elegida. Ni la posición de
    // los vasos de referencia ni las anclas se mueven al variar la vista.
    const double Giro=S(N,2.965,3.32)*(1.-S(N,3.36,4.055));
    const double Espacio=.123*S(N,2.79,3.03)*(1.-S(N,3.36,4.055))
                        +.261*S(N,3.46,3.666)*(1.-S(N,3.676,3.987));
    E.Camara(F.Punto(V(0.,-4.,.0)*Giro),E.DistanciaCam*(1.+Espacio),
             E.YawCam-19.5*Giro,E.PitchCam+11.*Giro);
}

// En la ventana longitudinal queda el resto de la misma fibra detrás de
// la membrana y de las organelas de m_paso. La superficie se retira hasta
// coincidir con sus cuatro bordes antes de entregar la escena a nivel cinco.
static void Ventana(Esc& E,double N)
{
    if(N<=4.02 || N>=4.955)return;
    const double Apertura=44.*S(N,4.02,4.92);
    const double Mostrar=1.-S(N,4.585,4.955);
    const double Largo=Mezcla(10.08,Apertura,Mostrar);
    if(Largo<.025 || Mostrar<.001)return;
    const int32 Capa=E.Capa;
    E.Capa=0;
    auto& G=E.Piel[0];
    const int32 Inicio=G.V.Num();
    const double Fondo=Mezcla(3.75,16.37,Mostrar);
    const double Y=-2.09;
    const double MaxA=.50*Tau;
    const V Angulo(1.,0.,0.);
    const FLinearColor Claro=AstraColor(0x743346),Oscuro=AstraColor(0x3E2336);
    // El plano posterior de la sección. La geometría del recuadro ilustrado
    // delante de él no se corrige, sustituye ni deforma.
    for(int32 J=0;J<=18;++J){
        const double U=J/18.;
        const double A=MaxA*U;
        const double Z=Mezcla(-1.40-U*Fondo,-9.58+8.17*FMath::Cos(A),Mostrar);
        const double Prof=Y-6.54*FMath::Sin(A)*Mostrar;
        const V Normal=V(0.,(1.-Mostrar)*3.75+16.34*FMath::Sin(A)*Mostrar,-13.08*FMath::Cos(A)*Mostrar).GetSafeNormal();
        for(int32 L:{-1,1})
            G.Vertice(V(L*Largo,Prof,Z),Normal,Tinta(Combina(Claro,Oscuro,U)));
        if(J){
            const int32 I=G.V.Num()-4;
            G.Cara(I,I+1,I+2);G.Cara(I+2,I+1,I+3);
        }
    }
    // Las bandas respetan la dirección de la celda elegida. Se prolonga
    // solo la porción que estaba tapada por el exterior del cilindro.
    if(Largo>10.11){
        for(int32 L:{-1,1}){
            const V P(10.09*L,0.,-1.38),Q(Largo*L,0.,-1.38);
            E.Tubo({P,Q},.097,0xCF8D78,7);
        }
    }
    const double X=Largo;
    for(int32 J=0;J<28;++J){
        const double A=.4+.58*J;
        const double Tam=J<6?S(Mostrar,.001,.074):S(Fondo,A-.27,A+.29);
        if(Tam<.002)continue;
        const double Prof=J<6?-1.245:-1.245-.061*(J-5);
        const V P(0.,Prof,-1.38-A);
        E.Tubo({P-Angulo*X,P+Angulo*X},.252*Tam,J%2?0x854051:0x77374A,8);
    }
    for(int32 J=-54;J<=54;++J){
        if(FMath::Abs(J*.8)>Largo-.04 || Mostrar<.01)continue;
        const double Z=-1.38-FMath::Min(Fondo-.19,16.2);
        E.Tubo({V(.8*J,-.93,-1.62),V(.8*J,-1.04,Z)},.033*S(Mostrar,.01,.09),J%3?0x723244:0xB86767,5);
    }
    const FVecindad F(E,N);
    for(int32 J=Inicio;J<G.V.Num();++J){
        G.V[J]=F.Punto(G.V[J]);
        G.N[J]=F.Ejes(G.N[J]);
    }
    E.Capa=Capa;
}

struct FPlano
{
    double N,T,C,O,R;
    double Sigue,Rama,Abre,Lupa,Retira;
    double Referencia;
    V CentroRojo;
    explicit FPlano(const FAnterior& Origen,double Nivel,double Tiempo,double Carga,double Ocupacion,double Revelar)
        :N(Nivel),T(Tiempo),C(Unidad(Carga)),O(Unidad(Ocupacion)),R(Unidad(Revelar))
    {
        Sigue=S(N,5.055,5.47);
        Rama=S(N,5.125,5.50);
        Abre=S(N,6.375,6.98);
        Lupa=S(N,7.015,7.995);
        Retira=S(N,7.68,7.995)*R;
        // El movimiento relativo de la cámara se estabiliza tras una corta carrera.
        // Nunca se multiplica un reloj acumulado por un control cambiante.
        const double Edad=FMath::Max(0.,T-3.50);
        const double Marcha=1.-FMath::Exp(-.295*Edad);
        const double Carrera=1.07+1.98*Marcha*(1.-O*.83);
        Referencia=Mezcla(Origen.Centro.X,Carrera,Sigue);
        const double Respira=(1.-.78*O)*(1.-.58*C);
        const V Meta(Carrera,.037*Respira*FMath::Sin(.83*T),
                       Eje(Carrera)+.032*Respira*FMath::Cos(1.39*T));
        CentroRojo=Mezcla(Origen.Centro,Meta,Sigue);
        C*=Rama;O*=Rama;
    }
    double Radio(double X)const{return 1.+.548*Rama*S(X-Referencia,.12,2.60);}
    V Pared(const V& P)const
    {
        const double Z=Eje(P.X),K=Radio(P.X);
        return V(P.X,(P.Y+.12)*K-.12,Z+(P.Z-Z)*K);
    }
    double Separacion()const{return 3.39-.51*O+.31*C;}
    FDisco Central(const FAnterior& A)const
    {
        const double Amplitud=(1.-.77*C)*(1.-.76*O)*(1.-.84*Abre);
        const double Pitch=3.+Amplitud*5.6*FMath::Sin(1.21*T+.53);
        const double Yaw=5.7+Amplitud*7.2*FMath::Cos(.53*T-.77);
        // Perfil durante la explicación del disco sano. La dirección del
        // tránsito y la geometría material de la membrana no cambian.
        const double Perfil=S(N,5.575,6.01)*(1.-S(N,6.065,6.35))*
                            (1.-S(C,.03,.46))*(1.-S(O,.05,.47));
        const double Roll=Mezcla(71.,87.,S(N,6.21,6.98))+Amplitud*5.3*FMath::Sin(.64*T)-39.*Perfil;
        const FQuat Fin=FRotator(Pitch,Yaw,Roll).Quaternion();
        const FQuat Q=FQuat::Slerp(A.Ang.Quaternion(),Fin,Sigue);
        return FDisco(CentroRojo,Q,Mezcla(A.Radio,1.176,Sigue),C);
    }
    V Defensa()const
    {
        // El aumento de sección representa el extremo venular, no una dilatación patológica.
        const double Rueda=S(O,.10,.80);
        const double X=Referencia+2.72+.36*C+(.16-.05*C)*Rueda;
        const double Altura=1.59*Radio(X)-1.395;
        return V(X,.105-.565*(1.-Rueda),Eje(X)+Altura-.112*(1.-Rueda));
    }
    FDisco Vecino(const FAnterior& A,int32 J)const
    {
        const bool Volviendo=J>0;
        const double Cercania=Volviendo?O:O*.88;
        const double Oscila=(1.-Cercania*.85);
        const double X=Referencia+J*Separacion()+Oscila*.062*FMath::Sin(.92*T+J);
        const double Y=.08*FMath::Cos(.7*T+.82*J);
        const double Bajo=Volviendo?S(FMath::Abs(X-Defensa().X),3.26,1.09)*S(O,.006,.22):0.;
        const double Z=Eje(X)+.050*FMath::Cos(.58*T+J)-.79*Bajo;
        const V Centro=Mezcla(A.Centro,V(X,Y,Z),Sigue);
        const FRotator Meta(9.*Oscila*FMath::Sin(.72*T+J*1.3),
             24.*FMath::Sin(1.64*J+.47*T)*Oscila,67.+11.*FMath::Cos(.65*T+J)-22.*Bajo);
        const FQuat Q=FQuat::Slerp(A.Ang.Quaternion(),Meta.Quaternion(),Sigue);
        return FDisco(Centro,Q,Mezcla(A.Radio,1.066,Sigue),C*(J==1?.11:.16+.09*FMath::Cos(J*3.4)));
    }
};

// Se ensancha la colectora aguas abajo y se mantiene en el mismo mundo la fibra muscular.
// Al transformar la pared se corrige la normal con la inversa transpuesta local.
static void Continuar(Esc& E,const FPlano& U,int32 Primero,int32 FinPared)
{
    auto& G=E.Piel[0];
    for(int32 I=Primero;I<G.V.Num();++I){
        const V P=G.V[I],N=G.N[I];
        if(I<FinPared){
            const double K=U.Radio(P.X),d=.0001;
            const V Derivada=(U.Pared(P+V(d,0.,0.))-U.Pared(P-V(d,0.,0.)))/(2.*d);
            G.V[I]=U.Pared(P);
            G.N[I]=V(N.X-(Derivada.Y*N.Y+Derivada.Z*N.Z)/K,N.Y/K,N.Z/K).GetSafeNormal();
        }else{
            const double Z=Unidad((P.Z+1.37)/2.57);
            G.V[I].Z+=1.24*U.Rama*(1.-S(P.Z,-1.37,1.20));
            G.N[I].Z/=1.-1.24*U.Rama*6.*Z*(1.-Z)/2.57;
            G.N[I].Normalize();
        }
    }
}

static V FondoVaso(const FPlano& U,double X,double A,double R)
{
    const double K=R*(1.+.035*FMath::Sin(1.25*X+A));
    return U.Pared(V(X,-.12-K*FMath::Cos(A),Eje(X)+K*FMath::Sin(A)));
}
// La panorámica lateral puede descubrir los extremos de la sección original.
// Se prolonga la misma sección abierta para que las células no queden suspendidas.
static void BordesDelCampo(Esc& E,const FPlano& U)
{
    const double Peso=S(U.N,5.05,5.38)*(1.-S(U.N,6.25,6.73));
    if(Peso<.003)return;
    const double Extra=5.68*Peso;
    constexpr int32 L=11,M=12;
    for(int32 Lado:{-1,1}){
        TArray<V> Vert;
        TArray<int32> Tris;
        TArray<V> Labios[2];
        for(int32 I=0;I<=L;++I){
            const double X=10.10*Lado+Extra*(double(I)/L-(Lado<0?1.:0.));
            for(int32 J=0;J<=M;++J){
                const double A=(double(J)/M-.5)*Tau*.55;
                Vert.Add(FondoVaso(U,X,A,1.59));
                if(I && J){
                    const int32 B=I*(M+1)+J;
                    Tris.Append({B-M-2,B,B-1,B-M-2,B-M-1,B});
                }
            }
            for(int32 Sgn:{-1,1})
                Labios[(Sgn+1)/2].Add(U.Pared(V(X,.14,Eje(X)+1.63*Sgn)));
        }
        E.Malla(Vert,Tris,0x612235);
        for(int32 Sgn:{-1,1}){
            E.Tubo(Labios[(Sgn+1)/2],.16*U.Radio(10.1*Lado),0x863447,8);
            for(int32 J=6;J<9;++J){
                const double X=1.83*J*Lado+.13*Sgn;
                const double K=S(10.1+Extra-FMath::Abs(X),-.83,.38);
                if(K<.002)continue;
                const V Base(X,.22,Eje(X)+1.625*Sgn);
                const V Tam=V(1.,U.Radio(X),U.Radio(X))*K;
                E.Bola(U.Pared(Base),V(.98,.39,.19)*Tam,J%2?0xD67E7E:0xAE596C,
                       FRotator(4.*FMath::Cos(.52*X),0.,0.),10);
                E.Bola(U.Pared(Base+V(.17,.29,-Sgn*.06)),V(.29,.12,.12)*Tam,
                       0x795380,FRotator::ZeroRotator,8);
            }
        }
        const double Z=-1.38+1.24*U.Rama;
        const double X0=10.10*Lado,X1=(10.10+Extra)*Lado;
        E.Caja(V(.5*(X0+X1),-1.38,Z-1.90),V(.5*Extra,.57,1.89),0x692F41);
        E.Tubo({V(X0,0.,Z),V(X1,0.,Z)},.10,0xE3A581,8);
        for(int32 J=0;J<6;++J){
            E.Tubo({V(X0-.2*Lado,-.77,Z-.4-.58*J+.08*FMath::Cos(.6*X0+J)),
                    V(X1,-.77,Z-.4-.58*J+.08*FMath::Cos(.6*X1+J))},.26,J%2?0xA54A55:0x8D4053,8);
        }
    }
}

static void Estroma(Esc& E,const FPlano& U)
{
    const double Mostrar=S(U.N,5.18,5.55)*(1.-S(U.N,6.31,6.93));
    if(Mostrar<.003)return;
    // Juntas estrechas entre contornos endoteliales en la media pared lejana.
    for(int32 L=-2;L<=2;++L){
        const double A=L*.535;
        TArray<V> Borde;
        for(int32 I=0;I<=42;++I){
            const double X=Mezcla(-10.04,10.04,I/42.);
            Borde.Add(FondoVaso(U,X,A+.071*FMath::Sin(1.7*X+L*.722),1.522));
        }
        E.Tubo(Borde,.017*Mostrar,0x924852,5);
        if(L==2)continue;
        for(int32 J=-2;J<=2;++J){
            const double X=3.67*J+.88*L+.35;
            const double B=A+.27+.05*FMath::Sin(1.7*X+.722*L);
            const V O=FondoVaso(U,X,B,1.496);
            E.Bola(O,V(.44,.12,.158)*Mostrar,0x80506C,
                   FRotator(4.*FMath::Cos(.52*X),0.,B*57.2957795),8);
            TArray<V> Costura;
            for(int32 I=0;I<=5;++I){
                const double F=I/5.;
                const double Longitud=X+1.75+.32*FMath::Sin(5.41*F+L+.74*J);
                const double Angulo=A+.535*F+.071*FMath::Sin(1.7*Longitud+(L+F)*.722);
                Costura.Add(FondoVaso(U,Longitud,Angulo,1.515));
            }
            E.Tubo(Costura,.018*Mostrar,0x8B434E,5);
        }
    }
    // Pequeña trama de sostén sobre la superficie de la fibra, detrás del campo de intercambio.
    for(int32 J=0;J<7;++J){
        TArray<V> Hilo;
        for(int32 I=0;I<=34;++I){
            const double X=Mezcla(-9.87,9.87,I/34.);
            Hilo.Add(V(X,-.91+.36*FMath::Cos(.872*X+J*2.221),
                 -.97+1.24*U.Rama+.136*FMath::Sin(.963*X+J*3.721)+.029*J));
        }
        E.Tubo(Hilo,(.018+.008*(J%3))*Mostrar,J%2?0x9C615D:0xB6796F,6);
    }
    for(int32 I=0;I<19;++I){
        const double X=.98*(I-9)+.18*FMath::Sin(I*2.1);
        const double Base=-1.38+1.24*U.Rama;
        const double Techo=Eje(X)-1.808*U.Radio(X);
        if(Techo<=Base+.08)continue;
        for(int32 Lado:{-1,1}){
            TArray<V> Hebra;
            for(int32 J=0;J<=7;++J){
                const double F=J/7.;
                const double A=I*1.23+F*8.42;
                Hebra.Add(V(X+Lado*(1.-F)*.47+.077*FMath::Cos(A),
                            -.62+.29*FMath::Sin(3.41*I+.89*F*Lado),
                            Mezcla(Base,Techo,F)));
            }
            E.Tubo(Hebra,.017*Mostrar,Lado==1?0xB17668:0x98635F,5);
        }
    }
}

// Marcas de dirección en la luz, no moléculas. Trenes con relojes separados evitan que,
// al modificar la ocupación, se invierta de golpe la dirección por el tiempo acumulado.
static void Corriente(Esc& E,const FPlano& U)
{
    const double Ver=S(U.N,5.26,5.53)*(1.-S(U.N,6.24,6.53));
    if(Ver<.003)return;
    for(int32 Grupo=0;Grupo<3;++Grupo){
        const double Peso=Ver*(1.-S(FMath::Abs(U.O*2.-Grupo),0.,1.));
        if(Peso<.003)continue;
        const double Vel=Grupo==0?1.76:(Grupo==1?.87:.154);
        for(int32 Lado:{-1,1})for(int32 J=0;J<6;++J){
            const double F=Ciclo(U.T*Vel/18.6+.167*J+.218*Grupo+.042*Lado);
            const double X=18.6*F-9.3,Brillo=Peso*S(F,0.,.12)*S(F,1.,.86);
            if(Brillo<.003)continue;
            const double Libre=1.-S(U.O,.095,.33)*S(FMath::Abs(X-U.Defensa().X),2.28,1.50);
            if(Libre<.003)continue;
            const double Longitud=.29+.16*Brillo;
            // Los trazos siguen el perímetro visible de la sección a ambos lados del vaso.
            auto Punto=[&U,Lado](double A){
                const double K=U.Radio(A);
                return V(A,.873*K,Eje(A)+1.113*Lado*K);
            };
            const V A=Punto(X-Longitud),B=Punto(X);
            E.Tubo({A,B},.020*Brillo*Libre,0xFFC592,6);
            E.Tubo({Punto(X-.105)+V(0.,0.,.063),B,Punto(X-.105)-V(0.,0.,.063)},.020*Brillo*Libre,0xFFC592,6);
        }
    }
}

static const V RadioBlanco(1.296,1.10,1.115);
struct FContacto
{
    V Rojo=V::ZeroVector,Blanco=V::ZeroVector;
    double Hueco=100.;
};
// Se mide la holgura entre las dos mallas, solo para que un glóbulo no atraviese
// al otro en el dibujo. No se calculan fuerzas ni afinidades de unión.
static FContacto Separar(Esc& E,int32 Desde,const V& Leuco,double UnirAlFinal,double Presencia)
{
    FContacto Par;
    auto& G=E.Piel[0];
    for(int32 I=Desde;I<G.V.Num();++I){
        const V P=G.V[I],Y=P-Leuco;
        const double Xn=Y.X/RadioBlanco.X,Yn=Y.Y/RadioBlanco.Y;
        const double D=1.-Xn*Xn-Yn*Yn;
        if(D<=0.)continue;
        const double H=Leuco.Z-RadioBlanco.Z*FMath::Sqrt(D);
        const double Dist=H-P.Z;
        if(Dist<Par.Hueco)Par={P,V(P.X,P.Y,H),Dist};
    }
    if(Par.Hueco<50.){
        const double Desplazar=Presencia*Mezcla(FMath::Min(0.,Par.Hueco-.059),Par.Hueco-.059,UnirAlFinal);
        for(int32 I=Desde;I<G.V.Num();++I)G.V[I].Z+=Desplazar;
        Par.Rojo.Z+=Desplazar;Par.Hueco-=Desplazar;
    }
    return Par;
}

// Al activar la capa de adhesión, un plano descubre el leucocito desde el fondo.
// No se hace crecer una célula ni se la desplaza contra la corriente.
static void MostrarCapa(FAstraPiel& G,int32 PrimerIndice,double Corte)
{
    TArray<int32> Visibles;
    Visibles.Reserve(G.I.Num()-PrimerIndice);
    for(int32 I=PrimerIndice;I<G.I.Num();I+=3){
        int32 Vertices[4]={},Num=0;
        for(int32 J=0;J<3;++J){
            const int32 A=G.I[I+J],B=G.I[I+(J+1)%3];
            const double D0=G.V[A].Y-Corte,D1=G.V[B].Y-Corte;
            if(D0<=0.)Vertices[Num++]=A;
            if((D0<0. && D1>0.) || (D0>0. && D1<0.)){
                const double T=D0/(D0-D1);
                Vertices[Num++]=G.V.Num();
                G.Vertice(Mezcla(G.V[A],G.V[B],T),Mezcla(G.N[A],G.N[B],T).GetSafeNormal(),G.C[A]);
            }
        }
        for(int32 J=2;J<Num;++J)Visibles.Append({Vertices[0],Vertices[J-1],Vertices[J]});
    }
    // El índice original ya tenía la orientación de FAstraPiel.
    G.I.SetNum(PrimerIndice,EAllowShrinking::No);
    G.I.Append(Visibles);
}
static void Leucocito(Esc& E,const FPlano& U,const FContacto& Par)
{
    const V Centro=U.Defensa();
    const double Avance=S(U.O,.18,.39);
    if(Avance<.001)return;
    const int32 I0=E.Piel[0].I.Num(),I1=E.Piel[1].I.Num();
    constexpr double Ver=1.;
    const V Tam=RadioBlanco;
    // Citoplasma translúcido y núcleo lobulado del leucocito. El hematíe carece de núcleo.
    E.Capa=1;
    E.Bola(Centro,Tam,0xD7D6F4,FRotator::ZeroRotator,32);
    E.Capa=0;
    E.Bola(Centro-V(0.,.25*Ver,0.),V(Tam.X*.932,Tam.Y*.705,Tam.Z*.938),0xC8BEDD,FRotator::ZeroRotator,22);
    const V Lob[3]={V(-.42,.48,-.23),V(-.075,.43,.34),V(.404,.425,-.09)};
    E.Tubo({Centro+Lob[0]*Ver,Centro+Lob[1]*Ver,Centro+Lob[2]*Ver},.178*Ver,0x77438D,8);
    for(int32 I=0;I<3;++I){
        const V P=Centro+Lob[I]*Ver;
        E.Bola(P,V(.345,.274,.425)*Ver,I==1?0x8351A1:0x705092,
               FRotator(36.-I*54.,0.,0.),16);
    }
    // Gránulos de citoplasma y pequeños relieves tangenciales con distribución fija.
    for(int32 I=0;I<71;++I){
        const double A=I*2.39996322972865,H=.012+.984*(I+.5)/71.;
        const double K=FMath::Sqrt(1.-H*H);
        const V R(K*FMath::Cos(A),H,K*FMath::Sin(A));
        const double Rad=Ver*(.031+.027*(.5+.5*FMath::Sin(14.66*I)));
        E.Bola(Centro+Tam*R*.919,V(Rad),I%3?0xD9C6DC:0xAD8BBE,FRotator::ZeroRotator,6);
    }
    if(Avance<1.){
        const double Y=Centro.Y+Mezcla(-1.11,1.11,Avance);
        MostrarCapa(E.Piel[0],I0,Y);MostrarCapa(E.Piel[1],I1,Y);
    }
    const double Contacto=S(U.O,.58,.91);
    if(Contacto<.002)return;
    for(int32 J=-3;J<=3;++J){
        const double X=J*.128;
        const double A=FMath::Sqrt(1.-X*X/(Tam.X*Tam.X));
        const V Origen=Centro+V(X,.18,Tam.Z*(A-.019));
        const double Altura=Eje(Origen.X)+1.475*U.Radio(Origen.X);
        const V Fin(Origen.X+.035,Origen.Y+.02,Altura);
        E.Tubo({Origen,Fin},.023*Contacto,0xEDB877,7);
    }
    if(Par.Hueco<.17){
        const double Fuerza=S(U.O,.65,.88);
        for(int32 I=-2;I<=2;++I){
            const V A(I*.052,-I*.012,0.);
            E.Tubo({Par.Rojo+A-V(0.,0.,.04),Par.Blanco+A+V(.013,0.,.037)},
                .018*Fuerza,0xFFBF6C,6);
        }
    }
}

// Centros y ejes de inercia descriptivos para los lóbulos del esquema. Una sola
// conversión al sistema de ejes de Unreal, con la misma media de CA y escala
// que en la lectura posterior de 2HBS. Datos regenerables con lobulos.py.
struct FLobulo {V Centro,X,Y,Z;uint32 Color;};
static const FLobulo Globina[4]={
    {V(2.033077392,2.386253928,-0.569533821),V(0.626384348,2.010664081,-0.256466494),V(2.827052412,-0.724156204,1.227398209),V(1.251963930,-0.819515234,-3.367142514),0x50D5C1},
    {V(2.828875677,-1.861585554,-0.065128806),V(-1.296403992,1.448446489,-0.044372357),V(2.307950001,2.032018499,-1.099007052),V(-0.933353742,-0.949189783,-3.715085324),0xF3AF71},
    {V(-2.518780140,-0.761524114,-1.824628268),V(1.008775340,0.635573246,1.749765564),V(2.227259629,1.356360526,-1.776735762),V(-1.948913273,3.165788647,-0.026332052),0x80A9FD},
    {V(-2.359806584,0.292497172,2.377299043),V(-0.928058234,0.225992558,1.698141974),V(2.856921708,0.333942637,1.516905656),V(-0.138708673,3.871227102,-0.590997841),0xE485A0},
};

struct FMolecula
{
    V P;
    FQuat Q;
    double K;
    V Punto(const V& X)const{return P+Q.RotateVector(X)*K;}
};
static FMolecula Tetramero(const FPlano& U,const FDisco& D,double X,double Y,double Z,
                            double Fase,double Alineado,bool Foco)
{
    const V P=D.Linea(X,Y,Z);
    const V Dir=D.Linea(X+.005)-D.Linea(X-.005);
    FRotator A=Dir.Rotation();
    const double J=Fase+.47*U.T;
    A.Roll=-53.+(1.-Alineado)*24.*FMath::Cos(J);
    A.Yaw+=(1.-Alineado)*21.*FMath::Sin(J);
    A.Pitch+=(1.-Alineado)*18.*FMath::Cos(J*.67);
    const double Giro=Foco?S(U.N,7.813,7.996):0.;
    const FQuat Q=FQuat::Slerp(A.Quaternion(),FQuat::Identity,Giro);
    return {P,Q,D.R*.0153};
}
static FMolecula Elegida(const FPlano& U,const FDisco& D)
{
    return Tetramero(U,D,0.,-.068,.014,0.,1.,true);
}
static void Lobulo(Esc& E,const FMolecula& M,const FLobulo& L,int32 N,int32 H,
                   double Intensidad,double Espesor)
{
    if(Espesor<.001 || Intensidad<.001)return;
    auto& G=E.Piel[0];
    const V P=M.Punto(L.Centro);
    const V X=M.Q.RotateVector(L.X),Y=M.Q.RotateVector(L.Y),Z=M.Q.RotateVector(L.Z);
    const V NX=X/X.SizeSquared(),NY=Y/Y.SizeSquared(),NZ=Z/Z.SizeSquared();
    const double Radio=M.K*Espesor;
    const FLinearColor Color=AstraColor(L.Color);
    int32 Ant=0;
    for(int32 I=0;I<=H;++I){
        const int32 B=G.V.Num();
        const double A=(double(I)/H-.5)*Tau*.5,R=FMath::Cos(A),C=FMath::Sin(A);
        for(int32 J=0;J<((I==0 || I==H)?1:N);++J){
            const double T=Tau*J/N,U=R*FMath::Cos(T),W=R*FMath::Sin(T);
            const V Normal=(NX*U+NY*W+NZ*C).GetSafeNormal();
            const V Delta=X*U+Y*W+Z*C;
            const double Luz=.78+.22*S(V::DotProduct(Normal,L.Centro),-2.4,2.1);
            G.Vertice(P+Delta*Radio,Normal,Tinta(Color,Intensidad*Luz));
        }
        if(I>0)Unir(G,Ant,B,N,I==1,I==H,false);
        Ant=B;
    }
}
static void Grupo(Esc& E,const FMolecula& M,bool Principal,double Luz,double Grosor)
{
    if(Grosor<.001 || Luz<.001)return;
    const int32 N=Principal?36:8,H=Principal?18:5;
    for(const auto& L:Globina)Lobulo(E,M,L,N,H,Luz,Grosor);
}

// Se destacan dos hileras alternas de las catorce de una fibra. El número
// de moléculas, la separación y la curvatura son simbólicos. Las moléculas
// solubles conservan sus cuatro subunidades cuando se asocian.
static FMolecula Libre(const FPlano& U,const FDisco& D,int32 I,bool Periferica)
{
    // Muestra de baja discrepancia en el disco. El reloj solo modula el movimiento
    // alrededor de cada posición. No se calcula una concentración a partir de los símbolos.
    const double Radio=.838*FMath::Sqrt(I/65.);
    const double Angulo=2.39996322972865*I+4.749354330708662;
    const double Fase=3.781*I+.69*U.T;
    const double X0=Radio*FMath::Cos(Angulo)+.013*FMath::Sin(.81*Fase);
    const double Borde=Periferica?D.C*S(FMath::Abs(X0),.50,.77):0.;
    const double X=X0*(1.-.114*Borde);
    double Y=(Radio*FMath::Sin(Angulo)+.011*FMath::Cos(1.231*Fase))*(1.-.039*D.C);
    if(Periferica)Y+=(Y>0.?1.:-1.)*.078*D.C*(1.-S(FMath::Abs(Y),.26,.56));
    const double Z=FMath::Sqrt(FMath::Max(0.,1.-X*X-Y*Y))*
                  (.28*FMath::Sin(7.17*I)+.068*FMath::Cos(.861*Fase));
    const V P=D.Local(X,Y,Z);
    const FQuat Q=FRotator(41.*FMath::Cos(Fase*.51),68.*FMath::Sin(Fase*.36),-51.+57.*FMath::Sin(Fase)).Quaternion();
    return {P,Q,D.R*.0153*(.71+.091*FMath::Cos(21.498*I))*(1.-.136*Borde)};
}
static void Interior(Esc& E,const FPlano& U,const FDisco& D,const FMolecula& Foco)
{
    if(U.Abre<.001 || U.Retira>.9999)return;
    const double Mostrar=S(U.Abre,.001,.16);
    const double VerVecinos=1.-S(U.N,7.41,7.89);
    const double VerPar=(1.-S(U.N,7.49,7.821))*(1.-U.Retira);
    // Las dos listas forman una partición de los 65 puntos circundantes.
    constexpr int32 Sueltas[]={13,17,18,21,22,25,26,29,30,31,33,34,35,37,38,39,41,42,
                               43,46,47,48,50,51,52,54,55,56,58,59,60,61,62,63,64,65};
    constexpr int32 Pares[2][15]={{57,44,36,23,10,2,5,0,8,3,16,11,24,32,45},
                                  {49,28,15,20,7,12,4,1,9,6,14,19,27,40,53}};
    if(VerVecinos>.001)for(int32 I:Sueltas){
        FMolecula Soluble=Libre(U,D,I,true);
        const double Visibilidad=Mostrar*VerVecinos;
        Soluble.K*=Visibilidad;
        const double Luz=(.53+.13*FMath::Sin(7.17*I))*(1.-.30*U.C);
        Grupo(E,Soluble,false,Luz*Visibilidad,1.);
    }
    if(VerPar>.001)for(int32 Fila=0;Fila<=1;++Fila){
        for(int32 I=-7;I<=7;++I){
            const int32 Indice=Pares[Fila][I+7];
            if(Indice==0)continue;
            const double Id=I+.5*Fila;
            const double Dist=FMath::Abs(Id);
            const double Ligada=S(U.C,.025+.063*Dist,.275+.088*Dist);
            const FMolecula LibreHb=Libre(U,D,Indice,false);
            const double Y=Fila==0?-.068:.068;
            const FMolecula Pos=Tetramero(U,D,Id*.157,Y,.014+.010*Fila,0.,1.,false);
            const double Ver=VerPar*Mostrar*(1.-S(Dist,1.1,2.2)*S(U.N,7.51,7.80));
            const FMolecula M{Mezcla(LibreHb.P,Pos.P,Ligada),
                    FQuat::Slerp(LibreHb.Q,Pos.Q,Ligada),Mezcla(LibreHb.K,Pos.K,Ligada)*Ver};
            Grupo(E,M,false,(.56+.38*Ligada)*Ver,1.);
        }
    }
    Grupo(E,Foco,true,Mostrar*(1.-.42*U.Retira),Mostrar*(1.-U.Retira));
}

// El encuadre se expresa siempre alrededor de un mismo punto de interés.
// No se mueve la cámara a través de la pared para simular el cambio de escala.
struct FToma
{
    V Foco;
    double K,Yaw,Pitch;
    FToma(const FPlano& U,const FMolecula& M)
    {
        const double Baja=S(U.N,5.005,5.55);
        const double Encuadre=S(U.N,5.49,6.07);
        const double Sigue=S(U.N,6.055,6.65);
        const double Celula=S(U.N,6.57,7.015);
        const double Pivote=S(U.N,6.80,7.38);
        const double Fin=S(U.N,7.48,7.994);
        const double Vista=1.+1.075*Baja+.34*Encuadre+1.905*Sigue+1.36*Celula;
        K=Vista*FMath::Exp(-U.Lupa*FMath::Loge(M.K*5.68));
        const V Desvio=V(.56+.22*U.O,0.,-.70+.24*Encuadre)*(1.-Sigue);
        Foco=Mezcla((U.CentroRojo+Desvio)*Baja,M.P,Pivote);
        Yaw=-90.+(5.1*Baja-9.3*Sigue+7.1*Pivote)*(1.-Fin);
        Pitch=(4.8*Baja-1.8*Encuadre-4.4*Sigue+3.3*Pivote)*(1.-Fin);
    }
    V Mundo(const V& Punto)const{return (Punto-Foco)*K;}
    void Aplicar(Esc& E,int32 I0,int32 I1,int32 PrimerRotulo)const
    {
        for(int32 J=0;J<2;++J){
            auto& G=E.Piel[J];
            for(int32 I=(J==0?I0:I1);I<G.V.Num();++I)G.V[I]=Mundo(G.V[I]);
        }
        for(int32 I=PrimerRotulo;I<E.Rotulos.Num();++I)
            E.Rotulos[I].Ancla=Mundo(E.Rotulos[I].Ancla);
        E.Camara(V::ZeroVector,42.,Yaw,Pitch);
    }
};
static void Atenuar(FAstraPiel& G,int32 Primero,double Ver)
{
    if(Ver>.99999)return;
    const double Q=Unidad(Ver);
    for(int32 I=Primero;I<G.C.Num();++I){
        const FColor T=G.C[I];
        G.C[I]=FColor(uint8(T.R*Q+.5),uint8(T.G*Q+.5),uint8(T.B*Q+.5),255);
    }
}

static void Rotular(Esc& E,const FPlano& U,const FDisco& D,const FMolecula& M,const FContacto& Par)
{
    if(U.Retira>.001)return;
    if(U.N<5.26){
        E.Rotulo(D.Superficie(3.7,.69),TEXT("Hematíe"),-1,3.63,Coral);
        E.Rotulo(U.Pared(V(4.3,.42,Eje(4.3)-1.55)),TEXT("Endotelio"),1,2.31,Aqua);
        E.Rotulo(V(-3.3,0.,-1.38+1.24*U.Rama),TEXT("Fibra del sóleo"),-1,-2.35,Amarillo);
        return;
    }
    if(U.N<6.245){
        E.Rotulo(D.Superficie(3.91,.64),U.C>.58?TEXT("Hematíe deformado"):TEXT("Hematíe"),-1,3.75,Coral);
        if(U.O>.67){
            E.Rotulo(U.Defensa()+V(.08,.68,.005),TEXT("Leucocito adherido"),1,4.23,Lila);
            if(Par.Hueco<.13)E.Rotulo(Par.Rojo,TEXT("Contacto celular"),1,-2.63,Amarillo);
        }else{
            const double X=U.Referencia+1.94-.82*S(U.N,5.65,6.14);
            E.Rotulo(U.Pared(V(X,.43,Eje(X)+1.475)),U.N<5.49?TEXT("Endotelio"):TEXT("Vénula poscapilar"),1,4.22,Aqua);
            if(U.N<5.67)E.Rotulo(V(U.Referencia-.97,0.,-1.38+1.24*U.Rama),TEXT("Fibra muscular"),-1,-3.74,Amarillo);
            else E.Rotulo(U.Pared(V(U.Referencia-1.25,.35,Eje(U.Referencia-1.25)-1.62)),
                          TEXT("Endotelio"),-1,-3.67,Aqua);
        }
        if(U.N>5.48)E.Dato(TEXT("Tránsito"),U.O>.66?TEXT("Paso más lento"):TEXT("Hacia la vénula"),Amarillo);
        return;
    }
    if(U.N<7.179){
        E.Rotulo(D.Superficie(3.89,.30),TEXT("Membrana"),-1,4.11,Coral);
        if(U.Abre<.29){
            if(U.Abre>.002)E.Rotulo(D.Local(0.,0.,1.),TEXT("Corte virtual"),1,-2.68,Amarillo);
            else if(U.C>.43)E.Rotulo(D.Superficie(.27,.32),TEXT("Extremo curvo"),1,2.35,Amarillo);
            else if(U.C<.08)E.Rotulo(D.Local(0.,0.,1.),TEXT("Centro hundido"),1,-2.68,Amarillo);
        }else{
            E.Rotulo(M.P,U.C>.62?TEXT("Hileras de Hb S"):TEXT("Hemoglobina"),1,-2.33,Aqua);
            E.Dato(TEXT("Moléculas"),TEXT("Ampliadas en el corte"),Aqua);
        }
        return;
    }
    if(U.N<7.60){
        E.Rotulo(M.P,TEXT("Un tetrámero"),1,-2.98,Aqua);
        if(U.C>.36){
            E.Rotulo(D.Linea(-.314,-.068,.014),TEXT("Dos hileras de Hb S"),-1,3.33,Amarillo);
            if(U.C>.58)E.Dato(TEXT("Se destaca"),TEXT("Un par de siete"),Amarillo);
            else E.Dato(TEXT("Hb S"),TEXT("Hileras alternas"),Amarillo);
        }else E.Dato(TEXT("Hemoglobina"),TEXT("Dos alfa y dos beta"),Aqua);
        return;
    }
    const bool Variante=U.C>.025 || U.N>=7.845;
    E.Rotulo(M.Punto(Globina[0].Centro),TEXT("Cadena alfa"),1,-2.70,0x77E1CE);
    E.Rotulo(M.Punto(Globina[3].Centro),Variante?TEXT("Cadena beta S"):TEXT("Cadena beta"),-1,3.79,0xF7A3BD);
    if(Variante)E.Dato(TEXT("Hb S"),TEXT("Dos alfa y dos beta S"),Aqua);
    else E.Dato(TEXT("Hemoglobina"),TEXT("Dos alfa y dos beta"),Aqua);
}

static void Dibujar(Esc& E,double N,double Carga,double Ocupacion,double Revelar)
{
    const int32 CapaInicial=E.Capa,PrimerRotulo=E.Rotulos.Num();
    const int32 I0=E.Piel[0].V.Num(),I1=E.Piel[1].V.Num();
    E.Capa=0;
    const bool ConVaso=N<6.98;
    FSeccion Seccion(E,N);
    if(ConVaso)AstraMusculo(Seccion);
    const FAnterior& A=Seccion.Fila[3];
    const FPlano U(A,N,E.T,Carga,Ocupacion,Revelar);
    const FDisco D=U.Central(A);
    const FMolecula M=Elegida(U,D);
    const FToma Camara(U,M);
    FContacto Par;
    if(ConVaso){
        Continuar(E,U,I0,Seccion.FinPared);
        BordesDelCampo(E,U);
        Estroma(E,U);
        Corriente(E,U);
        for(int32 I=0;I<Seccion.Num;++I){
            if(I==3)continue;
            const auto& Anterior=Seccion.Fila[I];
            const FDisco Vecino=U.Vecino(Anterior,I-3);
            const int32 Inicio=E.Piel[0].V.Num();
            Membrana(E,Vecino,Anterior.Sat,U.Sigue,0.,false);
            if(I>3 && U.O>.008){
                const FContacto Encuentro=Separar(E,Inicio,U.Defensa(),I==4?S(U.O,.62,.82):0.,S(U.O,.008,.12));
                if(I==4)Par=Encuentro;
            }
        }
        Leucocito(E,U,Par);
        const double Fondo=1.-S(N,6.31,6.98);
        Atenuar(E.Piel[0],I0,Fondo);Atenuar(E.Piel[1],I1,Fondo);
    }
    if(N<7.73){
        const int32 B=E.Piel[0].V.Num();
        Membrana(E,D,A.Sat,U.Sigue,U.Abre,true);
        Atenuar(E.Piel[0],B,1.-S(N,7.385,7.73));
    }
    Interior(E,U,D,M);
    Rotular(E,U,D,M,Par);
    Camara.Aplicar(E,I0,I1,PrimerRotulo);
    E.Capa=CapaInicial;
}
}

// E.T = 0 al llegar a 5 y E.T = 5 en 5,6 durante la primera aproximación.
// Por encima de 5,5 se puede recorrer el tramo en ambas direcciones a cualquier tiempo.
// Al llegar a 8 el visor añade las cintas y los hemos. Revelar=1 retira todo el esquema.
void AstraHematieVivo(FAstraDibujo& E,double Nivel,double Carga,double Ocupacion,double Revelar)
{
    const double N=FMath::Clamp(Nivel,0.,8.);
    if(N<=5.){
        AstraViaMusculo(E,N);
        AstraVivoHb::Vecindad(E,N);
        AstraVivoHb::Ventana(E,N);
        return;
    }
    AstraVivoHb::Dibujar(E,N,Carga,Ocupacion,Revelar);
}
