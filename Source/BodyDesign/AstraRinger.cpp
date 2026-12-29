#include "AstraPantalla.h"
#include <initializer_list>

// Anatomy Astra · instrumentos de Roy y lecturas de Ringer.
// Las coordenadas de la tinta de 1883 y las series humanas de Body Design
// proceden de fuentes distintas. Nunca se utiliza una para calibrar la otra.
namespace AstraRanaHistorica
{
using V=FVector;
using D=FAstraDibujo;
using P2=FVector2D;
constexpr double Tau=2.*UE_DOUBLE_PI;
constexpr uint32 Bronce=0xB88041,Laton=0xDCB571,Borde=0xE4C99A,Palido=0xF4E2BB,
    Plata=0xAAC6CE,Obsidiana=0x213444,Acero=0x516473,Negro=0x17232E,
    Madera=0x76432D,Raiz=0x452C25,Marfil=0xE9D7AD,Rubor=0xF69083,
    Aceite=0xC9B079,Vidrio=0x9DCBD3,Luz=0xCBF1F2,Azul=0x74D7FF,
    Calcio=0xF3C56A,Rojo=0xFF8877,Menta=0x77E2CB;
constexpr int32 NHumano=218,NCrestas=18;
const V Arriba(0.,0.,1.),Frente(0.,1.,0.),Derecha(1.,0.,0.);
static double Suave(double Q,double A,double B)
{
    const double H=FMath::Clamp((Q-A)/(B-A),0.,1.);
    return H*H*(3.-2.*H);
}
static double Fase(double T){return T-FMath::FloorToDouble(T);}
static double C(double U){return FMath::Cos(U);}
static double S(double U){return FMath::Sin(U);}
static FColor Ilumina(uint32 Rgb,double K)
{
    FLinearColor Col=AstraColor(Rgb);
    Col.R*=float(K);Col.G*=float(K);Col.B*=float(K);
    return Col.ToFColor(false);
}
static FColor Mezcla(uint32 A,uint32 B,double W)
{
    return FMath::Lerp(AstraColor(A),AstraColor(B),float(FMath::Clamp(W,0.,1.))).ToFColor(false);
}

// En el archivo hay dos registros humanos de voltaje y calcio. La fuerza
// ya está en el atlas. El segundo bloque de la figura 3B está en píxeles.
// No hay una conversión válida a segundos, presión ni volumen absoluto.
struct FRegistro
{
    double Potencial[2][NHumano]={};
    double Iones[2][NHumano]={};
    P2 Cresta[NCrestas];
    TArray<P2> Tinta;
    bool Listo=false;

