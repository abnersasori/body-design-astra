#include "AstraVolumen.h"

// Ventana molecular de la fase «Diana». El fármaco, el contorno local y la
// proteína comparten origen y transformación rígida. El movimiento corresponde
// al visor. No se interpola la unión ni se desplaza un ligando respecto al modelo.
namespace AstraDianasCardiovasculares
{
using V=FVector;
constexpr uint32 Oro=0xFFC657, Celeste=0x8ECCEE, Menta=0x70E0CB, Lila=0xB9ACEE;

struct FSeccion
{
    V P,X,Y;                 // nm y dos ejes de la sección de cinta
    double Ancho,Espesor;
    uint8 Tipo,Recorrido;
    bool Auxiliar()const{return (Tipo&1)!=0;}
    bool Inicio()const{return (Tipo&2)!=0;}
    bool CarbonoAlfa()const{return (Tipo&4)!=0;}
};
struct FAtomo
{
    V P;
    uint8 Elemento;
    bool Farmaco;
};
struct FLinea {V A,B;};

struct FArchivo
{
    TArray<FSeccion> Cinta;
    TArray<FAtomo> Atomos;
    TArray<FIntPoint> Enlaces;
    TArray<FLinea> Malla;
    bool Listo=false;

    explicit FArchivo(bool Beta)
    {
        const FString Nombre=Beta?TEXT("diana_7dhi.astra"):TEXT("diana_2p16.astra");
        TArray<uint8> Datos;
        if(!FFileHelper::LoadFileToArray(Datos,*AstraDatos::Ruta(Nombre))||Datos.Num()<52)return;
        const char* Firma=Beta?"ADIAN0017DHI68H":"ADIAN0012P16GG2";
        if(FMemory::Memcmp(Datos.GetData(),Firma,16)!=0)return;

        int32 Cursor=16;
        auto Entero=[&](){
            const int32 J=Datos[Cursor]+256*int32(Datos[Cursor+1]);
            Cursor+=2;
            return J;
        };
        auto Largo=[&](){
            const uint32 Bajo=uint32(Entero());
            return Bajo|(uint32(Entero())<<16);
        };
        auto Coordenada=[&](){
            const int32 N=Entero();
            return double(N>=32768?N-65536:N)*.0005;
        };
        auto Posicion=[&](){
            const double X=Coordenada();
            const double Y=Coordenada();
            const double Z=Coordenada();
            // Paso de la base dextrógira de los datos al espacio levógiro
            // de Unreal. Mantiene la quiralidad de la conformación publicada.
            return V(-X,Y,Z);
        };
        auto Componente=[&](){
            const int32 N=Datos[Cursor++];
            return double(N>=128?N-256:N)/120.;
        };
        auto Eje=[&](){
            const double X=Componente();
            const double Y=Componente();
            const double Z=Componente();
            return V(-X,Y,Z).GetSafeNormal();
        };

        const uint32 Secciones=Largo();
        const uint32 Principal=Largo();
        const uint32 Apoyo=Largo();
        const uint32 Cuenta=Largo();
        const uint32 Ligando=Largo();
        const uint32 Uniones=Largo();
        const uint32 EnlacesFarmaco=Largo();
        const uint32 Lineas=Largo();
        const uint32 Control=Largo();
        if(Principal!=(Beta?290u:234u)||Apoyo!=(Beta?216u:52u)||Ligando!=(Beta?17u:34u))return;
        if(EnlacesFarmaco!=(Beta?17u:38u)||Uniones<EnlacesFarmaco||Uniones>1024u)return;
        if(Secciones<Principal+Apoyo||Secciones>2000u||Cuenta<Ligando||Cuenta>512u||Lineas>3500u)return;
        if(52u+16u*Secciones+8u*Cuenta+4u*Uniones+12u*Lineas!=uint32(Datos.Num()))return;
        uint32 Suma=0;
        for(int32 J=Cursor;J<Datos.Num();++J)Suma=31u*Suma+uint32(Datos[J]);
        if(Suma!=Control)return;

        uint32 Recuento[2]={};
        Cinta.Reserve(int32(Secciones));
        for(uint32 J=0;J<Secciones;++J)
        {
            const V P=Posicion();
            const V X=Eje();
            V Y=Eje();
            // La sección elíptica no cambia al invertir el recorrido del aro.
            Y=-(Y-X*(Y|X)).GetSafeNormal();
            const double Ancho=.002*Datos[Cursor++];
            const double Espesor=.002*Datos[Cursor++];
            const uint8 Tipo=Datos[Cursor++];
            const uint8 U=Datos[Cursor++];
            if((Tipo>>3)>2||X.IsNearlyZero()||Y.IsNearlyZero()||Ancho<=0.||Espesor<=0.)return;
            const FSeccion S{P,X,Y,Ancho,Espesor,Tipo,U};
            if(S.CarbonoAlfa())++Recuento[S.Auxiliar()?1:0];
            if(J==0 && !S.Inicio())return;
            Cinta.Add(S);
        }
        if(Recuento[0]!=Principal||Recuento[1]!=Apoyo)return;
        Atomos.Reserve(int32(Cuenta));
        for(uint32 J=0;J<Cuenta;++J)
        {
            const V P=Posicion();
            const uint8 Elemento=Datos[Cursor++];
            const bool Farmaco=Datos[Cursor++]!=0;
            if(Elemento>3||Farmaco!=(J<Ligando))return;
            Atomos.Add(FAtomo{P,Elemento,Farmaco});
        }
        Enlaces.Reserve(int32(Uniones));
        for(uint32 J=0;J<Uniones;++J)
        {
            const int32 A=Entero();
            const int32 B=Entero();
            if(!Atomos.IsValidIndex(A)||!Atomos.IsValidIndex(B)||A==B)return;
            if(Atomos[A].Farmaco!=Atomos[B].Farmaco||Atomos[A].Farmaco!=(J<EnlacesFarmaco))return;
            Enlaces.Emplace(A,B);
        }
        Malla.Reserve(int32(Lineas));
        for(uint32 J=0;J<Lineas;++J)
        {
            const V A=Posicion();
            const V B=Posicion();
            Malla.Add(FLinea{A,B});
        }
        Listo=Cursor==Datos.Num();
    }
};
static const FArchivo& DatosDe(bool Beta)
{
    if(Beta)
    {
        static const FArchivo Salbutamol(true);
        return Salbutamol;
    }
    static const FArchivo Apixaban(false);
    return Apixaban;
}

static double Paso(double U,double A,double B)
{
    const double X=FMath::Clamp((U-A)/(B-A),0.,1.);
    return X*X*(3.-2.*X);
}
static FColor Tinte(uint32 A,uint32 B,double U)
{
    return FMath::Lerp(AstraColor(A),AstraColor(B),float(FMath::Clamp(U,0.,1.))).ToFColor(false);
}

struct FPlano
{
    bool Beta;
    double U,S,Giro,Elevacion,Detalle,Mapa,Atomico;
    V Centro,Ojo,Derecha,Arriba;

