#include "AstraAtlas.h"

// Datos de archivo 3GHG y 2A45. Ver preparar.py para la transformación rígida,
// los recortes y la síntesis de Fourier. La trayectoria de una unión es didáctica.
namespace AstraFibrinaNativa
{
using V=FVector;
// El recurso conserva una base cartesiana dextrógira. Puntos, direcciones,
// contorno y anotaciones se expresan en la misma base levógira de Unreal.
static V DesdePDB(const V& P){return V(P.X,P.Y,-P.Z);}
constexpr uint32 Alfa=0xFF926D,Beta=0xF0C266,Gamma=0x4EC4C8;
constexpr uint32 Peptido=0xFFCB64,Azul=0x64ACDB,Rojo=0xDE5443,Blanco=0xF2EAD5;
constexpr uint32 Crema=0xECD9AB,TipoE=0xEA9D75,Enzima=0xBD91E6,Discreto=0x5F8398;
static double Limite(double X){return FMath::Clamp(X,0.,1.);}
static double Suave(double X,double A,double B)
{
    const double U=Limite((X-A)/(B-A));
    return U*U*(3.-2.*U);
}
static double Positivo(double U){return U-FMath::FloorToDouble(U);}
static double Sen(double X){return FMath::Sin(X);}
static double Coseno(double X){return FMath::Cos(X);}
static FColor Color(uint32 RGB){return AstraColor(RGB).ToFColor(false);}
static FColor Gradiente(uint32 Inicio,uint32 Fin,double T)
{
    return FMath::Lerp(AstraColor(Inicio),AstraColor(Fin),float(Limite(T))).ToFColor(false);
}
static void Punto(FAstraDibujo& E,V P,double R,uint32 RGB,int32 N=10)
{
    E.Bola(P,V(R),RGB,FRotator::ZeroRotator,N);
}
struct FResiduo {V P,Direccion;uint8 Secundaria;};
struct FAtomo {V P;uint8 Clase;bool Imitador;};
struct FReflejo {int32 H,K;double Amplitud;};
struct FSegmento {V Inicio,Fin;};
struct FCristal
{
    TArray<FResiduo> Cadena[8];
    TArray<FAtomo> Atomos;
    TArray<FIntPoint> Enlaces;
    TArray<FReflejo> Reflejos;
    TArray<FSegmento> Contorno;
    bool Valido=false;
    FCristal()
    {
        TArray<uint8> B;
        if(!FFileHelper::LoadFileToArray(B,*AstraDatos::Ruta(TEXT("fibrinogeno.astra"))) ||
           B.Num()<56 || FMemory::Memcmp(B.GetData(),"FIBRINA1",8)!=0)return;
        int32 Cursor=8;
        auto DobleByte=[&](){
            const int32 X=B[Cursor]+256*int32(B[Cursor+1]);
            Cursor+=2;
            return X;
        };
        auto Largo=[&](){
            const uint32 L=uint32(DobleByte());
            return L|(uint32(DobleByte())<<16);
        };
        auto Corto=[&](){
            const int32 X=DobleByte();
            return double(X>=32768?X-65536:X)*.001;
        };
        auto Direccion=[&](){
            const int32 X=B[Cursor++];
            return double(X>=128?X-256:X)/120.;
        };
        auto Posicion=[&](){
            const double X=Corto();
            const double Y=Corto();
            const double Z=Corto();
            return DesdePDB(V(X,Y,Z));
        };
        const int32 Esperado[8]={174,401,381,174,401,382,32,258};
        for(int32 Cantidad:Esperado)if(Largo()!=uint32(Cantidad))return;
        const uint32 NAtomos=Largo();
        const uint32 NEnlaces=Largo();
        const uint32 NReflejos=Largo();
        const uint32 NContorno=Largo();
        if(NAtomos!=176 || NEnlaces!=173 || NReflejos!=990 || NContorno>6000)return;
        if(56+2203*10+8*NAtomos+4*NEnlaces+6*NReflejos+12*NContorno!=uint32(B.Num()))return;
        for(int32 K=0;K<8;++K)
        {
            Cadena[K].Reserve(Esperado[K]);
            for(int32 J=0;J<Esperado[K];++J)
            {
                const V P=Posicion();
                const double X=Direccion();
                const double Y=Direccion();
                const double Z=Direccion();
                const uint8 Grupo=B[Cursor++];
                if(Grupo>2)return;
                Cadena[K].Add(FResiduo{P,DesdePDB(V(X,Y,Z)).GetSafeNormal(),Grupo});
            }
        }
        for(uint32 J=0;J<NAtomos;++J)
        {
            const V P=Posicion();
            const uint8 Clase=B[Cursor++];
            const bool Imitador=B[Cursor++]!=0;
            if(Clase>3)return;
            Atomos.Add(FAtomo{P,Clase,Imitador});
        }
        for(uint32 J=0;J<NEnlaces;++J)
        {
            const int32 I=DobleByte();
            const int32 K=DobleByte();
            if(!Atomos.IsValidIndex(I)||!Atomos.IsValidIndex(K))return;
            Enlaces.Emplace(I,K);
        }
        for(uint32 J=0;J<NReflejos;++J)
        {
            const int32 H=int32(B[Cursor++])-22;
            const int32 K=B[Cursor++];
            const double Amplitud=.1*Largo();
            Reflejos.Add(FReflejo{H,K,Amplitud});
        }
        for(uint32 J=0;J<NContorno;++J)
        {
            const V Inicio=Posicion();
            const V Fin=Posicion();
            Contorno.Add(FSegmento{Inicio,Fin});
        }
        Valido=Cursor==B.Num();
    }
};

// La interpolación pasa por los carbonos alfa depositados y se detiene en el
// último residuo resuelto de cada cadena. No tiende puentes sobre zonas ausentes.
static void Cinta(FAstraDibujo& E,const TArray<FResiduo>& Datos,V Centro,const FQuat& Rot,
                  double Escala,double Grosor,uint32 RGB)
{
    if(Datos.Num()<2 || Grosor<.002)return;
    auto& G=E.Piel[0];
    const int32 Base=G.V.Num(),Fin=Datos.Num()-1;
    constexpr int32 Pasos=6;
    V Radial[Pasos];
    for(int32 H=0;H<Pasos;++H)
    {
        const double A=2.*UE_DOUBLE_PI*H/Pasos;
        Radial[H]=V(Coseno(A),Sen(A),0.);
    }
    const FColor Tinte[3]={Gradiente(RGB,0x384263,.19),Color(RGB),Gradiente(RGB,Blanco,.20)};
    auto Ancho=[&](int32 J){
        if(Datos[J].Secundaria==1)return .181;
        if(Datos[J].Secundaria==2)
        {
            if(J+1>Fin || Datos[J+1].Secundaria!=2)return .054;
            if(J+2>Fin || Datos[J+2].Secundaria!=2)return .268;
            return .181;
        }
        return .094;
    };
    for(int32 J=0;J<=2*Fin;++J)
    {
        const int32 K=FMath::Min(J/2,Fin-1);
        const double U=.5*J-K;
        const V& A=Datos[FMath::Max(0,K-1)].P;
        const V& B=Datos[K].P;
        const V& C=Datos[K+1].P;
        const V& D=Datos[FMath::Min(K+2,Fin)].P;
        const V L=C-A,M=2.*A-5.*B+4.*C-D,N=3.*(B-C)+D-A;
        const V P=Centro+Rot.RotateVector(B+.5*U*(L+U*(M+U*N)))*Escala;
        const V Eje=Rot.RotateVector(L+U*(2.*M+3.*U*N)).GetSafeNormal();
        V X=Rot.RotateVector(Datos[K].Direccion*(1.-U)+Datos[K+1].Direccion*U);
        X-=Eje*(Eje|X);
        V Y=V::ZeroVector;
        if(!X.Normalize())Eje.FindBestAxisVectors(X,Y);
        Y=Eje^X;
        const double W=FMath::Lerp(Ancho(K),Ancho(K+1),U);
        const double R=Datos[J/2].Secundaria==0?.087:.052;
        for(int32 H=0;H<Pasos;++H)
        {
            const V Q=X*Radial[H].X;
            const V S=Y*Radial[H].Y;
            G.Vertice(P+(Q*W+S*R)*(Escala*Grosor),(Q*R+S*W).GetSafeNormal(),Tinte[Datos[J/2].Secundaria]);
        }
        if(J==0)continue;
        const int32 Desde=Base+(J-1)*Pasos;
        for(int32 H=0;H<Pasos;++H)
        {
            const int32 I=Desde+H,O=Desde+(H+1)%Pasos;
            G.Cara(I,O,O+Pasos);G.Cara(I,O+Pasos,I+Pasos);
        }
    }
}
static void Proteina(FAstraDibujo& E,const FCristal& C,V Centro,const FQuat& Rot,double S,double Grosor)
{
    constexpr uint32 Tonos[3]={Alfa,Beta,Gamma};
    for(int32 J=0;J<6;++J)Cinta(E,C.Cadena[J],Centro,Rot,S,Grosor,Tonos[J%3]);
}

// El índice l es constante. Cada punto es una reflexión leída de F_meas_au.
// La amplitud controla brillo y altura. No es una foto del detector.
static void Difraccion(FAstraDibujo& E,const FCristal& C,double Apertura)
{
    if(Apertura<.003)return;
    const double A=Apertura;
    auto& G=E.Piel[0];
    for(const auto& F:C.Reflejos)
    {
        const double T=Limite(FMath::Loge(1.+F.Amplitud/180.)/3.25);
        const V P(.421*F.H,-.64+1.4*T*A,2.26+.307*(F.K-11));
        const double R=(.027+.105*T)*A;
        const FColor Tinte=Gradiente(0x3D718F,0xFBF1CA,T*T);
        const int32 I=G.V.Num();
        for(const V& U:{V(1.,0.,0.),V(0.,1.,0.),V(-1.,0.,0.),V(0.,-1.,0.),V(0.,0.,1.),V(0.,0.,-1.)})
            G.Vertice(P+U*R,U,Tinte);
        for(int32 J=0;J<4;++J)
        {
            const int32 Q=I+(J+1)%4;
            G.Cara(I+J,Q,I+4);G.Cara(Q,I+J,I+5);
        }
    }
    E.Tubo({{-9.65,-.88,5.76},{-9.65,-.88,-1.38},{9.71,-.88,-1.38}},.025*A,Discreto,6);
}

// Esquema geométrico para el montaje. El nódulo E ocupa el centro. Los
// extremos D se muestran con una ranura y el saliente A se exagera para verlo.
static void Unidad(FAstraDibujo& E,V Centro,double Largo,int32 Sentido,double Activo,double Grosor=1.)
{
    if(Grosor<.002)return;
    const double S=Largo/10.;
    auto P=[Centro,S,Sentido](double X,double Y,double Z){
        return Centro+V(X,Y,Sentido*Z)*S;
    };
    const double R=S*Grosor;
    E.Bola(Centro,V(.72,.45,.52)*R,TipoE,FRotator::ZeroRotator,14);
    for(int32 L:{-1,1})
    {
        for(int32 H=0;H<3;++H)
        {
            TArray<V> Brazo;
            Brazo.Reserve(22);
            for(int32 J=0;J<=21;++J)
            {
                const double U=J/21.;
                const double A=UE_DOUBLE_PI*(2.*H/3.+3.7*U);
                Brazo.Add(P(L*(.39+3.88*U),.13*Coseno(A),.13*Sen(A)));
            }
            E.Tubo(Brazo,.069*R,H==0?Alfa:(H==1?Beta:Gamma),5);
        }
        E.Bola(P(4.14*L,-.03,-.06),V(.52,.39,.47)*R,Beta,FRotator::ZeroRotator,12);
        E.Bola(P(4.61*L,0.,-.17),V(.39,.39,.36)*R,Gamma,FRotator::ZeroRotator,12);
        E.Tubo({P(4.33*L,.15,.41),P(4.33*L,.16,.11),P(4.62*L,.16,-.02),
                P(4.9*L,.16,.13),P(4.89*L,.15,.40)},.096*R,Gamma,7);
        if(Activo>0.)
        {
            E.Tubo({P(.30*L,0.,.33),P(.43*L,0.,.56),P(.39*L,.06,.90)},.078*R*Activo,Crema,7);
            Punto(E,P(.39*L,.06,.92),.16*R*Activo,Peptido,10);
        }
    }
}

static void Receptores(FAstraDibujo& E,double F)
{
    const double Abre=Suave(F,2.,2.89),Acerca=Suave(F,3.,3.63),Zoom=Suave(F,3.68,4.19);
    const double Dist=7.4+8.*Zoom;
    for(int32 L:{-1,1})
    {
        E.Bola({L*(Dist+4.6),-.4,0.},{4.8,3.6,5.25},0x7C5D87,FRotator::ZeroRotator,28);
        for(int32 I=-8;I<=8;++I)
        {
            const double T=.131*I;
            Punto(E,{L*(Dist+4.6-4.73*Coseno(T)),.34,5.25*Sen(T)},.24,0xC689A1,10);
        }
        for(int32 J=-1;J<=1;++J)
        {
            const double Z=J*3.48;
            const V Pie(L*(Dist+.99*FMath::Abs(J)),.25,Z);
            const V Rodilla=Pie+V(-L*.91,0.,.47*(1.-Abre));
            const V Cabeza=Rodilla+V(-L*(1.08*Abre-.32*(1.-Abre)),.04,.77*(1.-Abre));
            E.Tubo({Pie+V(0.,0.,-.16),Rodilla,Cabeza},.153,Azul,9);
            E.Tubo({Pie+V(0.,0.,.18),Rodilla+V(0.,.1,.24),Cabeza+V(0.,0.,.17)},.105,Gamma,8);
            E.Bola(Cabeza,{.34,.38,.44},Gamma,FRotator::ZeroRotator,16);
        }
    }
    if(F<3.)
    {
        E.Rotulo({-7.6,.4,1.85},TEXT("Membrana plaquetaria"),-1,4.6,0xE9B5CC);
        E.Rotulo({5.48,.22,0.},TEXT("Receptor de fibrinógeno"),1,-3.2,Gamma);
        E.Dato(TEXT("Receptor"),TEXT("Integrina αIIbβ3"),Gamma);
        E.Dato(TEXT("Activación"),TEXT("Cambio de forma"),Crema);
    }
    else if(F<3.79)
    {
        E.Rotulo({.02,.2,3.7*(1.-Acerca)},TEXT("Fibrinógeno"),1,4.6,Beta);
        E.Rotulo({-5.6,.2,.1},TEXT("Unión al receptor"),-1,-3.2,Gamma);
        E.Dato(TEXT("Función"),TEXT("Puente entre plaquetas"),Peptido);
        E.Dato(TEXT("Interfaz"),TEXT("Modelo ampliado"),Gamma);
    }
}
static void Fibrinogeno(FAstraDibujo& E,const FCristal& C,double F)
{
    const double Zoom=Suave(F,3.68,4.19),Llega=Suave(F,2.91,3.64);
    const double Pantalla=Suave(F,5.85,6.27)*(1.-Suave(F,6.78,7.16));
    const double Regla=Suave(F,4.79,5.13)*(1.-Suave(F,5.77,6.0));
    const double Paso=Suave(F,7.51,7.98);
    E.Camara(V::ZeroVector,43.+2.*Pantalla,-90.+6.*Sen(2.1*F)*(1.-Regla),3.-2.75*Regla);
    if(F<4.18)Receptores(E,F);
    if(F<2.90)return;
    const double Escala=.221+.237*Zoom-.088*Pantalla;
    const V Centro(0.,-.25*(1.-Llega),3.7*(1.-Llega)-3.82*Pantalla-1.53*Paso);
    const FQuat Rot=FRotator(7.2*(1.-Regla)*(1.-Pantalla)*Sen(2.1*(F-3.6)),
                             2.*Coseno(2.*F),22.*Sen(2.7*F)).Quaternion();
    auto P=[Rot,Centro,Escala](V Q){return Centro+Rot.RotateVector(DesdePDB(Q))*Escala;};
    if(C.Valido)
    {
        Proteina(E,C,Centro,Rot,Escala,1.15*(1.-Paso));
        if(Paso>0.)Unidad(E,Centro,19.8,1,0.,Paso);
    }
    else
    {
        Unidad(E,Centro,44.*Escala,1,0.);
        E.Dato(TEXT("Modelo esquemático"),TEXT("Sin datos de archivo"),Alfa);
        return;
    }
    if(Regla>.003)
    {
        E.Tubo({{-10.305,0.,-3.4},{10.305,0.,-3.4}},.032*Regla,Crema,8);
        for(int32 J=0;J<=9;++J)
        {
            const double X=(J-4.5)*2.29;
            E.Tubo({{X,0.,-3.4},{X,0.,J==0||J==9?-2.93:-3.14}},.038*Regla,Crema,7);
        }
    }
    Difraccion(E,C,Pantalla);
    if(F<3.79)return;
    if(F<5.)
    {
        E.Rotulo(P({-17.,1.,.2}),TEXT("Extremo D"),-1,4.4,Gamma);
        E.Rotulo(Centro,TEXT("Región central E"),1,3.8,Alfa);
        E.Rotulo(P({8.,0.,-.4}),TEXT("Brazo helicoidal"),1,-3.6,Beta);
        E.Dato(TEXT("Fibrinógeno humano"),TEXT("PDB · 3GHG"),Gamma);
        E.Dato(TEXT("Seis cadenas"),TEXT("Dos juegos de tres"),Peptido);
        E.Dato(TEXT("Trazado"),TEXT("1 913 carbonos alfa"),Alfa);
    }
    else if(F<6.)
    {
        E.Rotulo(P({-21.4,1.,.5}),TEXT("Extremo izquierdo"),-1,4.2,Gamma);
        E.Rotulo(P({21.,1.,-.6}),TEXT("Extremo derecho"),1,4.2,Gamma);
        E.Dato(TEXT("Longitud aproximada"),TEXT("45 nm"),Crema);
        E.Dato(TEXT("División de la escala"),TEXT("5 nm"),Peptido);
        E.Dato(TEXT("Un nanómetro"),TEXT("0,000001 mm"),Gamma);
    }
    else if(F<7.)
    {
        E.Rotulo({-6.,0.,3.2},TEXT("Amplitudes registradas"),-1,4.6,Gamma);
        E.Rotulo(Centro,TEXT("Modelo cristalográfico"),1,-4.2,Peptido);
        E.Dato(TEXT("3GHG · rayos X"),TEXT("990 reflexiones"),Gamma);
        E.Dato(TEXT("Índices del cristal"),TEXT("Sección con l = 8"),Crema);
        E.Dato(TEXT("Brillo de los puntos"),TEXT("Amplitud · escala log."),Azul);
    }
    else
    {
        E.Rotulo(P({.1,1.,-.2}),TEXT("Zona flexible sin resolver"),1,4.4,Peptido);
        E.Dato(TEXT("Región central"),TEXT("Trazado parcial"),Alfa);
        E.Dato(TEXT("Siguiente plano"),TEXT("Corte ilustrado"),Crema);
    }
}

static void Corte(FAstraDibujo& E,const FCristal& C,double F)
{
    E.Camara(V::ZeroVector,43.,-93.+6.*Sen(3.*F),4.);
    if(F<9.)
    {
        const double Entra=Suave(F,8.,8.39),Suelta=Suave(F,8.40,8.85);
        const V Centro(0.,0.,-1.53);
        Unidad(E,Centro,19.8,1,Suave(F,8.34,8.59));
        const V Trombina(-2.9*(1.-Entra)+4.4*Suelta,.38,2.75-1.29*Entra+1.36*Suelta);
        if(C.Valido)
        {
            const FQuat Q=FRotator(13.*(1.-Entra),25.*Sen(3.*F),-11.).Quaternion();
            Cinta(E,C.Cadena[6],Trombina,Q,.84,1.06,0x91B5EE);
            Cinta(E,C.Cadena[7],Trombina,Q,.84,1.06,Enzima);
        }
        else E.Bola(Trombina,{1.91,1.45,1.91},Enzima);
        for(int32 L:{-1,1})
        {
            const V Q=Centro+V(L*(.78+3.7*Suelta),1.24,1.53+2.52*Suelta);
            TArray<V> Trozo;
            for(int32 J=0;J<8;++J)
            {
                const double U=J/7.;
                Trozo.Add(Q+V(L*.68*U,.18*Sen(7.*U),.63*U+.12*Coseno(9.*U)));
            }
            E.Tubo(Trozo,.119,Alfa,8);
            Punto(E,Trozo[0],.15,Crema);
            if(L<0)E.Rotulo(Trozo[6],TEXT("Fragmento liberado"),-1,3.4,Alfa);
        }
        E.Rotulo(Trombina,TEXT("Trombina"),1,5.,Enzima);
        E.Rotulo(Centro,TEXT("Centro de la molécula"),1,-3.,TipoE);
        E.Dato(TEXT("Forma de la trombina"),C.Valido?TEXT("PDB · 2A45"):TEXT("Esquema"),Enzima);
        E.Dato(TEXT("Corte selectivo"),TEXT("Movimiento recreado"),Peptido);
        E.Dato(TEXT("Tamaños relativos"),TEXT("Esquema ampliado"),Crema);
        return;
    }
    const double Une=Suave(F,9.07,9.65);
    const double Largo=11.8;
    const V Abajo(-Largo*.25,.06,-.70);
    const V Arriba(Largo*.25,-.02,.70+3.41*(1.-Une));
    Unidad(E,Abajo,Largo,1,1.);
    Unidad(E,Arriba,Largo,-1,1.);
    E.Rotulo(Abajo+V(.46,.07,1.08),TEXT("Punta expuesta"),-1,-3.2,Peptido);
    E.Rotulo(Arriba+V(-5.45,.15,-.17),TEXT("Hueco de la otra molécula"),-1,4.8,Gamma);
    E.Rotulo(Arriba,TEXT("Fibrina"),1,4.4,Alfa);
    E.Dato(TEXT("Unión inicial"),TEXT("Encaje A con a"),Peptido);
    E.Dato(TEXT("Proceso"),TEXT("Corte y ensamblaje"),Gamma);
}
static void Bolsillo(FAstraDibujo& E,const FCristal& C,double F)
{
    if(!C.Valido)
    {
        Unidad(E,V::ZeroVector,18.,1,1.);
        E.Dato(TEXT("Unión esquemática"),TEXT("Falta el archivo 3GHG"),Alfa);
        return;
    }
    const double Llega=Suave(F,10.04,10.47);
    const double Malla=Suave(F,10.48,10.66)*(1.-Suave(F,10.88,11.));
    const double K=5.16;
    const V Origen=DesdePDB(V(-21.129,4.012,-.316));
    const V Desplaza=V(-4.1,4.3,1.24)*(1.-Llega);
    E.Camara(V(0.,-.76,.07),50.,-65.-47.*Suave(F,10.,11.),6.4);
    auto P=[Origen,K](V Q){return (Q-Origen)*K;};
    auto PuntoAtomo=[&](const FAtomo& A){return P(A.P)+(A.Imitador?Desplaza:V::ZeroVector);};
    constexpr uint32 Tono[4]={0x5593AA,0x4882C0,0xD9564D,0xF1D260};
    constexpr double Radio[4]={.081,.078,.075,.095};
    for(const auto& Par:C.Enlaces)
    {
        const auto& A=C.Atomos[Par.X];
        const auto& B=C.Atomos[Par.Y];
        const V P1=PuntoAtomo(A),P2=PuntoAtomo(B);
        E.Tubo({P1,P2},K*(A.Imitador?.046:.032),A.Imitador?Peptido:Discreto,7);
    }
    for(const auto& A:C.Atomos)
    {
        const uint32 RGB=A.Imitador && A.Clase==0?Peptido:Tono[A.Clase];
        Punto(E,PuntoAtomo(A),Radio[A.Clase]*K*(A.Imitador?1.12:1.),RGB,A.Imitador?16:11);
    }
    if(Malla>.002)
    {
        E.Capa=1;
        for(const FSegmento& S:C.Contorno)
            E.Tubo({P(S.Inicio),P(S.Fin)},.034*Malla,0x80F5E6,4);
        E.Capa=0;
    }
    E.Rotulo(Desplaza,TEXT("Péptido sintético"),-1,4.6,Peptido);
    E.Rotulo(P(C.Atomos[11].P),TEXT("Bolsillo de la cadena gamma"),1,-3.5,Gamma);
    E.Dato(TEXT("3GHG · detalle"),TEXT("176 átomos"),Gamma);
    E.Dato(TEXT("Entrada del péptido"),TEXT("Trayecto recreado"),Peptido);
    if(Malla>.01)E.Dato(TEXT("Malla de densidad"),TEXT("F observado + fase calculada"),Blanco);
    else E.Dato(TEXT("Posición final"),TEXT("Modelo del cristal"),Blanco);
}

// Banda periódica tridimensional. El color y el relieve son una interpretación
// de las bandas observadas por microscopía, no una micrografía.
static void Bandas(FAstraDibujo& E,double F)
{
    auto& G=E.Piel[0];
    constexpr int32 Lados=14,Pasos=200;
    const double Radio=Suave(F,11.89,12.29);
    if(Radio<.001)return;
    for(int32 J=-1;J<=1;++J)
    {
        const int32 B=G.V.Num();
        for(int32 I=0;I<=Pasos;++I)
        {
            const double X=20.25*(double(I)/Pasos-.5);
            const double A=2.*UE_DOUBLE_PI*X/2.25;
            const double Oscila=Coseno(A);
            const double R=Radio*(.61+.021*Oscila+.012*Sen(.78*I+J));
            const V Q(X,-.1*J+.086*Sen(X*.7+J),-2.31+1.17*J+.12*Sen(.95*X+J));
            const FColor Tinte=Gradiente(0x455772,0xE8E3CF,.34+.36*Oscila+.16*Coseno(2.*A));
            for(int32 H=0;H<Lados;++H)
            {
                const double Gira=2.*UE_DOUBLE_PI*H/Lados+.17*X+.54*F;
                const V Normal(0.,Coseno(Gira),Sen(Gira));
                G.Vertice(Q+Normal*R,Normal,Tinte);
            }
        }
        for(int32 I=0;I<Pasos;++I)
        {
            const int32 Desde=B+I*Lados;
            for(int32 H=0;H<Lados;++H)
            {
                const int32 I0=Desde+H,I1=Desde+(H+1)%Lados;
                G.Cara(I0,I1,I1+Lados);G.Cara(I0,I1+Lados,I0+Lados);
            }
        }
    }
    E.Tubo({{0.,.7,-4.58},{0.,.7,-4.98},{2.25,.7,-4.98},{2.25,.7,-4.58}},.043*Radio,Peptido,7);
    E.Rotulo({1.125,.7,-4.98},TEXT("22,5 nm entre bandas"),1,-4.6,Peptido);
}
static void Hileras(FAstraDibujo& E,double F)
{
    const double Juntas=Suave(F,11.,11.34);
    const double Arriba=Suave(F,11.82,12.20);
    const double L=FMath::Lerp(11.8,4.5,Juntas);
    E.Camara(V::ZeroVector,43.,-86.-4.*Arriba,4.-3.65*Arriba);
    for(int32 Sentido:{-1,1})
    {
        for(int32 J=-2;J<=2;++J)
        {
            const double Inicio=11.18+.26*(FMath::Abs(J)-1)+(J*Sentido>0?.097:0.);
            const double U=J==0?1.:Suave(F,Inicio,Inicio+.31);
            if(U<.002)continue;
            const double X=L*(J-.25*Sentido);
            const V Q(X,-.55*(1.-U),2.48*Arriba-Sentido*(L*.0595+4.37*(1.-U)));
            Unidad(E,Q,L,Sentido,1.,U);
        }
    }
    Bandas(E,F);
    if(F<12.)
    {
        E.Rotulo({-.25*L,.16,-.06*L},TEXT("Primera hilera"),-1,-3.3,Alfa);
        E.Rotulo({.25*L,.16,.06*L},TEXT("Segunda hilera"),1,3.7,Gamma);
        E.Dato(TEXT("Protofibrilla"),TEXT("Desfase de media longitud"),Peptido);
        E.Dato(TEXT("Montaje"),TEXT("Esquema abreviado"),Gamma);
    }
    else
    {
        E.Rotulo({-2.25,.03,-2.2},TEXT("Bandas transversales"),-1,-3.,Blanco);
        E.Rotulo({-1.125,.2,2.27},TEXT("Desfase molecular"),-1,4.4,Alfa);
        E.Dato(TEXT("Microscopía electrónica"),TEXT("Recreación 3D"),Gamma);
        E.Dato(TEXT("Periodo observado"),TEXT("22,5 nm"),Peptido);
        E.Dato(TEXT("Estudio"),TEXT("Weisel · 1986"),Crema);
    }
}

static void Red(FAstraDibujo& E,double F)
{
    const double Agrupa=Suave(F,13.01,13.59);
    const double Cruce=Suave(F,13.54,13.95);
    E.Camara(V::ZeroVector,44.,-101.+19.*Agrupa,7.);
    // Las hebras se juntan lateralmente y se separan en dos haces. Los enlaces
    // cortos representan un refuerzo dentro de la fibra, no uniones entre vasos.
    auto Q=[Agrupa,F](int32 J,double U){
        const double L=J<5?1.:-1.;
        const double A=2.*UE_DOUBLE_PI*J/10.+4.1*U+.58*F;
        const double X=20.*(U-.5);
        const double Bifurcacion=L*3.61*Suave(U,.46,1.);
        const double Inicial=(J-4.5)*.91+.17*Sen(13.*U+.8*J);
        const double Final=.83*Sen(A)+Bifurcacion+.35*Sen(6.*U);
        return V(X,.92*Coseno(A),FMath::Lerp(Inicial,Final,Agrupa));
    };
    for(int32 J=0;J<10;++J)
    {
        TArray<V> Eje;
        Eje.Reserve(69);
        for(int32 K=0;K<=68;++K)Eje.Add(Q(J,K/68.));
        E.Tubo(Eje,.182,J%2==0?0xE4BD88:0xC99C75,10);
        for(int32 K=-4;K<=4;++K)
        {
            const double T=.5+.107*K;
            E.Tubo({Q(J,T-.004),Q(J,T+.004)},.195,0x855A58,8);
        }
    }
    if(Cruce>.002)
    {
        for(int32 K=0;K<20;++K)
        {
            const double U=.053+.019*K;
            for(int32 J=0;J<10;++J)
            {
                const V P=Q(J,U),S=Q((J+1)%10,U+.012);
                const double A=Suave(Cruce,0.,.31+.67*U);
                E.Tubo({P,P+(S-P)*A},.043*A,Gamma,6);
                if(J%2==1)Punto(E,P+(S-P)*A,.067*A,0x95F4D8,7);
            }
        }
    }
    E.Rotulo(Q(5,.29),TEXT("Protofibrillas"),-1,4.6,Crema);
    E.Rotulo(Q(2,.87),TEXT("Rama de la fibra"),1,4.4,Peptido);
    if(Cruce>.08)E.Rotulo(Q(2,.22),TEXT("Enlaces covalentes"),-1,-3.7,Gamma);
    E.Dato(TEXT("Factor XIII activado"),TEXT("Refuerzo de la fibra"),Gamma);
    E.Dato(TEXT("Red de fibrina"),TEXT("Esquema tridimensional"),Crema);
}
static void Ensayo(FAstraDibujo& E,double F)
{
    const double Inicio=Suave(F,14.,14.59),Tira=Suave(F,14.52,15.90);
    E.Camara(V::ZeroVector,44.,-78.-12.*Inicio,6.-4.*Inicio);
    // Geometría ilustrativa de una fibra suspendida, sin inventar una curva
    // fuerza-deformación. Solo las dos medias y sus márgenes proceden del estudio.
    const V Base(-3.3,0.,2.18);
    const V Centro=Base+V(0.,0.,-6.33*Tira);
    const V Punta=Centro+V(0.,.1,2.46*(1.-Inicio));
    for(int32 L:{-1,1})
    {
        const V Pie=Base+V(3.42*L,0.,0.);
        E.Caja(Pie+V(1.14*L,-.38,-3.58),{1.14,1.47,3.43},0x294258);
        E.Caja(Pie+V(1.14*L,-.38,-.12),{1.18,1.51,.12},Discreto);
        E.Tubo({Pie+V(1.56*L,0.,.06),Pie+V(0.,0.,.06),Centro},.092,Crema,11);
        for(int32 J=1;J<7;++J)
        {
            const double U=J/7.;
            const V PuntoMedio=Pie+(Centro-Pie)*U;
            Punto(E,PuntoMedio,.098,Peptido,8);
        }
    }
    TArray<V> Piramide={Punta,Punta+V(-.58,-.44,1.51),Punta+V(.58,-.44,1.51),
                       Punta+V(.58,.44,1.51),Punta+V(-.58,.44,1.51)};
    E.Malla(Piramide,{0,2,1,0,3,2,0,4,3,0,1,4,1,2,3,1,3,4},0x7ABDD5);
    E.Caja(Punta+V(0.,-1.27,1.65),{.85,2.04,.15},Azul);
    E.Rotulo(Punta+V(.19,.34,.66),TEXT("Punta del microscopio"),-1,5.18,Azul);
    E.Rotulo((Base+V(3.42,0.,0.)+Centro)*.5,TEXT("Fibra en tensión"),-1,-4.,Peptido);
    if(F<15.)
    {
        E.Rotulo(Base+V(4.2,.8,-.12),TEXT("Soporte"),1,-1.3,Discreto);
        E.Dato(TEXT("Fuerza atómica"),TEXT("Una fibra aislada"),Peptido);
        E.Dato(TEXT("Movimiento de la punta"),TEXT("Recreación"),Azul);
        return;
    }
    const double Z=-3.85,H=.69;
    E.Tubo({{3.25,.05,Z},{9.3,.05,Z}},.036,Discreto,6);
    for(int32 J=0;J<2;++J)
    {
        const double X=4.74+2.98*J;
        const double Media=J==0?2.1:9.8,Error=J==0?.3:1.2;
        const uint32 RGB=J==0?Azul:Gamma;
        E.Caja({X,-.2,Z+H*Media*.5},{.74,.32,H*Media*.5},RGB);
        E.Tubo({{X,.21,Z+H*(Media-Error)},{X,.21,Z+H*(Media+Error)}},.034,Blanco,6);
        for(int32 L:{-1,1})
        {
            const double ZZ=Z+H*(Media+L*Error);
            E.Tubo({{X-.28,.21,ZZ},{X+.28,.21,ZZ}},.029,Blanco,6);
        }
        E.Rotulo({X,.21,Z+H*Media},J==0?TEXT("Alargamiento del 25 %"):TEXT("Al romperse"),
                 1,J==0?-2.5:4.6,RGB);
    }
    E.Dato(TEXT("Módulo al 25 %"),TEXT("2,1 ± 0,3 MPa"),Azul);
    E.Dato(TEXT("Módulo al romperse"),TEXT("9,8 ± 1,2 MPa"),Gamma);
    E.Dato(TEXT("Houser y col. · 2010"),TEXT("Fibras con enlaces XIIIa"),Crema);
}

static void Plaqueta(FAstraDibujo& E,V P,double R,double Activa,double K)
{
    if(R<.002)return;
    E.Bola(P,V(.96,.64,.49)*R,0xCCA091,FRotator(12.*Sen(K),0.,17.*Coseno(K)),15);
    for(int32 J=0;J<5;++J)
    {
        const double T=1.25664*J+K;
        Punto(E,P+V(.47*Coseno(T),.48,.25*Sen(T))*R,.113*R,0xA66677,7);
        if(Activa<=.002)continue;
        const V A=P+V(.72*Coseno(T),.13,.29*Sen(T))*R;
        const V B=A+V(.51*Coseno(T),.27*Sen(K+J),.42*Sen(T))*R*Activa;
        const V C=B+V(.27*Coseno(T+.53),.24*Coseno(K),.20*Sen(T+.53))*R*Activa;
        E.Tubo({A,B,C},.079*R*Activa,0xE9AE92,7);
    }
}

static void Pared(FAstraDibujo& E,double Abre)
{
    // Corte longitudinal abierto hacia la cámara, conservando la pared posterior.
    auto& G=E.Piel[0];
    constexpr int32 Filas=20,Anillos=30;
    const int32 B=G.V.Num();
    for(int32 I=0;I<=Filas;++I)
    {
        const double X=1.10*(I-10);
        for(int32 J=0;J<=Anillos;++J)
        {
            const double T=UE_DOUBLE_PI*(.5+double(J)/Anillos);
            const V U(0.,Coseno(T),Sen(T));
            const FColor C=Gradiente(0x632C37,0xB74A45,.13+.42*FMath::Abs(Sen(T))+.12*Sen(J+I));
            G.Vertice(V(X,0.,0.)+U*(4.12+.028*Sen(.83*I+J)),-U,C);
        }
    }
    for(int32 I=0;I<Filas;++I)
    {
        const int32 Inicio=B+I*(Anillos+1);
        for(int32 J=0;J<Anillos;++J)
        {
            const int32 A=Inicio+J,O=A+Anillos+1;
            G.Cara(A,O,O+1);G.Cara(A,O+1,A+1);
        }
    }
    for(int32 L:{-1,1})
    {
        E.Tubo({{-11.,-.16,4.54*L},{11.,-.16,4.54*L}},.57,0x823744,16);
        E.Tubo({{-11.,.31,4.51*L},{11.,.31,4.51*L}},.37,0xB75445,14);
        E.Tubo({{-11.,.049,4.08*L},{11.,.049,4.08*L}},.13,0xE29472,9);
        for(int32 J=-10;J<=10;++J)
            E.Bola({J*1.04,-.1,4.*L},{.50,.24,.109},0xCE7163,FRotator::ZeroRotator,8);
    }
    E.Bola({-1.19,-.46,-4.11},{5.11,2.74,3.13},0xAE663B,FRotator::ZeroRotator,36);
    for(int32 J=0;J<26;++J)
    {
        const double X=4.32*Sen(1.78*J),Z=-3.78+(1.43+1.15*Coseno(.86*J))*FMath::Sqrt(1.-FMath::Square(X/5.11));
        E.Bola({X-1.19,1.49+.24*Sen(.91*J),Z},{.24+.12*Sen(.44*J),.15,.19},
               0xE6A154,FRotator::ZeroRotator,9);
    }
    for(int32 L:{-1,1})
    {
        TArray<V> Cubierta;
        for(int32 J=0;J<=22;++J)
        {
            const double T=FMath::Lerp(.17*Abre,UE_DOUBLE_PI*.5,J/22.);
            Cubierta.Add({-1.19+5.19*L*Sen(T),1.03,-4.08+3.23*Coseno(T)+.26*Abre*FMath::Exp(-.55*J)});
        }
        E.Tubo(Cubierta,.164,Crema,10);
    }
}

static void MallaFibrina(FAstraDibujo& E,double Cierre,double Varia)
{
    auto Nudo=[Cierre,Varia](int32 I,int32 J,int32 Plano){
        const double X=(I-4)*.91+.13*Sen(1.1*I+2.4*J+Plano);
        const double Techo=(3.34+2.07*Cierre)*(1.-.044*X*X);
        const double Z=-1.12+Techo*J/6.+.16*Sen(1.47*J+2.65*I+Plano+.18*Varia);
        return V(-1.19+X,-.1+Plano*1.47+.21*Coseno(I+J*3.2+Varia*.09),Z);
    };
    for(int32 Plano=0;Plano<=1;++Plano)
    {
        for(int32 J=0;J<=6;++J)
        {
            for(int32 I=0;I<=8;++I)
            {
                const V P=Nudo(I,J,Plano);
                const double R=.031+.010*Sen(I+.38*J);
                if(I<8 && (I+J)%5!=1)E.Tubo({P,Nudo(I+1,J,Plano)},R,Crema,6);
                if(J<6 && (2*I+J)%4!=0)E.Tubo({P,Nudo(I,J+1,Plano)},R*.86,Peptido,6);
                if(I<8 && J<6 && (I+2*J)%3==0)E.Tubo({P,Nudo(I+1,J+1,Plano)},R,Crema,6);
                if(Plano==0 && (I+J)%3==1)E.Tubo({P,Nudo(I,J,1)},R*.76,Crema,5);
            }
        }
    }
}

static void Coronaria(FAstraDibujo& E,double F)
{
    const bool Lesion=F>=1. && F<2.;
    const double Cierre=Suave(F,17.,17.95);
    const double Ruptura=Lesion?Suave(F,1.04,1.43):1.;
    const double Abre=F<1.?Suave(F,.14,.97):(Lesion?1.:Suave(F,16.53,17.39));
    E.Camara(V(-1.2,0.,.47)*(1.-Abre),FMath::Lerp(25.,45.,Abre),-96.+10.*Abre,4.);
    Pared(E,Ruptura);
    if(Lesion)
    {
        for(int32 J=0;J<6;++J)
        {
            const double T=Suave(F,1.18+.062*J,1.69+.05*J);
            const V Inicio(-7.2+.68*J,.30,1.36+.68*Sen(2.44*J));
            const V Fin(-2.38+(J%3)*1.04,.26+.32*Coseno(J),-.38+.56*(J/3));
            const V Pos=Inicio+(Fin-Inicio)*T;
            Plaqueta(E,Pos,.68,T,.83*J);
        }
        E.Rotulo({-1.19,1.03,-.89},TEXT("Rotura de la cubierta"),-1,-1.8,Crema);
        E.Rotulo({.11,1.28,-2.64},TEXT("Placa en la pared"),1,-4.,Peptido);
        E.Rotulo({-1.19,.21,.2},TEXT("Plaquetas"),1,4.,Alfa);
        E.Dato(TEXT("Coronaria"),TEXT("Corte longitudinal"),Rojo);
        E.Dato(TEXT("Respuesta local"),TEXT("Adhesión y activación"),Crema);
    }
    else
    {
        for(int32 J=0;J<16;++J)
        {
            const double X=2.91*Sen(1.587*J+.33);
            const double U=.14+.71*Positivo(.618*J+.3);
            const double Z=-1.02+U*(3.19+2.01*Cierre)*(1.-.054*X*X);
            Plaqueta(E,{-1.19+X,.45+.54*Coseno(1.91*J),Z},.58+.11*Sen(J),1.,.74*J);
        }
        E.Hematie({-1.12,.91,.81+.54*Cierre},.79,.89,FRotator(16.,26.,57.));
        E.Hematie({.82,.89,.31},.74,.88,FRotator(-8.,32.,67.));
        MallaFibrina(E,Cierre,E.T);
        E.Rotulo({-2.92,1.36,1.06+.85*Cierre},TEXT("Red de fibrina"),-1,3.8,Peptido);
        E.Rotulo({-1.12,.99,.81+.54*Cierre},TEXT("Glóbulo rojo"),1,3.6,Alfa);
        if(F<17.)
        {
            E.Rotulo({.26,.82,-.19},TEXT("Plaquetas agrupadas"),1,-2.6,Crema);
            E.Dato(TEXT("Trombo coronario"),TEXT("Modelo 3D"),Peptido);
            if(F>=16.)E.Dato(TEXT("Silvain y col."),TEXT("45 trombos estudiados"),Gamma);
        }
        else
        {
            E.Rotulo({-1.19,.25,2.1+1.9*Cierre},TEXT("Paso de sangre"),-1,5.6,Gamma);
            E.Dato(TEXT("Obstrucción"),TEXT("Progresión ilustrativa"),Peptido);
            E.Dato(TEXT("Riesgo en el miocardio"),TEXT("Falta de oxígeno"),Alfa);
        }
    }
    // Unidades de escena, sin derivar velocidades ni pronóstico de la forma.
    // En el último plano cada partícula conserva su identidad. Las que ya
    // cruzaron la placa salen por la derecha. Las que llegan después se frenan.
    const bool Final=F>=16.;
    const double Transcurso=F-17.;
    for(int32 J=Final?-18:0;J<(Final?19:17);++J)
    {
        double X=-11.+22.*Positivo(.109*E.T+.6180339*J);
        if(Final)
        {
            const double Inicial=1.45*J+.13*Sen(J);
            if(Transcurso<=0.)X=Inicial+14.4*Transcurso;
            else if(J>=-2)X=Inicial+14.4*Transcurso*(1.-.35*Transcurso);
            else
            {
                const double Tope=-4.+.75*(J+3);
                const double Camino=FMath::Max(.1,Tope-Inicial);
                X=Tope-Camino*FMath::Exp(-14.4*Transcurso/Camino);
            }
            if(FMath::Abs(X)>11.3)continue;
        }
        const double Lateral=FMath::Abs(X+1.19);
        const double Proximidad=1.-Suave(Lateral,2.5,6.7);
        const double ZLibre=-2.73+5.35*Positivo(.4142136*J+.17);
        const double ZPaso=Lesion?1.25+.91*Sen(J):3.14+.11*Sen(J);
        const V P(X,-.87+1.04*Sen(J*.85),FMath::Lerp(ZLibre,ZPaso,Proximidad));
        E.Hematie(P,.58,.93,FRotator(10.*Sen(E.T+.36*J),13.*J,68.+12.*Sen(1.41*J)));
    }
}
}

void AstraFibrina(FAstraAtlas& A)
{
    using namespace AstraFibrinaNativa;
    FAstraDibujo& E=A.E;
    E.Capa=0;
    const double F=FMath::Clamp(double(E.Frase)+E.Fase,0.,17.99999);
    if(F<2. || F>=16.)Coronaria(E,F);
    else if(F<11.)
    {
        static const FCristal Datos;
        if(F<8.)Fibrinogeno(E,Datos,F);
        else if(F<10.)Corte(E,Datos,F);
        else Bolsillo(E,Datos,F);
    }
    else if(F<13.)Hileras(E,F);
    else if(F<14.)Red(E,F);
    else Ensayo(E,F);
    E.Capa=0;
}