    FRegistro()
    {
        TArray<uint8> Datos;
        if(!FFileHelper::LoadFileToArray(Datos,*AstraDatos::Ruta(TEXT("ringer.astra"))))return;
        if(Datos.Num()!=2812||FMemory::Memcmp(Datos.GetData(),"ARING002",8)!=0)return;
        int32 P=8;
        auto Leer16=[&](){
            const int32 X=Datos[P]+256*int32(Datos[P+1]);
            P+=2;
            return X;
        };
        auto Leer32=[&](){
            const uint32 Lo=uint32(Leer16());
            const uint32 Hi=uint32(Leer16());
            return Lo|(Hi<<16);
        };
        if(Leer32()!=218u||Leer32()!=243u||Leer32()!=18u)return;
        const uint32 Valor=Leer32();
        uint32 Control=0;
        for(int32 J=P;J<Datos.Num();++J)Control=31u*Control+uint32(Datos[J]);
        if(Control!=Valor)return;
        for(int32 J=0;J<2;++J)
        {
            for(int32 K=0;K<NHumano;++K)
            {
                const int32 L=Leer16();
                Potencial[J][K]=double(L>=32768?L-65536:L)*.1;
                Iones[J][K]=.0001*Leer16();
                if(Potencial[J][K]<-100.||Potencial[J][K]>40.||Iones[J][K]>1.1)return;
            }
        }
        Tinta.Reserve(243);
        for(int32 J=0;J<243;++J)
        {
            const double X=2000.+.01*Leer16();
            const double Y=Leer16()/65535.;
            if(J && Tinta.Last().X>=X)return;
            Tinta.Emplace(X,Y);
        }
        for(int32 J=0;J<NCrestas;++J)
        {
            const double X=2000.+.01*Leer16();
            const double Y=.01*Leer16();
            if(X<2006.||X>2588.||Y<310.||Y>420.||(J && Cresta[J-1].X>=X))return;
            Cresta[J]=P2(X,Y);
        }
        Listo=P==Datos.Num() && Tinta.Num()==243 && Tinta[0].X==2006. && Tinta.Last().X==2588.;
    }
    double PulsoPapel(double X)const
    {
        if(!Listo||X<=Tinta[0].X||X>=Tinta.Last().X)return 0.;
        int32 L=0,H=Tinta.Num()-1;
        while(H-L>1)
        {
            const int32 K=(L+H)/2;
            if(Tinta[K].X<=X)L=K;
            else H=K;
        }
        const double U=(X-Tinta[L].X)/(Tinta[H].X-Tinta[L].X);
        return FMath::Lerp(Tinta[L].Y,Tinta[H].Y,U);
    }
};
static const FRegistro& Registro()
{
    static const FRegistro Memoria;
    return Memoria;
}

constexpr double PasoModerno=12.;
struct FPlano {double Q;V Centro;double Dist,Giro,Alt;};
static FPlano Camara(double Q)
{
    // Parámetros de encuadre en la misma escena. La cámara cruza la mesa
    // desde el tonómetro hacia el modelo moderno y luego vuelve al registro.
    static const FPlano Guia[]={
        {0.,{-.35,.30,-.03},55.,-116.,13.6},
        {.52,{-.10,.82,-.12},49.,-99.,8.2},
        {1.03,{-2.63,1.55,1.22},22.7,-74.,6.6},
        {1.43,{-2.68,1.52,1.52},17.7,-63.,4.4},
        {1.86,{-2.90,1.38,.55},33.5,-84.,8.5},
        {2.14,{-2.74,1.56,-.09},28.,-90.,5.8},
        {2.35,{-2.92,1.60,-1.34},21.8,-97.,3.3},
        {2.58,{.82,1.52,-1.46},35.4,-95.,5.9},
        {2.86,{4.96,1.52,-1.41},22.7,-70.,5.4},
        {3.16,{-.71,.57,-.27},52.9,-98.,10.1},
        {3.48,{-7.89,.44,-1.64},27.8,-108.,11.6},
        {3.69,{-7.90,.45,-1.64},27.5,-102.,10.2},
        {3.95,{12.15,.44,-.20},55.,-90.,10.},
        {4.24,{33.46,.58,.08},43.,-76.,7.},
        {4.67,{34.43,.45,.16},38.7,-86.,4.},
        {5.14,{34.75,.41,.02},38.1,-98.,6.},
        {5.78,{33.64,.53,.16},42.,-106.,7.},
        {6.12,{29.17,.48,.36},29.,-111.,8.},
        {6.52,{28.20,.63,.46},20.9,-69.,10.4},
        {6.67,{28.41,.61,.31},23.1,-73.,9.8},
        {6.97,{14.18,.59,-.12},54.,-87.,10.5},
        {7.22,{-.02,.49,-.18},48.,-98.,10.7},
        {7.47,{-2.76,1.35,.26},26.,-92.,5.4},
        {7.73,{-2.77,1.55,-.61},22.5,-63.,3.1},
        {8.05,{.44,1.39,-1.18},37.,-88.,7.},
        {8.42,{4.17,1.52,-1.34},22.5,-65.,6.2},
        {8.98,{5.12,1.29,-1.36},17.5,-64.,4.2},
        {9.15,{5.21,1.29,-1.38},17.1,-64.,4.2},
        {10.76,{33.58,.44,.11},43.,-98.,8.7},
        {11.57,{34.20,.55,.18},40.1,-87.,5.5},
        {12.,{33.89,.55,.10},43.5,-79.,5.8}
    };
    constexpr int32 N=UE_ARRAY_COUNT(Guia);
    int32 J=0;
    while(J<N-2 && Q>Guia[J+1].Q)++J;
    const FPlano& A=Guia[J];
    const FPlano& B=Guia[J+1];
    const double W=Suave(Q,A.Q,B.Q);
    V Centro=FMath::Lerp(A.Centro,B.Centro,W);
    // El desplazamiento horizontal no se detiene a mitad del viaje.
    if(Q>3.69&&Q<4.24)Centro.X=FMath::Lerp(-7.90,33.46,Suave(Q,3.69,4.24));
    if(Q>6.67&&Q<7.22)Centro.X=FMath::Lerp(28.41,-.02,Suave(Q,6.67,7.22));
    return {Q,Centro,FMath::Lerp(A.Dist,B.Dist,W),
            FMath::Lerp(A.Giro,B.Giro,W),FMath::Lerp(A.Alt,B.Alt,W)};
}

// El brazo de la varilla y la pluma están al mismo lado del fulcro, tal como
// se aprecia en Roy, lámina XV, figura 2. Los tamaños son del dibujo.
constexpr double XCamara=-2.70,YPieza=1.55,XPivote=-4.16,ZTinta=-2.01,
    TamborX=5.75,RTambor=2.31,TamborY=YPieza-RTambor,
    Corto=XCamara-XPivote,Largo=TamborX-XPivote,
    RadioV=.67,AltoV=1.86,RadioEmbolo=.52,SeccionY=.84,Estrechamiento=.12,
    V0=UE_DOUBLE_PI*RadioV*RadioV*SeccionY*AltoV*(2.*.72*.72/3.+2.*.72*.42/3.+.2*.42*.42),
    Carrera=V0*Estrechamiento/(UE_DOUBLE_PI*RadioEmbolo*RadioEmbolo),
    PasoAngular=.0104;
const V Fulcro(XPivote,YPieza,ZTinta);

struct FCiclo
{
    const FRegistro& R;
    double T,Q,Marca,Altura,Subida,Perfil,RelojHumano;
    bool Documento,Bajo;
    V Entrada,Pluma,Brazo;
    static constexpr double PeriodoPapel=38.;
    FCiclo(FAstraAtlas& A,const FRegistro& Datos)
        :R(Datos),T(A.E.T),Q(FMath::Clamp(double(A.E.Frase)+A.E.Fase,0.,12.))
    {
        auto Inicio=[&A](int32 J,double Alternativa){
            return A.Cap().Inicio.IsValidIndex(J)?A.Cap().Inicio[J]:Alternativa;
        };
        Documento=Q>=6.69;
        // Antes se repite una cresta para seguir la transmisión del movimiento.
        // Al volver al instrumento, el avance recorre la figura 3B sin reinicios.
        if(Documento)
        {
            const double Primero=Inicio(7,81.);
            const double Ultimo=Inicio(9,99.);
            const double W=FMath::Clamp((T-Primero)/FMath::Max(.1,Ultimo-Primero-.28),0.,1.);
            Marca=2006.+582.*W;
        }
        else Marca=T*17.4+12.;
        Altura=Nivel(Marca);
        Subida=Carrera*Altura;
        Perfil=Subida/Corto;
        Entrada=Fulcro+V(Corto,0.,Subida);
        Pluma=Fulcro+V(Largo,0.,Largo*Perfil);
        Brazo=(Entrada-Fulcro).GetSafeNormal();
        const double Cambio=Inicio(5,59.35)+1.18;
        // Cada ciclo humano de 872 ms se recorre cinco veces más despacio.
        RelojHumano=Fase((T-Cambio)/4.36);
        Bajo=T>=Cambio-2.*4.36 && T<Cambio;
    }
    double Nivel(double X)const
    {
        const double Pos=Documento?X:2358.+PeriodoPapel*Fase(X/PeriodoPapel);
        return R.PulsoPapel(Pos);
    }
};


// Piezas de revolución para los perfiles de vidrio, latón y madera.
struct FNudo {double Z,Radio;};
static void Torno(D& E,V Centro,V Eje,std::initializer_list<FNudo> Perfil,
                  uint32 Rgb,int32 Lados=20,double Estrias=0.,bool Cristal=false)
{
    const int32 N=int32(Perfil.size());
    if(N<2||Lados<5||!Eje.Normalize())return;
    const FNudo* F=Perfil.begin();
    V X=V::ZeroVector,Y=V::ZeroVector;
    Eje.FindBestAxisVectors(X,Y);
    Y=Eje^X;
    auto& G=E.Piel[Cristal?1:0];
    const int32 B=G.V.Num();
    const V Iluminacion(-.43,.83,.36);
    for(int32 I=0;I<N;++I)
    {
        const FNudo& A=F[FMath::Max(I-1,0)];
        const FNudo& Z=F[FMath::Min(I+1,N-1)];
        const V Base=Centro+Eje*F[I].Z;
        for(int32 J=0;J<Lados;++J)
        {
            const double Ang=Tau*J/Lados;
            const V Radial=X*C(Ang)+Y*S(Ang);
            const V Normal=(Radial*(Z.Z-A.Z)-Eje*(Z.Radio-A.Radio)).GetSafeNormal();
            const double L=FMath::Max(0.,Normal|Iluminacion);
            const double PerfilLuz=.57+.47*L+.31*FMath::Pow(L,14.);
            const double Relieve=(J&1)?1.:1.-Estrias;
            const double Brillo=(J&1)?1.:1.-Estrias*3.8;
            G.Vertice(Base+Radial*(F[I].Radio*Relieve),Normal,Ilumina(Rgb,PerfilLuz*Brillo));
        }
        if(!I)continue;
        const int32 Inicio=B+(I-1)*Lados;
        for(int32 J=0;J<Lados;++J)
        {
            const int32 I0=Inicio+J,I1=Inicio+(J+1)%Lados;
            if(F[I-1].Radio>0.)G.Cara(I0,I1,I1+Lados);
            if(F[I].Radio>0.)G.Cara(I0,I1+Lados,I0+Lados);
        }
    }
}
static void Disco(D& E,V O,V Z,double Radio,double H,uint32 Tono,int32 N=22,double Ranura=0.)
{
    const double R=Radio,A=H*.5;
    Torno(E,O,Z,{{-A,0.},{-A,R*.94},{-A*.69,R},{A*.69,R},{A,R*.94},{A,0.}},Tono,N,Ranura);
}
static void Aro(D& E,V Centro,V Z,double Radio,double R,uint32 Color,int32 N=24,bool Cristal=false)
{
    Torno(E,Centro,Z,{{0.,Radio-R},{-R,Radio},{0.,Radio+R},{R,Radio},{0.,Radio-R}},Color,N,0.,Cristal);
}
static void Vara(D& E,V A,V B,double R,uint32 Tono,int32 Lados=8)
{
    if((A-B).SizeSquared()>1.e-8)E.Tubo({A,B},R,Tono,Lados);
}
static void Boton(D& E,V O,V Z,double R)
{
    Disco(E,O,Z,R,R*.76,Bronce,16,.06);
    Disco(E,O+Z*(.42*R),Z,R*.52,R*.17,Laton,14);
    const V L=(Z|Arriba)>.5?Frente:Arriba;
    const V P=O+Z*(R*.54);
    Vara(E,P-L*(R*.31),P+L*(R*.31),R*.067,Raiz,5);
}
static void Curva(D& E,V A,V B,V H,V K,double R,uint32 Color,int32 N=14,int32 Lados=7)
{
    TArray<V> P;
    P.Reserve(N+1);
    for(int32 J=0;J<=N;++J)
    {
        const double U=double(J)/N,W=1.-U;
        P.Add(A*(W*W*W)+B*(3.*W*W*U)+H*(3.*W*U*U)+K*(U*U*U));
    }
    E.Tubo(P,R,Color,Lados);
}
static void Muesca(D& E,V Punto,V Semiejes,uint32 Rgb)
{
    E.Caja(Punto,Semiejes,Rgb);
    E.Caja(Punto+Arriba*(Semiejes.Z+.017),V(Semiejes.X*.985,Semiejes.Y*.99,.019),Borde);
}
static void Placa(D& E,V O,double X,double Z)
{
    E.Caja(O,V(X,.026,Z),Bronce);
    E.Caja(O+Frente*.028,V(X-.038,.015,Z-.038),Raiz);
    E.Caja(O+Frente*.045,V(X-.076,.013,Z-.064),Laton);
    for(int32 J:{-1,1})
    {
        E.Bola(O+V((X-.119)*J,.061,0.),V(.036,.024,.036),Bronce,FRotator::ZeroRotator,7);
    }
}
// El plano de madera tiene veteado de color por vértice, remates y tiradores.
static void Banco(D& E,bool Detalle)
{
    E.Caja({.18,-.51,-4.38},{10.86,4.07,.27},Raiz);
    E.Caja({.18,-.51,-4.19},{10.79,4.02,.113},Madera);
    E.Caja({.18,-.51,-4.61},{10.73,3.99,.101},0x83533A);
    E.Caja({.18,-.51,-5.19},{10.39,3.87,.54},0x47291F);
    E.Caja({.18,3.57,-4.42},{10.82,.025,.022},Bronce);
    const int32 Ancho=Detalle?35:16;
    auto& G=E.Piel[0];
    for(int32 Tabla=0;Tabla<7;++Tabla)
    {
        const int32 Inicio=G.V.Num();
        for(int32 Fila=0;Fila<=4;++Fila)
        {
            const double Y=-4.499+1.141*Tabla+1.131*Fila/4.;
            for(int32 J=0;J<=Ancho;++J)
            {
                const double X=-10.59+21.54*J/Ancho;
                const double Tono=.39+.09*S(1.32*X+Tabla*4.1)+.16*C(Y*9.14+.47*C(X*1.77))+Tabla*.035;
                G.Vertice({X,Y,-4.069},Arriba,Mezcla(0x472D27,0x9E6039,Tono));
                if(!J||!Fila)continue;
                const int32 H=Inicio+(Fila-1)*(Ancho+1)+J-1;
                G.Cara(H,H+1,H+Ancho+2);G.Cara(H,H+Ancho+2,H+Ancho+1);
            }
        }
    }
    for(double X:{-9.53,9.89})
    {
        for(double Y:{-3.43,2.81})
        {
            Torno(E,{X,Y,-9.1},Arriba,{{0.,.23},{1.63,.31},{2.25,.44},{2.44,.31},
                 {2.62,.36},{2.69,.46},{2.83,.41},{2.99,.55},{3.68,.49}},Madera,14);
        }
    }
    if(!Detalle)return;
    for(int32 J=-1;J<=1;++J)
    {
        const double X=.18+6.41*J;
        E.Caja({X,3.413,-5.18},{3.04,.065,.442},0x765039);
        E.Caja({X,3.48,-5.18},{2.88,.03,.36},0x5B3627);
        Placa(E,{X,3.515,-5.14},.69,.228);
        Curva(E,{X-.39,3.6,-5.18},{X-.32,3.94,-5.68},
                {X+.32,3.94,-5.68},{X+.39,3.6,-5.18},.045,Laton,12,6);
    }
}

// Dos recipientes de aspecto parecido. El color del vidrio se mantiene igual.
// Ninguno está conectado al tonómetro de la escena.
static void Frasco(D& E,V O,double R,double H,bool Dos)
{
    const V Z=Arriba;
    Disco(E,O+Z*.06,Z,R*1.14,.12,Raiz,18);
    Torno(E,O,Z,{{.12,.01},{.12,.90*R},{.18,R},{.25,R},{.67*H,R},{.71*H,.98*R},
          {.75*H,.88*R},{.79*H,.53*R},{.81*H,.43*R},{.90*H,.43*R},
          {.92*H,.51*R},{.96*H,.49*R}},Vidrio,26,0.,true);
    Torno(E,O,Z,{{.25,.9*R},{.66*H,.902*R},{.658*H,0.}},0x92BABB,22,0.,true);
    Aro(E,O+Z*(.657*H),Z,.93*R,.019,Luz,24);
    Aro(E,O+Z*.19,Z,.963*R,.039,Vidrio,24);
    Aro(E,O+Z*(.94*H),Z,.488*R,.032,Vidrio);
    Disco(E,O+Z*(.974*H),Z,.39*R,.22*H,0xAA8060,16,.036);
    E.Caja(O+V(0.,.971*R,.435*H),V(.593*R,.037,.13*H),Marfil);
    for(int32 J:{-1,1})
    {
        E.Caja(O+V(0.,1.032*R,(.435+.103*J)*H),V(.548*R,.008,.012),Bronce);
    }
    const V Marca=O+V(0.,1.034*R,.435*H);
    const int32 N=Dos?2:1;
    for(int32 J=0;J<N;++J)
    {
        const V X=Marca+Derecha*(Dos?.14*J-.07:0.);
        E.Caja(X,{.019,.013,.128},Raiz);
        for(int32 K:{-1,1})E.Caja(X+Arriba*(K*.132),{.054,.013,.011},Raiz);
    }
    for(double A:{.52,2.43})
    {
        const V Rad(C(A)*R,S(A)*R,0.);
        Vara(E,O+Rad+Z*(.54*H),O+Rad+Z*(.68*H),.012,Luz,5);
    }
}
static void Muestras(D& E)
{
    Muesca(E,{-7.92,.03,-4.006},{2.02,1.33,.059},Raiz);
    Frasco(E,{-8.86,.07,-3.918},.71,3.41,false);
    Frasco(E,{-7.02,.07,-3.918},.71,3.41,true);
    const V Origen(-7.8,-2.63,-3.95);
    for(int32 J=0;J<2;++J)
    {
        const V P=Origen+V(.18*J,0.,.32*J);
        const FRotator Giro(0.,-11.+18.*J,0.);
        const uint32 Cubierta=J?0x50665F:0x713C39;
        E.Caja(P,{1.66,.95,.043},Cubierta,Giro);
        E.Caja(P+Arriba*.138,{1.59,.92,.107},0xCDB99C,Giro);
        E.Caja(P+Arriba*.276,{1.66,.95,.043},Cubierta,Giro);
    }
}


// Ventrículo esquemático de anfibio. El área de cada corte es elíptica.
// El acortamiento y la reducción radial dan V/V0 = 1 - 0,12 · altura.
// Esta relación conserva el volumen del líquido del dibujo. La ilustración
// histórica carece de escala con la que deducir esos parámetros.
static V Superficie(double U,double Ang,double EscalaR,double EscalaZ,double Contraccion)
{
    const double Espiral=Ang+(.26+.42*Contraccion)*(1.-U);
    const double Radio=RadioV*FMath::Sqrt(FMath::Max(0.,4.*U*(1.-U)))*(.72+.42*U)*EscalaR;
    const double DX=.18*(1.-U)-.15*S(U*UE_DOUBLE_PI);
    const double Doble=.14*(1.-U)*Contraccion;
    const V Mayor(C(Doble),S(Doble),0.),Menor(-S(Doble),C(Doble),0.);
    return V(XCamara+DX,YPieza+.043*(1.-U),2.32-AltoV*EscalaZ*(1.-U))+
           Radio*(Mayor*C(Espiral)+Menor*(SeccionY*S(Espiral)));
}
static void Ventriculo(D& E,const FCiclo& K)
{
    const double Vrel=1.-Estrechamiento*K.Altura;
    const double R=FMath::Pow(Vrel,.31);
    const double Z=FMath::Pow(Vrel,.38);
    auto Punto=[&](double U,double A){return Superficie(U,A,R,Z,K.Altura);};
    constexpr int32 N=36,H=25;
    auto& G=E.Piel[0];
    const int32 Inicio=G.V.Num();
    for(int32 I=0;I<=H;++I)
    {
        const double U=.5*(1.-C(UE_DOUBLE_PI*I/H));
        for(int32 J=0;J<N;++J)
        {
            const double A=Tau*J/N;
            const V P=Punto(U,A);
            V Normal=Arriba;
            if(!I)Normal=-Arriba;
            else if(I<H)
            {
                const V T=(Punto(U,A+.008)-Punto(U,A-.008))/.016;
                const V Longitud=(Punto(U+.0001,A)-Punto(U-.0001,A))/.0002;
                Normal=(T^Longitud).GetSafeNormal();
            }
            const double L=FMath::Max(0.,Normal|V(-.38,.81,.41));
            const double Lomo=.5+.5*C(9.*A+4.*U+.78*C(3.*A-5.*U));
            const double LuzLocal=.12+.16*U+.24*L+.27*FMath::Pow(L,7.)+.09*Lomo;
            G.Vertice(P,Normal,Mezcla(0x821F33,0xEC6A58,LuzLocal));
            if(!I)continue;
            const int32 A0=Inicio+(I-1)*N+J,A1=Inicio+(I-1)*N+(J+1)%N;
            if(I>1)G.Cara(A0,A1,A1+N);
            if(I<H)G.Cara(A0,A1+N,A0+N);
        }
    }
    // El relieve tenue del tejido hace visible el movimiento de la pared.
    // Son marcas gráficas para seguir la superficie.
    for(int32 J=0;J<12;++J)
    {
        TArray<V> P;
        P.Reserve(15);
        for(int32 I=0;I<15;++I)
        {
            const double U=.047+.059*I+.04*C(3.1*J);
            const double A=Tau*J/12.-.11*C(U*7.+J);
            P.Add(Punto(U,A));
        }
        E.Tubo(P,(J%3==1)?.010:.006,(J&1)?0xB03241:0xDE6555,5);
    }
    const V Cuello(XCamara,YPieza,2.21);
    Torno(E,Cuello,Arriba,{{0.,.19},{.13,.224},{.18,.193},{.51,.162}},0xAF4850,18);
    Aro(E,Cuello+Arriba*.33,Arriba,.161,.018,Marfil,16);
}
static void Columna(D& E)
{
    const V Poste(-5.26,YPieza,0.);
    E.Caja({-4.19,.19,-3.964},{2.14,2.32,.104},Raiz);
    E.Caja({-4.19,.19,-3.813},{2.07,2.23,.049},Laton);
    E.Caja({-4.19,.19,-3.753},{1.94,2.14,.024},Obsidiana);
    for(double X:{-6.,-2.38})
    {
        for(double Y:{-1.81,2.16})Boton(E,{X,Y,-3.715},Arriba,.081);
    }
    Torno(E,Poste,Arriba,{{-3.73,.65},{-3.62,.65},{-3.58,.52},{-3.54,.50},
             {-3.46,.45},{-3.26,.29},{-3.19,.26},{-3.11,.28},{-3.05,.195},
             {3.50,.195},{3.61,.23},{3.65,.23},{3.74,.16},{3.80,0.}},Bronce,24);
    for(double Z:{-3.61,-3.26,-3.18,3.54})
    {
        Aro(E,Poste+Arriba*Z,Arriba,Z<-3.4?.60:Z<0.?.267:.20,.026,Borde,18);
    }
    Disco(E,Poste+Arriba*.02,Arriba,.39,.69,Laton,20,.025);
    for(double Z:{-.285,.324})Aro(E,Poste+Arriba*Z,Arriba,.37,.043,Borde,16);
    Boton(E,Poste+Frente*.44,Frente,.221);
    Vara(E,Poste+V(-.29,0.,0.),Poste+V(-.53,0.,0.),.083,Laton);
    Disco(E,Poste+V(-.58,0.,0.),Derecha,.24,.155,Bronce,22,.09);
    Muesca(E,{-4.35,YPieza,-.11},{.94,.295,.143},Bronce);
    // Estribo del eje de la palanca. Deja libre el centro para la biela.
    for(int32 J:{-1,1})
    {
        const V Pie=Fulcro+Frente*(.20*J);
        const V Techo=Pie+V(-.26,0.,1.88);
        const V Viga=Techo+V(.40,0.,0.);
        Vara(E,Pie,Techo,.059,Bronce);
        Vara(E,Pie,Viga,.063,Laton);
        Disco(E,Pie,Frente,.177,.108,Laton,16);
    }
}
static void Tonometro(D& E,const FCiclo& K)
{
    Columna(E);
    const V O(XCamara,YPieza,0.);
    // El recipiente exterior muestra el aceite que comunica la pared y
    // el émbolo. La alimentación del ventrículo queda diferenciada arriba.
    Torno(E,O,Arriba,{{-.21,.57},{-.18,1.38},{-.14,1.48},{-.04,1.58},
         {.11,1.58},{.14,1.45},{.14,1.31},{.09,1.25},{.09,.55},{-.21,.57}},Bronce,40);
    Aro(E,O+Arriba*.105,Arriba,1.485,.045,Borde,36);
    for(int32 J=0;J<8;++J)
    {
        const double A=Tau*(J+.5)/8.;
        Boton(E,O+V(1.376*C(A),1.376*S(A),.162),Arriba,.075);
    }
    Ventriculo(E,K);
    Torno(E,O,Arriba,{{.105,1.24},{.22,1.24},{.27,1.17},{2.38,1.17},
          {2.51,1.14},{2.64,1.06},{2.78,.94},{2.89,.72},{2.96,.58},
          {3.10,.56},{3.23,.56},{3.27,.62},{3.38,.62},{3.39,.54}},Vidrio,40,0.,true);
    Torno(E,O,Arriba,{{.16,1.122},{2.38,1.128},{2.55,1.064},
                {2.71,.936},{2.70,.214}},Aceite,30,0.,true);
    Aro(E,O+Arriba*.221,Arriba,1.22,.034,Vidrio,36);
    Aro(E,O+Arriba*2.703,Arriba,.941,.017,Palido,26);
    for(double A:{.43,2.73})
    {
        const V Punto=O+V(C(A),S(A),0.)*1.179;
        const double Z=A<1.?.49:1.03;
        Vara(E,Punto+Arriba*Z,Punto+Arriba*2.33,.013,Luz,6);
        Vara(E,Punto+Arriba*.34,Punto+Arriba*.43,.012,Vidrio,5);
    }
    // Se conserva la forma del tapón de la lámina XV de Roy.
    Torno(E,O,Arriba,{{2.68,.32},{2.76,.40},{3.24,.505},{3.48,.54},{3.49,0.}},
          0x895D3E,24,.024);
    Aro(E,O+Arriba*3.36,Arriba,.609,.033,Luz,24);
    Disco(E,O+Arriba*3.53,Arriba,.58,.137,Laton,24,.02);
    for(int32 J:{-1,1})
    {
        const V Boca=O+V(.211*J,0.,3.56);
        Disco(E,Boca+Arriba*.107,Arriba,.135,.22,Acero,14);
        Aro(E,Boca+Arriba*.217,Arriba,.121,.018,Borde,14);
        const V Codo=Boca+V(J*.82,-1.71,.782+.13*J);
        Curva(E,Boca+Arriba*.22,Boca+Arriba*1.23,Codo+Frente*.89,Codo,.074,Vidrio,19,8);
        const V Fin=Codo+V(.23*J,-.011,-.207);
        Curva(E,Codo,Codo-Frente*.10,Fin+Arriba*.229,Fin,.082,Acero,8,8);
        Aro(E,Fin,Arriba,.077,.03,Laton,12);
    }
    // Cilindro de guiado abierto en la cara inferior y émbolo móvil.
    Torno(E,O,Arriba,{{-.528,.53},{-.528,.626},{-.479,.632},{-.42,.69},
         {-.36,.69},{-.27,.79},{-.22,.94},{-.17,1.025}},Laton,28);
    Aro(E,O-Arriba*.455,Arriba,.637,.032,Borde,28);
    const V Pist=O+Arriba*(-.704+K.Subida);
    Torno(E,Pist,Arriba,{{-.113,.094},{-.055,.21},{.015,.36},{.057,RadioEmbolo},
          {.178,RadioEmbolo},{.18,0.}},Acero,26);
    Aro(E,Pist+Arriba*.064,Arriba,.507,.026,Plata,24);
    Disco(E,Pist-Arriba*.111,Arriba,.14,.139,Laton,18);
    Vara(E,Pist-Arriba*.134,K.Entrada,.038,Plata,10);
    Aro(E,K.Entrada+Arriba*.18,Arriba,.047,.017,Borde,14);
}


static void Palanca(D& E,const FCiclo& K)
{
    const V B=K.Brazo;
    const V N=B^Frente;
    const FRotator Orientacion=B.Rotation();
    auto Tramo=[&](double A,double Z,double Y,double Alto,double Ancho,uint32 Color){
        E.Caja(Fulcro+B*(.5*(A+Z))+Frente*Y,V((Z-A)*.5,Ancho,Alto),Color,Orientacion);
    };
    // La junta de la varilla se desliza en la ranura. Así el émbolo sigue
    // subiendo verticalmente aunque el brazo esté inclinado.
    Tramo(-.37,.34,0.,.093,.132,Laton);
    for(double Y:{-.103,.103})Tramo(.28,2.09,Y,.075,.043,Laton);
    Tramo(2.043,2.355,0.,.092,.146,Bronce);
    Disco(E,Fulcro,Frente,.094,.78,Acero,16);
    Boton(E,Fulcro+Frente*.393,Frente,.148);
    Disco(E,K.Entrada,Frente,.066,.45,Plata,14);
    Boton(E,K.Entrada+Frente*.208,Frente,.112);
    Disco(E,K.Entrada+Arriba*.128,Arriba,.078,.103,Laton,14);
    Torno(E,Fulcro,B,{{2.29,.121},{2.64,.107},{7.24,.065},
                    {8.34,.052},{Largo-.54,.039}},0xDAB380,12);
    for(double L:{2.35,2.49,2.62,8.82,8.94,9.06})
    {
        const double R=L<3.?.121:.061;
        Disco(E,Fulcro+B*L,B,R,.058,L<3.?Marfil:Bronce,12);
    }
    Vara(E,Fulcro+B*2.68+N*.087,Fulcro+B*7.47+N*.059,.012,Palido,5);
    // La plumilla flexible termina en el papel incluso al cambiar el ángulo.
    const V RaizPluma=Fulcro+B*(Largo-.58);
    const V Extremo=K.Pluma+Frente*.022;
    Curva(E,RaizPluma,RaizPluma+B*.23+Frente*.124,
          Extremo-B*.17+Frente*.102,Extremo,.025,Plata,12,8);
    E.Bola(Extremo,V(.045,.042,.044),Marfil,FRotator::ZeroRotator,10);
    if((K.Q>2.11&&K.Q<2.93)||(K.Q>7.46&&K.Q<8.24))
    {
        // Dos indicadores geométricos en el plano de la palanca.
        // No hay graduaciones de tiempo o fuerza en el instrumento.
        for(double L:{Corto,Largo})
        {
            const V Inicio=Fulcro+V(L+.33,.27,0.);
            const V Fin=Inicio+Arriba*(Carrera*L/Corto);
            const V Actual=Inicio+Arriba*(L*K.Perfil);
            Vara(E,Inicio,Fin,.011,Acero,6);
            for(V Punto:{Inicio,Fin})Vara(E,Punto-Derecha*.065,Punto+Derecha*.065,.010,Plata,5);
            Vara(E,Inicio,Actual,.019,Menta,6);
            E.Bola(Actual,{.045,.045,.045},Menta,FRotator::ZeroRotator,8);
        }
    }
}

// Un mismo desplazamiento a lo largo del papel mueve el tambor, cambia la
// altura del émbolo e imprime el punto nuevo justo bajo la punta de la pluma.
static void Escritura(D& E,const FCiclo& K)
{
    constexpr double Alcance=3.08/PasoAngular;
    const double Desde=K.Documento?FMath::Max(2006.,K.Marca-Alcance):K.Marca-Alcance;
    TArray<V> Ruta;
    Ruta.Reserve(245);
    auto Punto=[&](double X,double H){
        const double A=(X-K.Marca)*PasoAngular;
        const double R=RTambor+.016;
        Ruta.Emplace(TamborX+R*S(A),TamborY+R*C(A),ZTinta+Carrera*(Largo/Corto)*H);
    };
    double Anterior=Desde,AlturaAnterior=K.Nivel(Desde);
    Punto(Anterior,AlturaAnterior);
    auto Escribe=[&](double X,double H){
        if(X<=Anterior+1.e-6)return;
        const int32 Pasos=FMath::Max(1,FMath::CeilToInt((X-Anterior)/4.));
        for(int32 I=1;I<=Pasos;++I)
        {
            const double U=double(I)/Pasos;
            Punto(FMath::Lerp(Anterior,X,U),FMath::Lerp(AlturaAnterior,H,U));
        }
        Anterior=X;
        AlturaAnterior=H;
    };
    if(K.Documento)
    {
        for(const P2& Nudo:K.R.Tinta)
        {
            if(Nudo.X>=K.Marca)break;
            if(Nudo.X>Desde)Escribe(Nudo.X,Nudo.Y);
        }
    }
    else
    {
        constexpr double Periodo=FCiclo::PeriodoPapel;
        const int32 Primero=FMath::FloorToInt(Desde/Periodo);
        const int32 Ultimo=FMath::FloorToInt(K.Marca/Periodo);
        for(int32 J=Primero;J<=Ultimo;++J)
        {
            for(const P2& Nudo:K.R.Tinta)
            {
                if(Nudo.X<2358.)continue;
                if(Nudo.X>=2358.+Periodo)break;
                const double X=J*Periodo+Nudo.X-2358.;
                if(X>Desde&&X<K.Marca)Escribe(X,Nudo.Y);
            }
        }
    }
    Escribe(K.Marca,K.Altura);
    if(Ruta.Num()>1)E.Tubo(Ruta,.021,0xFFF0C6,6);
}
static void Tambor(D& E,const FCiclo& K)
{
    const V O(TamborX,TamborY,0.);
    const double Giro=-K.Marca*PasoAngular;
    const V CentroAbajo=O-Arriba*2.73,CentroArriba=O+Arriba*2.58;
    E.Caja(O-Arriba*3.964,{2.83,2.95,.104},Raiz);
    E.Caja(O-Arriba*3.789,{2.74,2.864,.071},Madera);
    E.Caja(O-Arriba*3.692,{2.64,2.78,.026},Bronce);
    for(double X:{-2.36,2.36})for(double Y:{-2.5,2.5})Boton(E,O+V(X,Y,-3.64),Arriba,.105);
    // Caja del mecanismo de arrastre. Las piezas decorativas no atribuyen
    // un mecanismo de relojería concreto al montaje original.
    Torno(E,O,Arriba,{{-3.66,2.36},{-3.50,2.37},{-3.431,2.26},
          {-3.06,2.26},{-3.01,2.33},{-2.931,2.33},{-2.91,.40}},Obsidiana,44);
    for(double Z:{-3.555,-3.47,-3.057,-2.952})
    {
        Aro(E,O+Arriba*Z,Arriba,Z<-3.2?2.366:2.321,.024,Laton,46);
    }
    for(int32 J=0;J<24;++J)
    {
        const double Phi=Tau*J/24.;
        const V Radio(S(Phi),C(Phi),0.);
        const V Lugar=O+Radio*2.26-Arriba*3.258;
        Disco(E,Lugar,Radio,.063,.083,(J%3==0)?Laton:Acero,10);
    }
    Disco(E,O-Arriba*2.845,Arriba,.431,.253,Bronce,20,.04);
    Disco(E,CentroAbajo,Arriba,2.354,.116,Acero,56);
    // El papel ahumado tiene relieve por bandas, con una unión longitudinal.
    Torno(E,O,Arriba,{{-2.68,RTambor},{-2.55,RTambor},{2.41,RTambor},
           {2.56,RTambor},{2.57,RTambor-.06}},0x364752,88);
    Aro(E,O-Arriba*2.626,Arriba,RTambor,.024,Borde,56);
    Aro(E,O+Arriba*2.514,Arriba,RTambor,.024,Borde,56);
    const V Costura=O+V(S(Giro+2.71),C(Giro+2.71),0.)*(RTambor+.004);
    Vara(E,Costura-Arriba*2.58,Costura+Arriba*2.48,.009,Acero,5);
    // Tapa con radios y tornillos que giran con el soporte del papel.
    Disco(E,CentroArriba-Arriba*.014,Arriba,2.295,.053,Negro,42);
    Aro(E,CentroArriba,Arriba,2.275,.092,Bronce,56);
    Aro(E,CentroArriba+Arriba*.068,Arriba,2.32,.027,Borde,46);
    Disco(E,CentroArriba+Arriba*.068,Arriba,.542,.187,Bronce,24,.028);
    for(int32 I=0;I<6;++I)
    {
        const double A=Giro+Tau*I/6.;
        const V Radial(S(A),C(A),0.);
        const V Inicio=CentroArriba+Radial*.41+Arriba*.063;
        const V Fin=CentroArriba+Radial*2.23+Arriba*.039;
        Vara(E,Inicio,Fin,.069,Laton,10);
        Boton(E,Fin+Arriba*.069,Arriba,.078);
    }
    Torno(E,CentroArriba,Arriba,{{.13,.32},{.21,.28},{.24,.18},
          {.45,.15},{.51,.205},{.556,.155},{.58,0.}},Laton,20);
    Aro(E,CentroArriba+Arriba*.396,Arriba,.216,.043,Bronce,20);
    Escritura(E,K);
    Palanca(E,K);
}


// Los colores representan dos series de simulación humana conservadas en
// Body Design. El desplazamiento de la célula y los puntos son esquemáticos.
struct FTrazaHumana
{
    const FAstraAtlas& A;
    const FCiclo& K;
    const int32 Canal;
    const int32 Actual,Siguiente;
    const double U,Potencial,Iones,Fuerza;
    static constexpr int32 Salto=44;
    static constexpr double TopeCa=1.0797,TopeFuerza=.5751;
    FTrazaHumana(const FAstraAtlas& Atlas,const FCiclo& Ciclo)
        :A(Atlas),K(Ciclo),Canal(K.Bajo?1:0),
        Actual(FMath::Min(FMath::FloorToInt(K.RelojHumano*NHumano),NHumano-1)),
        Siguiente((Actual+1)%NHumano),
        U(K.RelojHumano*NHumano-Actual),
        Potencial(Lee(0)),Iones(Lee(1)),Fuerza(Lee(2))
    {}
    double Valor(int32 Fila,int32 M,int32 J)const
    {
        if(Fila==0)return K.R.Potencial[M][J];
        if(Fila==1)return K.R.Iones[M][J];
        return M?A.DebilRana[J]:A.FuerzaRana[J];
    }
    double Lee(int32 Fila)const
    {
        return FMath::Lerp(Valor(Fila,Canal,Actual),Valor(Fila,Canal,Siguiente),U);
    }
    static double Escala(int32 Fila,double Muestra)
    {
        if(Fila==0)return (Muestra+90.)/120.;
        return Fila==1?Muestra/TopeCa:Muestra/TopeFuerza;
    }
    double Nivel(int32 Fila)const
    {
        return Escala(Fila,Fila==0?Potencial:Fila==1?Iones:Fuerza);
    }
    double Barrido()const
    {
        return Fase(K.RelojHumano+double(Salto)/NHumano);
    }
};

const V Celda(16.20+PasoModerno,.57,.42);
constexpr double IzqGraf=20.57+PasoModerno,DerGraf=29.22+PasoModerno,AlturaGraf=1.465;
static double InicioFila(int32 J){return 1.455-2.08*J;}
static uint32 ColorFila(int32 J){return !J?Azul:J==1?Calcio:Rojo;}
static void Pantalla(D& E,const FTrazaHumana& H)
{
    // Al pasar a la célula, las curvas se apartan juntas por el extremo
    // derecho. Se conserva el mismo eje horizontal para las tres señales.
    const double Separacion=H.K.Q<8.?6.5*Suave(H.K.Q,5.89,6.14):0.;
    const double Inicial=IzqGraf+Separacion;
    const double LargoGraf=DerGraf-IzqGraf;
    const double CentroGraf=.5*(IzqGraf+DerGraf)+Separacion;
    const V Centro(CentroGraf,.24,.06);
    E.Caja(Centro,{4.815,.084,3.26},Obsidiana);
    E.Caja(Centro+Frente*.079,{4.746,.024,3.186},0x0D202D);
    E.Caja(Centro+V(-4.677,.113,0.),{.018,.012,3.12},Acero);
    E.Caja(Centro+V(4.677,.113,0.),{.018,.012,3.12},Acero);
    const double Cursor=Inicial+LargoGraf*H.Barrido();
    for(int32 Fila=0;Fila<3;++Fila)
    {
        const double Z0=InicioFila(Fila);
        const uint32 Color=ColorFila(Fila);
        E.Caja({CentroGraf,.384,Z0+AlturaGraf*.5},{4.56,.021,.981},0x132B3B);
        E.Caja({Inicial-.187,.412,Z0+AlturaGraf*.5},{.027,.023,.883},Color);
        for(int32 J=0;J<11;++J)
        {
            const double X=Inicial+LargoGraf*(.10*J);
            E.Caja({X,.422,Z0+AlturaGraf*.5},{.006,.009,.827},(J%5==0)?0x365569:0x243E51);
        }
        for(int32 J=0;J<5;++J)
        {
            const double Z=Z0+AlturaGraf*(.25*J);
            E.Caja({CentroGraf,.422,Z},{LargoGraf*.5,.009,.006},!J?0x4F6979:0x274558);
        }
        for(int32 J=0;J<2;++J)
        {
            const int32 Canal=J?H.Canal:1-H.Canal;
            TArray<V> Puntos;
            Puntos.Reserve(NHumano+1);
            for(int32 M=0;M<=NHumano;++M)
            {
                const int32 Idx=(M+NHumano-FTrazaHumana::Salto)%NHumano;
                const double X=Inicial+LargoGraf*M/NHumano;
                const double Z=Z0+AlturaGraf*H.Escala(Fila,H.Valor(Fila,Canal,Idx));
                Puntos.Emplace(X,.48+.109*J,Z);
            }
            E.Tubo(Puntos,J?.029:.019,J?Color:0x698397,5);
        }
        // El cursor se interpola entre las mismas muestras que usa la curva.
        const double ZCursor=Z0+AlturaGraf*H.Nivel(Fila);
        E.Caja({Cursor,.633,Z0+AlturaGraf*.5},{.007,.01,.834},Plata);
        E.Bola({Cursor,.661,ZCursor},{.089,.047,.089},Color,FRotator::ZeroRotator,10);
        E.Bola({Cursor,.704,ZCursor},{.038,.019,.038},0xFFFFED,FRotator::ZeroRotator,8);
    }
}
static void Miocito(D& E,const FTrazaHumana& H)
{
    constexpr double Longitud=3.43;
    const double F=H.Nivel(2);
    const double Ca=H.Nivel(1);
    const double VRel=H.Nivel(0);
    const double Escala=1.-.128*F;
    const double L=Longitud*Escala,R=1.137/FMath::Sqrt(Escala);
    const uint32 TonoMembrana=VRel>.39?Azul:0x5B9BAF;
    // Vista parcial de la membrana. El corte conserva el contorno posterior,
    // dejando las miofibrillas a la vista por el lado de la cámara.
    auto& G=E.Piel[1];
    const int32 Inicio=G.V.Num();
    constexpr int32 N=20,Filas=18;
    for(int32 I=0;I<=Filas;++I)
    {
        const double U=2.*I/Filas-1.;
        const double Forma=1.-.16*FMath::Pow(U,8.);
        for(int32 J=0;J<=N;++J)
        {
            const double A=1.11+(Tau-2.22)*J/N;
            const V Radial(0.,C(A),S(A));
            const V P=Celda+Derecha*(U*L+.075*U*C(3.*A))+Radial*(R*Forma);
            G.Vertice(P,Radial,Mezcla(0x548EA8,0xB8EEFF,.19+.81*VRel));
            if(I&&J)
            {
                const int32 B=Inicio+(I-1)*(N+1)+J-1;
                G.Cara(B,B+1,B+N+2);G.Cara(B,B+N+2,B+N+1);
            }
        }
    }
    for(int32 J:{-1,1})
    {
        const V P=Celda+Derecha*(L*J);
        Disco(E,P,Derecha,R*.848,.088,0x884551,22,.059);
        Aro(E,P,Derecha,R*.855,.042,TonoMembrana,28);
        for(double A:{-1.11,1.11})
        {
            if(J==1)continue;
            const V Radial(0.,C(A),S(A));
            TArray<V> BordeCorte;
            for(int32 I=0;I<=Filas;++I)
            {
                const double U=2.*I/Filas-1.;
                BordeCorte.Add(Celda+Derecha*(U*L+.075*U*C(3.*A))+Radial*(R*(1.-.16*FMath::Pow(U,8.))));
            }
            E.Tubo(BordeCorte,.025+.013*VRel,TonoMembrana,6);
        }
    }
    // Núcleo central, haces, estrías y segmentos que mantienen la longitud
    // de los filamentos y acercan sus discos cuando se acorta el dibujo.
    E.Bola(Celda+V(-.12,.128,.056),V(.905,.42,.33),0x846699,
           FRotator(-3.,2.,5.),20);
    E.Bola(Celda+V(-.22,.497,.089),V(.18,.077,.123),0xC298BD,FRotator::ZeroRotator,12);
    constexpr int32 Bandas=8;
    const double Paso=2.*L/Bandas;
    for(int32 Fila=0;Fila<8;++Fila)
    {
        const double Ang=Tau*Fila/8.+.39;
        const V Radial(0.,C(Ang),S(Ang));
        const V Base=Celda+Radial*(R*.623);
        if(Fila==0||Fila==7)continue;
        Vara(E,Base-Derecha*L,Base+Derecha*L,.158,Fila&1?0xB14C59:0xD7706A,9);
        for(int32 J=0;J<=Bandas;++J)
        {
            const V Z=Base+Derecha*(-L+Paso*J);
            Vara(E,Z-Derecha*.023,Z+Derecha*.023,.164,0xF4AD8C,7);
            if(J<Bandas)
            {
                const V Medio=Z+Derecha*(Paso*.5);
                Vara(E,Medio-Derecha*.134,Medio+Derecha*.134,.163,0x883847,8);
            }
        }
    }
    for(int32 Fila:{-1,1})
    {
        const V Base=Celda+V(0.,R*.704,Fila*.268);
        for(int32 J=0;J<=Bandas;++J)
        {
            const V Z=Base+Derecha*(-L+Paso*J);
            E.Caja(Z,{.023,.091,.155},0xF1A081);
            if(J==Bandas)break;
            const V Medio=Z+Derecha*(Paso*.5);
            Vara(E,Medio-Derecha*.274,Medio+Derecha*.274,.047,0xF48174,8);
            for(double Sgn:{-1.,1.})
            {
                const V Extremo=Medio+Derecha*(Paso*.5*Sgn);
                for(double Lado:{-1.,1.})
                {
                    const V Fino=Extremo+Arriba*(Lado*.104);
                    Vara(E,Fino,Fino-Derecha*(Sgn*.295),.022,0x9BE2D6,6);
                    const V Cabeza=Medio+Derecha*(.219*Sgn)+Arriba*(Lado*.027);
                    Vara(E,Cabeza,Cabeza+V(Sgn*.054*(1.-1.43*F),0.,Lado*(.024+.047*Ca)),
                          .016,F>.14?Calcio:0xEE9B89,6);
                }
            }
        }
    }
    // El brillo representa el calcio citosólico de la serie. La cantidad de
    // símbolos y su posición no equivalen a un recuento molecular.
    for(int32 J=0;J<35;++J)
    {
        const double U=Fase(.61803399*J+.029*S(H.K.T*2.5+J));
        const double Z=(J%3-1)*.473+.047*S(H.K.T*2.2+J);
        const double Y=R*(.739+.145*Fase(.4142*J));
        const double Brillo=FMath::Clamp(Ca*2.61-J*.036,0.,1.);
        const double Radio=.012+.046*Brillo;
        if(Brillo<.015)continue;
        E.Bola(Celda+V((2.*U-1.)*L*.94,Y,Z),V(Radio),Calcio,FRotator::ZeroRotator,7);
    }
}


static void ExplicarModelo(D& E,const FTrazaHumana& H)
{
    const double Q=H.K.Q;
    E.Dato(TEXT("Body Design   /   Simulación"),TEXT("Célula cardíaca humana"),Azul);
    E.Dato(TEXT("Calcio del medio"),H.K.Bajo?TEXT("Muy bajo"):TEXT("Referencia"),Calcio);
    if(Q>5.901&&Q<6.94)
    {
        E.Dato(TEXT("Un ciclo del modelo"),TEXT("A cámara lenta"),Menta);
        if(Q<6.79&&Q>6.03)
        {
            E.Rotulo(Celda+V(-1.5,.55,.93),TEXT("Membrana celular"),-1,4.91,Azul);
            E.Rotulo(Celda+V(.27,.88,.485),TEXT("Calcio en la célula"),1,4.43,Calcio);
            E.Rotulo(Celda+V(.96,.84,-.30),TEXT("Proteínas contráctiles"),1,-3.21,Rojo);
            E.Rotulo(Celda+V(-1.69,.44,-.72),TEXT("Miofibrillas"),-1,-3.79,Menta);
        }
        return;
    }
    E.Dato(TEXT("Curva gris de comparación"),
           H.K.Bajo?TEXT("Calcio de referencia"):TEXT("Calcio muy bajo"),Plata);
    if(Q<4.195)return;
    E.Rotulo(Celda+V(-.78,.67,.65),TEXT("Miocito humano"),-1,5.20,Plata);
    for(int32 Fila=0;Fila<3;++Fila)
    {
        const FString Nombre=!Fila?TEXT("Voltaje de membrana"):
                            Fila==1?TEXT("Calcio en la célula"):TEXT("Fuerza relativa");
        E.Rotulo({DerGraf,.62,InicioFila(Fila)+.67},Nombre,1,5.16-4.88*Fila,ColorFila(Fila));
    }
}
static void ExplicarHistoria(D& E,const FCiclo& K,bool FaltaArchivo)
{
    const double Q=K.Q;
    const V Corazon(XCamara-.07,YPieza+.55,1.46);
    const V Piston(XCamara,YPieza+.36,-.73+K.Subida);
    const V Campana(XCamara+.94,YPieza+.55,1.72);
    if(FaltaArchivo)
    {
        E.Dato(TEXT("Fuente   /   Ringer, 1883"),TEXT("Lámina no disponible"),Rojo);
        E.Dato(TEXT("Vista de respaldo"),TEXT("Tonómetro ilustrado"),Laton);
        return;
    }
    if(Q>=6.69)
    {
        E.Dato(TEXT("Tonómetro de Roy   /   1879"),TEXT("Reconstrucción"),Laton);
        E.Dato(TEXT("Perfil de la figura 3B"),TEXT("Altura relativa"),Menta);
        E.Dato(TEXT("Reloj del dibujo"),TEXT("Tiempo ilustrativo"),Plata);
        if(Q<7.141)return;
        if(Q<7.55)
        {
            E.Rotulo(Corazon,TEXT("Ventrículo de rana"),-1,4.83,Rubor);
            E.Rotulo(Campana,TEXT("Aceite de la cámara"),1,4.07,Palido);
            E.Rotulo(Piston,TEXT("Émbolo móvil"),-1,-2.41,Menta);
            if(Q<7.31)E.Rotulo(K.Pluma,TEXT("Registro mecánico"),1,-3.76,Plata);
        }
        else if(Q<8.113)
        {
            E.Rotulo(Piston,TEXT("Émbolo móvil"),1,3.64,Menta);
            E.Rotulo(K.Entrada,TEXT("Varilla de transmisión"),1,-3.65,Plata);
            E.Rotulo(Fulcro,TEXT("Eje de la palanca"),-1,-2.74,Laton);
        }
        else
        {
            E.Rotulo(K.Pluma,TEXT("Pluma"),1,-2.57,Palido);
            E.Rotulo({TamborX-.80,TamborY+2.16,-1.09},TEXT("Trazo mecánico"),-1,3.33,Menta);
            E.Rotulo({TamborX+.41,TamborY+2.26,.16},TEXT("Papel ahumado"),1,5.47,Plata);
        }
        return;
    }
    E.Dato(TEXT("S. Ringer   /   1883"),TEXT("Reconstrucción"),Laton);
    if(Q<.864)
    {
        E.Dato(TEXT("Corazón de rana"),TEXT("Contracción"),Rubor);
        E.Dato(TEXT("Tonómetro de Roy"),TEXT("Cambio de volumen"),Menta);
        E.Rotulo(Corazon,TEXT("Ventrículo de rana"),-1,4.96,Rubor);
        E.Rotulo(Fulcro+K.Brazo*4.9,TEXT("Palanca"),-1,-3.85,Laton);
        E.Rotulo({TamborX+.67,TamborY+2.17,.84},TEXT("Tambor de registro"),1,4.49,Plata);
    }
    else if(Q<2.071)
    {
        E.Dato(TEXT("Cambio relativo"),TEXT("Volumen ventricular"),Rubor);
        E.Dato(TEXT("Un latido ilustrado"),TEXT("Onda en repetición"),Plata);
        E.Rotulo(Corazon,TEXT("Pared ventricular"),-1,2.48,Rubor);
        E.Rotulo(Campana,TEXT("Aceite de transmisión"),1,1.87,Palido);
        E.Rotulo({XCamara+.211,YPieza,3.72},TEXT("Conducto del medio"),-1,5.94,Azul);
        if(Q>1.74)E.Rotulo(Piston,TEXT("Émbolo"),1,-3.63,Plata);
    }
    else if(Q<3.147)
    {
        E.Dato(TEXT("Palanca   /   En este dibujo"),TEXT("Ampliación de 6,8 veces"),Menta);
        E.Dato(TEXT("Perfil de una cresta"),TEXT("Repetición ilustrativa"),Plata);
        if(Q<2.56)
        {
            E.Rotulo(Piston,TEXT("Émbolo"),1,4.12,Plata);
            E.Rotulo(K.Entrada,TEXT("Desplazamiento inicial"),1,-3.36,Menta);
            E.Rotulo(Fulcro,TEXT("Punto de apoyo"),-1,-1.21,Laton);
        }
        else
        {
            E.Rotulo(K.Pluma,TEXT("Punta de la pluma"),1,-2.33,Palido);
            E.Rotulo({TamborX-.64,TamborY+2.20,-1.14},TEXT("Ondas sobre el papel"),1,4.21,Menta);
            E.Rotulo(Fulcro+K.Brazo*7.08,TEXT("Brazo largo"),-1,-2.94,Laton);
        }
    }
    else
    {
        E.Dato(TEXT("Una pista en el agua"),TEXT("Sales disueltas"),Azul);
        E.Dato(TEXT("Una de esas sales aportaba"),TEXT("Calcio"),Calcio);
        if(Q<3.828)
        {
            E.Rotulo({-8.86,.734,-2.41},TEXT("Agua de red de Londres"),-1,3.82,Azul);
            E.Rotulo({-7.02,.734,-2.41},TEXT("Agua destilada"),1,3.82,Azul);
        }
    }
}
} // namespace AstraRanaHistorica