    FPlano(bool EsReceptor,double Curso):Beta(EsReceptor),U(Curso)
    {
        // U abarca el título y la explicación de la diana. Sin depender del
        // tiempo del sistema, el desplazamiento del reproductor es reversible.
        if(Beta)
        {
            Detalle=Paso(U,.085,.294)*(1.-Paso(U,.421,.687));
            Mapa=Paso(U,.245,.285)*(1.-Paso(U,.393,.428));
            Giro=-136.+35.*Paso(U,0.,.267)+32.*Paso(U,.223,.514)+42.*Paso(U,.463,1.);
            Elevacion=5.4+14.*Paso(U,.075,.26)-16.*Paso(U,.273,.621)+4.*Paso(U,.68,1.);
            // +Z molecular apunta de G alfa hacia el receptor.
            S=1.394*FMath::Pow(7.18,Detalle);
            const V C(-.49,-.03,-2.88-.43*Paso(U,.445,.71)*(1.-Paso(U,.775,1.)));
            Centro=C*(1.394*(1.-Detalle))+V(0.,0.,.32)*Detalle;
        }
        else
        {
            Detalle=Paso(U,.113,.372)*(1.-Paso(U,.634,.933));
            Mapa=Paso(U,.381,.429)*(1.-Paso(U,.555,.602));
            Giro=-48.-30.*Paso(U,0.,.37)-33.*Paso(U,.346,.735)-18.*Paso(U,.658,1.);
            Elevacion=11.+21.*Paso(U,.092,.361)-14.*Paso(U,.354,.63)-11.*Paso(U,.661,1.);
            // La cadena ligera queda debajo del dominio catalítico del factor Xa.
            S=2.56*FMath::Pow(2.92,Detalle);
            Centro=V(.50,-.65,-1.985)*(2.56*(1.-Detalle))+V(-.43,0.,-.87)*Detalle;
        }
        Atomico=Paso(Detalle,.38,.93);
        const FRotationMatrix R(FRotator(-Elevacion,Giro,0.));
        Ojo=-R.GetScaledAxis(EAxis::X);
        Derecha=R.GetScaledAxis(EAxis::Y);
        Arriba=R.GetScaledAxis(EAxis::Z);
        Centro-=Derecha*(Beta?.54:.92)+Arriba*.23;
    }