bool AstraRinger(FAstraAtlas& A)
{
    using namespace AstraRanaHistorica;
    if(A.E.Id!=TEXT("p_rana"))return false;
    const bool Archivo=A.E.Frase==9||A.E.Frase==10;
    if(Archivo)
    {
        A.CargarImagen(TEXT("ringer1883"));
        if(A.Foto.IsValid())return true;
    }
    else if(A.IdFoto==TEXT("ringer1883"))A.CargarImagen(TEXT(""));
    D& E=A.E;
    const FRegistro& Datos=Registro();
    if(!Datos.Listo||A.FuerzaRana.Num()!=NHumano||A.DebilRana.Num()!=NHumano)return false;
    const FCiclo K(A,Datos);
    const FPlano Plano=Camara(Archivo?8.58:K.Q);
    E.Camara(Plano.Centro,Plano.Dist,Plano.Giro,Plano.Alt);
    const int32 CapaAnterior=E.Capa;
    E.Capa=0;
    // Durante los dos desplazamientos laterales coexisten el aparato y la
    // pantalla en el mismo espacio de la escena. Ambos responden al reloj.
    const bool Moderna=K.Q>=4.032&&K.Q<6.912;
    const bool PrimerPlano=Moderna||K.Q>=11.;
    if(Plano.Centro.X<27.93||(!PrimerPlano && !Archivo))
    {
        Banco(E,Plano.Dist>32.);
        Muestras(E);
        Tonometro(E,K);
        Tambor(E,K);
    }
    if(((K.Q>=3.70&&K.Q<7.20)||PrimerPlano)&&!Archivo)
    {
        const FTrazaHumana H(A,K);
        Pantalla(E,H);
        Miocito(E,H);
        if(PrimerPlano)ExplicarModelo(E,H);
    }
    if(!PrimerPlano)ExplicarHistoria(E,K,Archivo);
    E.Capa=CapaAnterior;
    return true;
}


namespace AstraRanaHistorica
{
struct FRectangulo
{
    double X,Y,An,Al;
};
static void Marco(FAstraPintor& P,const FRectangulo& R,uint32 Color,double Grosor)
{
    P.Caja(R.X,R.Y,R.An,Grosor,Color);
    P.Caja(R.X,R.Y+R.Al-Grosor,R.An,Grosor,Color);
    P.Caja(R.X,R.Y,Grosor,R.Al,Color);
    P.Caja(R.X+R.An-Grosor,R.Y,Grosor,R.Al,Color);
}
static double Seguimiento(double F)
{
    // La cámara sigue la lectura de la frase. La separación de las crestas
    // se conserva en píxeles de la copia, sin asignarle una duración biológica.
    if(F<.43)return FMath::Lerp(2149.,2240.,Suave(F,.015,.43));
    if(F<.68)return FMath::Lerp(2240.,2421.,Suave(F,.43,.68));
    return FMath::Lerp(2421.,2528.,Suave(F,.70,.955));
}
static void Medicion(FAstraPintor& P,const FRectangulo& R,double Xactual,bool Avanza)
{
    const FRegistro& Datos=Registro();
    if(!Datos.Listo)return;
    const auto Apx=[&](double X){return R.X+R.An*(X-1995.)/600.;};
    const double Piso=R.Y+R.Al-38.,Tope=R.Y+42.;
    const auto Altura=[&](double Y){return (429.-Y)*(Piso-Tope)/116.;};
    int32 Elegida=0;
    for(int32 J=1;J<NCrestas;++J)
    {
        if(FMath::Abs(Xactual-Datos.Cresta[J].X)<
           FMath::Abs(Xactual-Datos.Cresta[Elegida].X))Elegida=J;
    }
    P.Txt(R.X,R.Y,TEXT("ALTURA DE LAS 18 CRESTAS"),11.,Menta,true,R.An*.48);
    const FString Valor=FString::Printf(TEXT("Cresta %d   /   unos %d píxeles"),
                Elegida+1,int32(FMath::RoundToInt(429.-Datos.Cresta[Elegida].Y)));
    P.Txt(R.X+R.An*.46,R.Y,Valor,12.,Calcio,true,R.An*.54,2);
    for(int32 J=0;J<3;++J)
    {
        const double Y=Piso-(Piso-Tope)*.5*J;
        P.Caja(R.X,Y,R.An,1.,J?0x294758:0x527485);
        P.Txt(R.X+R.An-49.,Y-17.,FString::FromInt(58*J),10.,P.Gris,false,45.,2);
    }
    for(int32 J=0;J<NCrestas;++J)
    {
        const P2 Nudo=Datos.Cresta[J];
        const double X=Apx(Nudo.X),Al=Altura(Nudo.Y);
        const bool Foco=J==Elegida;
        const uint32 Color=Foco?Calcio:Avanza&&J>Elegida?0x527484:Menta;
        const double Mitad=FMath::Clamp(.0056*R.An,2.5,6.);
        P.Caja(X-Mitad,Piso-Al,2.*Mitad,Al,Color);
        if(Foco)P.Caja(X-Mitad*1.6,Piso-Al-2.,3.2*Mitad,2.,Palido);
        if(J==0||J==6||J==11||J==16||J==17)
            P.Txt(X-16.,Piso+4.,FString::FromInt(J+1),10.,Foco?Calcio:P.Gris,true,32.,1);
    }
    P.Txt(R.X+R.An*.18,Piso+19.,TEXT("Distancia sobre la lámina digital   /   escala temporal desconocida"),
          10.,P.Gris,false,R.An*.82,2);
}
} // namespace AstraRanaHistorica