    V Mundo(const V& P)const{return P*S-Centro;}

    // La cámara presenta la región de interés dentro de la columna izquierda.
    // Reservar espacio para la cabecera, las guías y el pie también cuando
    // el aumento deja fuera los extremos de la cadena. Se atenúan en el borde
    // la cinta y los trazos vecinos, sin desplazar ni ocultar el fármaco.
    double Margen(const V& P)const
    {
        const double Frente=P|Ojo;
        const double D=FMath::Max(.58,1.-Frente/61.);
        const double X=((P|Derecha)-.113*Frente)/D;
        const double Z=((P|Arriba)+.011*Frente)/D;
        const double XX=FMath::Square((X-.51)/6.19);
        const double ZZ=FMath::Square((Z-.14)/7.36);
        return 1.-Paso(XX*XX+ZZ*ZZ,.48,1.);
    }

    double Ventana(const V& Q)const
    {
        // Abrir un corte a través de los elementos anteriores al ligando.
        // Esta ventana de dibujo no representa un conducto en la molécula.
        const double Profundidad=Q|Ojo;
        const double Radio=FMath::Sqrt(FMath::Max(0.,Q.SizeSquared()-Profundidad*Profundidad));
        const double Borde=Beta?.604:.886;
        const double Corte=Paso(Profundidad,-.12,.085)*(1.-Paso(Radio,Borde,Borde+.32));
        const double Fuera=Paso(Q.Size()*S,18.,24.);
        return (1.-Corte)*(1.-Fuera)*Margen(Mundo(Q));
    }
};

// El extremo de cada guía sigue una pequeña región proyectada. Ponderar áreas
// próximas evita saltos entre átomos adyacentes durante el giro o el acercamiento.
// La operación es reversible al buscar otro instante del vídeo.
struct FAncla
{
    V Suma=V::ZeroVector;
    double Peso=0.;
    void Considera(const FPlano& C,const V& Q,double X,double Z,double Visible,double Radio2=3.15)
    {
        if(Visible<=.12)return;
        const double U=Q|C.Derecha;
        const double Vt=Q|C.Arriba;
        const double F=Q|C.Ojo;
        const double D=FMath::Square(X-U)+FMath::Square(Z-Vt)-.39*F;
        if(D>151.)return;
        const double W=Paso(Visible,.12,.84)*FMath::Exp(-D/Radio2);
        Suma+=Q*W;
        Peso+=W;
    }
    bool Existe()const{return Peso>1.e-18;}
    V Centro()const{return Existe()?Suma*(1./Peso):V::ZeroVector;}
};
struct FAnclas
{
    FAncla Tecnica,Apoyo,Bolsillo,Contorno;
    V Farmaco=V::ZeroVector;
    void Proteina(const FPlano& C,const V& P,double Visible)
    {
        Tecnica.Considera(C,P,-3.7+.9*C.Detalle,4.1+2.38*C.Detalle,Visible,2.49);
        Bolsillo.Considera(C,P,-3.6,-4.1,Visible);
    }
};

static FColor ColorCinta(const FPlano& C,const FSeccion& S,double Visible)
{
    const double U=S.Recorrido/255.;
    const bool Aux=S.Auxiliar();
    const uint8 Clase=S.Tipo>>3;
    const double Luz=Clase==1?.15:(Clase==2?.26:0.);
    const double Senal=C.Beta && Aux?Paso(C.U,.437,.629)*(1.-Paso(C.U,.815,.987)):0.;
    const uint32 Desde=Aux?0x565D90:(C.Beta?0x256476:0x305A89);
    const uint32 Hasta=Aux?0xC5ADF7:(C.Beta?0x6CE6CD:0x86D6EA);
    const double T=.18+.32*U+Luz+.28*Senal;
    const FLinearColor Base=FMath::Lerp(AstraColor(Desde),AstraColor(Hasta),float(T));
    const double Fuerza=Visible*(1.-.52*C.Detalle);
    return FMath::Lerp(AstraColor(0x15344C),Base,float(Fuerza)).ToFColor(false);
}

static void Cadenas(FAstraDibujo& E,const FArchivo& D,const FPlano& C,FAnclas& Puntos)
{
    auto& G=E.Piel[0];
    constexpr int32 Lados=8;
    double X[Lados],Y[Lados];
    for(int32 J=0;J<Lados;++J)
    {
        const double A=2.*UE_DOUBLE_PI*J/Lados;
        X[J]=FMath::Cos(A);
        Y[J]=FMath::Sin(A);
    }
    int32 Ultimo=INDEX_NONE;
    for(const FSeccion& S:D.Cinta)
    {
        if(S.Inicio())Ultimo=INDEX_NONE;
        const double Corte=C.Ventana(S.P);
        if(Corte<.03){Ultimo=INDEX_NONE;continue;}
        const V Centro=C.Mundo(S.P);
        // Se reduce la anchura de la cinta al revelar las cadenas laterales.
        // El centro de cada nodo permanece en su coordenada original.
        const double R=C.S*Corte*(1.-.54*C.Atomico);
        const FColor Color=ColorCinta(C,S,Corte);
        const int32 Base=G.V.Num();
        for(int32 J=0;J<Lados;++J)
        {
            const V A=S.X*X[J],B=S.Y*Y[J];
            const V Normal=(A*S.Espesor+B*S.Ancho).GetSafeNormal();
            G.Vertice(Centro+(A*S.Ancho+B*S.Espesor)*R,Normal,Color);
        }
        if(Ultimo!=INDEX_NONE)
        {
            for(int32 J=0;J<Lados;++J)
            {
                const int32 K=(J+1)%Lados;
                G.Cara(Ultimo+J,Ultimo+K,Base+K);
                G.Cara(Ultimo+J,Base+K,Base+J);
            }
        }
        Ultimo=Base;
        if(S.CarbonoAlfa())
        {
            if(S.Auxiliar())Puntos.Apoyo.Considera(C,Centro,-3.6,-4.1,Corte);
            else Puntos.Proteina(C,Centro,Corte);
        }
    }
}

static void Moleculas(FAstraDibujo& E,const FArchivo& D,const FPlano& C,FAnclas& Puntos)
{
    // Paleta de identidad molecular. El oro identifica el esqueleto del fármaco.
    // Se omiten hidrógenos y se usa un cilindro por conexión representada.
    constexpr double Radios[4]={.065,.063,.059,.076};
    constexpr uint32 Ligando[4]={0xFFBD48,0x559EFF,0xFA634A,0xF3CD67};
    constexpr uint32 Proteina[4]={0x56979F,0x5882A4,0xAE6A68,0xBA9662};
    TArray<double,TInlineAllocator<224>> Mostrar;
    Mostrar.SetNumUninitialized(D.Atomos.Num());
    for(int32 I=0;I<D.Atomos.Num();++I)
    {
        const FAtomo& A=D.Atomos[I];
        const V Centro=C.Mundo(A.P);
        const uint8 K=A.Elemento;
        if(A.Farmaco)
        {
            Mostrar[I]=1.;
            const double R=Radios[K]*C.S*(1.+.32*(1.-C.Detalle));
            E.Bola(Centro,V(R),Ligando[K],FRotator::ZeroRotator,20);
            // Mismo carbono de la molécula durante toda la secuencia.
            if(I==(C.Beta?1:8))Puntos.Farmaco=Centro;
        }
        else
        {
            const double Visible=C.Ventana(A.P)*C.Atomico;
            Mostrar[I]=Visible;
            if(Visible<.08)continue;
            E.Bola(Centro,V(Radios[K]*.84*C.S*Visible),Proteina[K],FRotator::ZeroRotator,9);
            Puntos.Proteina(C,Centro,Visible*.55);
        }
    }
    for(const FIntPoint& Par:D.Enlaces)
    {
        const FAtomo& A=D.Atomos[Par.X];
        const FAtomo& B=D.Atomos[Par.Y];
        const double Visto=FMath::Min(Mostrar[Par.X],Mostrar[Par.Y]);
        if(Visto<.08)continue;
        E.Tubo({C.Mundo(A.P),C.Mundo(B.P)},C.S*Visto*(A.Farmaco?.023:.014),
               A.Farmaco?0xFFD687:0x597F8D,A.Farmaco?10:6);
    }
}

// Contorno tridimensional fijo en el mismo lugar que las coordenadas. La crio-ME
// usa el mapa EMD-30681 al nivel del autor. Para 2P16 se usa el mapa CCP4 de PDBe.
// Se muestra el entorno local, sin confundirlo con un límite físico de la molécula.
static void Contorno(FAstraDibujo& E,const FArchivo& D,const FPlano& C,FAnclas& Puntos)
{
    if(C.Mapa<.025)return;
    auto& G=E.Piel[1];
    const FColor Color=Tinte(0x6DCEE8,0xA0F0EC,C.Mapa);
    for(const FLinea& L:D.Malla)
    {
        const V A=C.Mundo(L.A),B=C.Mundo(L.B);
        const double M=C.Margen((A+B)*.5);
        if(M<.055)continue;
        const double R=(C.Beta?.047:.038)*C.Mapa*M;
        const V Eje=(B-A).GetSafeNormal();
        V X=V::ZeroVector,Y=V::ZeroVector;
        Eje.FindBestAxisVectors(X,Y);
        Y=Eje^X;
        const int32 Base=G.V.Num();
        for(const V& N:{X,Y,-X,-Y})
        {
            G.Vertice(A+N*R,N,Color);
            G.Vertice(B+N*R,N,Color);
        }
        for(int32 J=0;J<4;++J)
        {
            const int32 H=Base+J*2;
            const int32 K=Base+((J+1)%4)*2;
            G.Cara(H,K,K+1);G.Cara(H,K+1,H+1);
        }
        Puntos.Contorno.Considera(C,A,-4.,-3.2,((A|C.Ojo)+.22)*M);
    }
}

static void Rotulos(FAstraDibujo& E,const FPlano& C,const FAnclas& P)
{
    const uint32 RGB=C.Beta?Menta:Celeste;
    if(P.Tecnica.Existe())
    {
        E.Rotulo(P.Tecnica.Centro(),C.Beta?TEXT("Crio-ME 7DHI · β2 mod."):TEXT("Rayos X 2P16 · Xa humano"),-1,6.89,RGB);
    }
    E.Rotulo(P.Farmaco,C.Beta?TEXT("(R)-salbutamol"):TEXT("Apixabán"),1,5.94,Oro);
    if(!P.Bolsillo.Existe())return;
    V Referencia=P.Bolsillo.Centro();
    const TCHAR* Etiqueta=C.Beta?TEXT("Cavidad del receptor"):TEXT("Cavidad del factor Xa");
    uint32 Tono=RGB;
    if(P.Contorno.Existe())
    {
        const double W=Paso(C.Mapa,.035,.695);
        Referencia=FMath::Lerp(Referencia,P.Contorno.Centro(),W);
        if(W>.5)
        {
            Etiqueta=C.Beta?TEXT("Mapa EMD-30681"):TEXT("Densidad · PDBe");
            Tono=0x86E6EC;
        }
    }
    else if(C.Detalle<.335 && P.Apoyo.Existe())
    {
        const double W=Paso(C.Detalle,.145,.335);
        Referencia=FMath::Lerp(P.Apoyo.Centro(),Referencia,W);
        if(W<.5)
        {
            Etiqueta=C.Beta?TEXT("Gαs humana"):TEXT("Cadena ligera");
            Tono=Lila;
        }
    }
    E.Rotulo(Referencia,Etiqueta,-1,-6.18,Tono);
}

static void Pintar(FAstraDibujo& E,const FArchivo& D,const FPlano& C)
{
    const int32 CapaPrevia=E.Capa;
    E.Capa=0;
    E.Camara(V::ZeroVector,43.,C.Giro,C.Elevacion);
    FAnclas P;
    Cadenas(E,D,C,P);
    Moleculas(E,D,C,P);
    Contorno(E,D,C,P);
    Rotulos(E,C,P);
    E.Capa=CapaPrevia;
}
}

bool AstraDianaCardio(FAstraDibujo& E,const FString& Caso,double U)
{
    const bool Beta=Caso==TEXT("p_bronquio");
    if((!Beta && Caso!=TEXT("c_embolia"))||!FMath::IsFinite(U))return false;
    const auto& Datos=AstraDianasCardiovasculares::DatosDe(Beta);
    if(!Datos.Listo)return false;
    const AstraDianasCardiovasculares::FPlano Plano(Beta,FMath::Clamp(U,0.,1.));
    AstraDianasCardiovasculares::Pintar(E,Datos,Plano);
    return true;
}