void AstraLaminaRinger(FAstraPintor& P,double Iz,double T,double An,double B)
{
    using namespace AstraRanaHistorica;
    auto& A=P.A;
    if(!A.Foto.IsValid()||A.IdFoto!=TEXT("ringer1883"))return;
    constexpr double PapelX=2642.,PapelY=1558.,Ratio=PapelX/PapelY;
    constexpr double X0=1995.,Y0=295.,Dx=600.,Dy=154.;
    const double Y=T+(A.VistaLimpia?112.:56.);
    const double X=Iz+26.,W=An-52.,Fondo=B-42.,H=Fondo-Y;
    const bool Lectura=A.E.Frase==10;
    const double Fraccion=A.E.Fase;
    P.Caja(Iz,T,An,B-T,0x080F18);
    const FString Pie=TEXT("S. Ringer   /   J. Physiol. 4, lámina I, figura 3B, 1883   ·   Litografía de F. Huth   ·   Internet Archive   ·   Dominio público");
    P.Txt(X,B-30.,Pie,10.,P.Gris,false,W,1);
    // El zoom y el desplazamiento manual abren la fuente a tamaño completo.
    // Los indicadores sólo se dibujan en los dos encuadres conocidos.
    const bool Libre=!A.VistaLimpia&&(FMath::Abs(A.Zoom-1.)>.01||A.MoverFoto.SizeSquared()>1.);
    if(!A.VerCapas||Libre||H<460.||W<970.||!Registro().Listo||
       A.Foto->GetSizeX()!=2642||A.Foto->GetSizeY()!=1558)
    {
        P.Imagen(A.PincelFoto,X,Y,W,H,Ratio,A.Zoom,A.MoverFoto);
        return;
    }
    const double Izq=FMath::Min(W*.301,H*.762),Espacio=25.;
    const double DerechaX=X+Izq+Espacio,Disponible=W-Izq-Espacio;
    const double Escala=FMath::Min(Disponible/Dx,H*.476/Dy);
    const double AnDetalle=Dx*Escala,AlDetalle=Dy*Escala;
    const double Origen=DerechaX+(Disponible-AnDetalle)*.5;
    const double Arranque=Y+37.;
    const double LecturaY=Arranque+AlDetalle+40.;
    P.Txt(X,Y,TEXT("LÁMINA I   /   1883"),14.,P.Blanco,true,Izq);
    P.Txt(Origen,Y,TEXT("FIGURA 3B   /   VENTRÍCULO DE RANA"),14.,P.Blanco,true,AnDetalle*.72);
    P.Txt(Origen+AnDetalle*.71,Y+2.,TEXT("De izquierda a derecha"),11.,Menta,true,AnDetalle*.29,2);
    // Lámina completa y encuadre marcado en las mismas coordenadas del JPEG.
    const double Ganancia=FMath::Min(Izq/PapelX,AlDetalle/PapelY);
    const double W1=PapelX*Ganancia,H1=PapelY*Ganancia;
    const double X1=X+(Izq-W1)*.5,Y1=Arranque+(AlDetalle-H1)*.5;
    P.Imagen(A.PincelFoto,X1,Y1,W1,H1,Ratio);
    const FRectangulo Recuadro{X1+X0*Ganancia-2.,Y1+Y0*Ganancia-2.,Dx*Ganancia+4.,Dy*Ganancia+4.};
    Marco(P,Recuadro,0x1E3138,4.);
    Marco(P,Recuadro,Calcio,2.);
    // El mismo pincel usa un recorte no destructivo, sin redibujar la tinta.
    const double Zoom=PapelX*Escala/FMath::Min(AnDetalle,AlDetalle*Ratio);
    const P2 Pan((PapelX*.5-X0-Dx*.5)*Escala,(PapelY*.5-Y0-Dy*.5)*Escala);
    P.Imagen(A.PincelFoto,Origen,Arranque,AnDetalle,AlDetalle,Ratio,Zoom,Pan);
    auto U=[&](double Coord){return Origen+(Coord-X0)*Escala;};
    auto VY=[&](double Coord){return Arranque+(Coord-Y0)*Escala;};
    const double Xactual=Lectura?Seguimiento(Fraccion):2149.;
    const double Puntero=U(Xactual),Riel=Arranque+AlDetalle+15.;
    // El corchete rodea sólo la flecha impresa, nunca la curva. El marcador
    // de lectura y las alturas digitalizadas quedan fuera del facsímil.
    if(!Lectura||Fraccion<.12)
    {
        for(int32 Lado:{-1,1})
        {
            const double M=U(2149.+13.*Lado);
            const double N=M-5.*Lado;
            P.Linea2(M,VY(384.),M,VY(407.),0x77450F,2.);
            P.Linea2(M,VY(384.),N,VY(384.),0x77450F,2.);
            P.Linea2(M,VY(407.),N,VY(407.),0x77450F,2.);
        }
    }
    P.Linea2(U(2006.),Riel,U(2588.),Riel,P.Linea,2.);
    P.Linea2(U(2006.),Riel,Puntero,Riel,Calcio,2.);
    P.Linea2(Puntero-5.,Riel-5.,Puntero,Riel-11.,Calcio,2.);
    P.Linea2(Puntero+5.,Riel-5.,Puntero,Riel-11.,Calcio,2.);
    P.Caja(Puntero-2.,Riel-5.,4.,11.,Calcio);
    P.Caja(X,LecturaY-10.,Izq,Fondo-LecturaY+10.,0x0F2130);
    const bool Final=Lectura&&Fraccion>.684;
    const bool Crece=Lectura&&Fraccion>.426;
    const FString Titular=!Lectura?TEXT("La flecha de Ringer"):
                         Final?TEXT("La última pausa"):Crece?TEXT("Crestas más altas"):TEXT("Las primeras ondas");
    const FString Texto=!Lectura?
        TEXT("La flecha marca un cambio en el aporte de calcio. La onda junto a la flecha aún es pequeña."):
        Final?TEXT("El espacio entre las dos últimas crestas es mayor. La lámina conserva la separación, pero falta una escala de segundos."):
        Crece?TEXT("Desde la cresta doce se aprecia el aumento. La altura de la tinta indica cuánto se movió la pluma."):
              TEXT("Varias ondas siguen siendo bajas después de la flecha. La altura de las crestas tarda en crecer.");
    P.Txt(X+17.,LecturaY+4.,Titular,14.,Calcio,true,Izq-34.);
    const double Tras=P.Parrafo(X+17.,LecturaY+39.,Izq-34.,Texto,12.,P.Blanco,5);
    if(Tras+72.<Fondo)
    {
        P.Parrafo(X+17.,Tras+10.,Izq-34.,TEXT("Los píxeles miden el trazo. La fuerza absoluta queda sin determinar."),
                  11.,P.Gris,3);
    }
    Medicion(P,{Origen,LecturaY,AnDetalle,Fondo-LecturaY},Xactual,Lectura);
}

