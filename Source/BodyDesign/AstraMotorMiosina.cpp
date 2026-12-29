// Músculo estriado. Rigor 8EFI/8EFD, MgADP 8EFH/8EFE, preparación 37PY.
// El acercamiento al MgATP usa el sitio homólogo de 1FMW. Unidades en nm.
// Los estados resueltos son instantáneas. La cámara, las uniones entre ellas,
// los filamentos vecinos y la carga son ilustrativos. Ver Metodo_miosina.md.
#include "AstraDibujo.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace AstraSarcoMotor
{
using V=FVector;
using Esc=FAstraDibujo;
constexpr double Tau=6.283185307179586, Unidad=4.;
constexpr int32 SitioN=119,LazosN=115;
constexpr uint32 Marfil=0xF2E7CD,Oro=0xFFD361,Actina=0xF39B5F,Contacto=0xFFF49C,
    Agua=0x67DECF,Azul=0x64B6DF,Lila=0xC694E7,Rojo=0xFC876B,Pi=0xD4F15E,
    Nacar=0xEAFBFE,Verde=0x71DFB6,Gris=0xAAC5DA;
constexpr uint32 MotorRGB[6]={0x3198B0,0x49CCBC,0x2D8FDA,0xF38250,0xFFD356,0xB994D7};
static double Sat(double X){return FMath::Clamp(X,0.,1.);}
static double S(double X,double A,double B)
{
    const double T=Sat((X-A)/(B-A));
    return T*T*(3.-2.*T);
}
static double Ventana(double T,double A,double B,double C,double D){return S(T,A,B)*(1.-S(T,C,D));}
static double Frac(double X){return X-FMath::FloorToDouble(X);}
static double Sen(double X){return FMath::Sin(X);}
static double Cos(double X){return FMath::Cos(X);}
static double L(double A,double B,double K){return A+(B-A)*K;}
static V Entre(const V& A,const V& B,double K){return A+(B-A)*K;}
static V Arco(const V& A,const V& B,double K,const V& Curva){return Entre(A,B,K)+Curva*(4.*K*(1.-K));}
static FColor Color(uint32 RGB){return AstraColor(RGB).ToFColor(false);}
static FColor Mezcla(const FColor& A,const FColor& B,double K)
{
    const double T=Sat(K);
    return FColor(uint8(L(A.R,B.R,T)+.5),uint8(L(A.G,B.G,T)+.5),uint8(L(A.B,B.B,T)+.5));
}
static void Esfera(Esc& E,V O,double R,uint32 RGB,int32 N=8)
{
    if(R>.001)E.Bola(O*Unidad,V(R,R,R)*Unidad,RGB,FRotator::ZeroRotator,N);
}
static void Varilla(Esc& E,V A,V B,double R,uint32 RGB,int32 N=7)
{
    if(R>.001 && (A-B).SizeSquared()>.000001)E.Tubo({A*Unidad,B*Unidad},R*Unidad,RGB,N);
}
static void Flecha(Esc& E,V A,V B,double R,uint32 RGB)
{
    if(R<.003 || (B-A).SizeSquared()<.0001)return;
    const V D=(B-A).GetSafeNormal(),Z=V(-D.Z,0.,D.X).GetSafeNormal();
    Varilla(E,A,B,R,RGB);
    E.Tubo({(B-(5.8*D+3.2*Z)*R)*Unidad,B*Unidad,(B-(5.8*D-3.2*Z)*R)*Unidad},R*Unidad,RGB,7);
}
static void Marca(Esc& E,V Ancla,const TCHAR* T,int32 Lado,double Z,uint32 RGB)
{
    E.Rotulo(Ancla*Unidad,T,Lado,Z,RGB);
}

// Datos binarios de solo lectura. Las dimensiones y la suma se verifican
// antes de agregar ninguna geometría, para permitir el retorno al modelo base.
struct FSubunidad
{
    TArray<V> P,N;
    TArray<uint8> Interfaz;
    TArray<int32> Indices;
};
struct FMuestra
{
    TArray<V> Cinta,Anchos,Bolsillo,Ligando,Vecino,Ref;
};
struct FAnillo{uint8 Dominio,Une;double Radio,Espesor;};
struct FLector
{
    const TArray<uint8>& Bytes;
    int32 I=0;
    bool Bien=true;
    uint8 U8()
    {
        if(!Bytes.IsValidIndex(I)){Bien=false;return 0;}
        return Bytes[I++];
    }
    int32 U16(){const int32 A=U8(),B=U8();return A+256*B;}
    uint32 U32(){const uint32 A=uint32(U16()),B=uint32(U16());return A+(B<<16);}
    V XYZ()
    {
        const int32 X=int16(U16()),Y=int16(U16()),Z=int16(U16());
        return V(X*.001,Y*.001,Z*.001);
    }
    V Normal()
    {
        const int32 X=int8(U8()),Y=int8(U8()),Z=int8(U8());
        return V(X,Y,Z).GetSafeNormal();
    }
    void Posiciones(TArray<V>& T,int32 N)
    {
        T.Reserve(N);
        for(int32 J=0;J<N;++J)T.Add(XYZ());
    }
    void Enteros(TArray<uint8>& T,int32 N,int32 Max)
    {
        T.Reserve(N);
        for(int32 J=0;J<N;++J){const uint8 X=U8();if(X>=Max)Bien=false;T.Add(X);}
    }
    void Caras(TArray<int32>& T,int32 N,int32 Vertices)
    {
        T.Reserve(N*3);
        for(int32 J=0;J<3*N;++J){const int32 X=U16();if(X>=Vertices)Bien=false;T.Add(X);}
    }
};
struct FAcervo
{
    FSubunidad Monomero[6];
    TArray<V> Tropo[2];
    TArray<FAnillo> Anillos;
    TArray<uint8> TipoBolsillo,EnlaceBolsillo,TipoLigando,EnlaceLigando,TipoVecino;
    TArray<int32> CaraVecino;
    FMuestra Estado[24];
    V Interfaz=V::ZeroVector;
    double Paso=0.,Giro=0.;
    bool Valido=false;
    FAcervo()
    {
        const FString Ruta=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Datos/Astra/miosina.bin"));
        TArray<uint8> Datos;
        if(!FFileHelper::LoadFileToArray(Datos,*Ruta) || Datos.Num()<64 || Datos.Num()>1400000)return;
        FLector Lector{Datos};
        if(Lector.U32()!=0x4D545341u || Lector.U32()!=0x33304F59u || Lector.U32()!=uint32(Datos.Num()-16))return;
        const uint32 Esperada=Lector.U32();
        uint32 A=1,B=0;
        for(int32 J=16;J<Datos.Num();++J){
            A+=Datos[J];if(A>=65521u)A-=65521u;
            B+=A;if(B>=65521u)B-=65521u;
        }
        if(((B<<16)+A)!=Esperada)return;
        constexpr uint32 Cabecera[]={24u,1775u,SitioN,LazosN,33u,33u,792u,1580u,56u,14u};
        for(uint32 X:Cabecera)if(Lector.U32()!=X)return;
        Paso=double(Lector.U32())*.000001;
        Giro=double(Lector.U32())*.000001;
        if(Paso<2.7 || Paso>2.9 || Giro<.42 || Giro>.51)return;
        Interfaz=Lector.XYZ();
        for(auto& M:Monomero){
            const int32 NV=int32(Lector.U32()),NT=int32(Lector.U32());
            if(NV<300 || NV>1300 || NT<600 || NT>2500)return;
            Lector.Posiciones(M.P,NV);
            M.N.Reserve(NV);
            for(int32 J=0;J<NV;++J)M.N.Add(Lector.Normal());
            Lector.Enteros(M.Interfaz,NV,256);
            Lector.Caras(M.Indices,NT,NV);
        }
        for(auto& T:Tropo)Lector.Posiciones(T,56);
        Anillos.Reserve(1775);
        for(int32 J=0;J<1775;++J){
            const uint8 D=Lector.U8(),U=Lector.U8();
            const double R=Lector.U8()*.001,G=Lector.U8()*.001;
            if(D>=6 || U>1 || (J==0 && U) || R<.02 || G<.02)return;
            Anillos.Add({D,U,R,G});
        }
        Lector.Enteros(TipoBolsillo,SitioN,6);Lector.Enteros(EnlaceBolsillo,2*LazosN,SitioN);
        Lector.Enteros(TipoLigando,33,6);Lector.Enteros(EnlaceLigando,66,33);
        Lector.Enteros(TipoVecino,792,6);Lector.Caras(CaraVecino,1580,792);
        for(auto& M:Estado){
            Lector.Posiciones(M.Cinta,1775);Lector.Posiciones(M.Anchos,1775);
            Lector.Posiciones(M.Bolsillo,SitioN);Lector.Posiciones(M.Ligando,33);
            Lector.Posiciones(M.Vecino,792);Lector.Posiciones(M.Ref,14);
        }
        Valido=Lector.Bien && Lector.I==Datos.Num();
    }
};
// La rotación axial y el avance se deducen por ajuste de los cinco
// monómeros de 8EFI. Se conserva la mano de la hélice al cambiar a Unreal.
struct FRumbo
{
    double Co,Si;
    V D;
    explicit FRumbo(double R=0.,V Traslada=V::ZeroVector):Co(Cos(R)),Si(Sen(R)),D(Traslada){}
    V Girar(const V& P)const{return V(P.X,Co*P.Y-Si*P.Z,Si*P.Y+Co*P.Z);}
    V Mundo(const V& P)const{return Girar(P)+D;}
};
struct FInterpolacion
{
    const FMuestra& Anterior;
    const FMuestra& Siguiente;
    double F;
    FInterpolacion(const FAcervo& M,double T)
        :Anterior(M.Estado[FMath::Clamp(int32(T),0,23)]),
         Siguiente(M.Estado[(FMath::Clamp(int32(T),0,23)+1)%24]),F(FMath::Clamp(T-int32(T),0.,1.)){}
    V Hito(int32 J)const{return Entre(Anterior.Ref[J],Siguiente.Ref[J],F);}
    V Pos(int32 J)const{return Entre(Anterior.Cinta[J],Siguiente.Cinta[J],F);}
    V Ancho(int32 J)const{return Entre(Anterior.Anchos[J],Siguiente.Anchos[J],F);}
    V Atomo(int32 J)const{return Entre(Anterior.Bolsillo[J],Siguiente.Bolsillo[J],F);}
    V Lig(int32 J)const{return Entre(Anterior.Ligando[J],Siguiente.Ligando[J],F);}
    V Lateral(int32 J)const{return Entre(Anterior.Vecino[J],Siguiente.Vecino[J],F);}
};
static double FaseMotor(double Q)
{
    if(Q<6.)return 8.*(S(Q,2.015,2.863)+S(Q,4.235,5.210)+S(Q,5.613,5.947));
    return 8.*(S(Q,6.966,7.302)+S(Q,7.476,7.867)+S(Q,7.925,8.123));
}
// Reparto del paso ilustrado según la proyección axial del extremo 796.
// El tamaño de este desplazamiento se fija en dos subunidades de actina,
// no se toma del ensayo de fuerza ni equivale a una carrera universal.
static double Desplazamiento(const FAcervo& M,double Q)
{
    const double Pre=M.Estado[8].Ref[5].X,ADP=M.Estado[16].Ref[5].X,Fin=M.Estado[0].Ref[5].X;
    const double Peso=Sat((Pre-ADP)/FMath::Max(Pre-Fin,.001));
    return M.Paso*2.*(Peso*S(Q,4.235,5.21)+(1.-Peso)*S(Q,5.613,5.947));
}
struct FAccion
{
    double Q,Recorrido,Avance,Etapa,Hueco,Corte;
    FInterpolacion Proteina;
    FRumbo Pose;
    V Sitio,Centro,Palanca,Codo,Cuello,ContactoActual;
    explicit FAccion(const FAcervo& M,double Tiempo)
        :Q(Tiempo),Recorrido(S(Q,2.190,3.339)),
         Avance(Desplazamiento(M,Q)),
         Etapa(FaseMotor(Q)),
         Hueco(2.24*Ventana(Q,1.431,1.965,3.062,3.936)+.30*Ventana(Q,3.212,3.901,4.151,4.751)
            +2.05*Ventana(Q,6.518,7.027,7.222,7.460)+.25*Ventana(Q,7.227,7.441,7.491,7.715)),
         Corte(FMath::Max(FMath::Max(Ventana(Q,.83,1.151,1.530,1.875),Ventana(Q,1.953,2.232,2.517,2.871)),
            FMath::Max(Ventana(Q,5.22,5.58,6.526,6.935),S(Q,8.505,8.926)))),
         Proteina(M,Etapa>=24.?0.:Etapa),
         Pose(M.Giro*Recorrido,V(Avance-2.*M.Paso*Recorrido,0.,-Hueco))
    {
        Centro=Mundo(10);Palanca=Mundo(4);Codo=Mundo(2);Cuello=Mundo(5);
        ContactoActual=Mundo(7);
        Sitio=(Pose.Mundo(Proteina.Lig(1))+Pose.Mundo(Proteina.Lig(20)))*.5;
    }
    V Mundo(int32 I)const{return Pose.Mundo(Proteina.Hito(I));}
};
struct FPlano
{
    V Centro,Ojo;
    double D,Azimut,Altitud;
    explicit FPlano(const FAccion& F)
    {
        struct FClave{double Q;V O;double Dist,Yaw,Pitch,Peso;};
        static const FClave Claves[]={
            {0.,V(-3.72,-.84,-8.62),136.,-118.,8.,0.},
            {.212,V(-3.35,-.61,-8.95),94.,-106.,3.,0.},
            {.571,V(-2.98,-.44,-5.68),53.,-88.,-6.,0.},
            {.872,V(-2.51,-.14,-5.9),47.,-75.,-9.,0.},
            {1.247,V(-2.41,.15,-7.25),13.9,-99.,-2.,1.},
            {1.487,V(-2.22,.13,-7.75),10.6,-112.,3.,1.},
            {1.880,V(-3.13,-.40,-6.70),58.,-100.,-3.,0.},
            {2.0,V(-3.31,-.37,-6.95),56.,-92.,-6.,0.},
            {2.260,V(-3.51,.34,-8.10),10.7,-78.,-4.,1.},
            {2.481,V(-3.51,.34,-8.10),10.3,-82.,6.,1.},
            {2.936,V(-5.68,-.17,-9.34),63.,-107.,3.,0.},
            {3.183,V(-6.72,.22,-8.41),61.,-117.,-4.,0.},
            {3.717,V(-6.80,1.95,-4.56),36.,-94.,-11.,0.},
            {3.946,V(-6.51,1.84,-4.71),36.,-79.,-7.,0.},
            {4.349,V(-6.60,1.46,-7.52),54.,-75.,3.,0.},
            {4.822,V(-5.32,.65,-7.18),56.,-90.,7.,0.},
            {5.221,V(-4.01,.33,-6.76),62.,-104.,3.,0.},
            {5.615,V(-3.28,.84,-7.91),43.,-113.,-7.,.49},
            {5.938,V(-3.24,1.09,-7.15),44.,-99.,-5.,.23},
            {6.408,V(-2.78,.62,-6.69),17.2,-78.,2.,1.},
            {6.877,V(-3.17,.30,-8.29),84.,-80.,-4.,0.},
            {7.332,V(-1.05,-.4,-9.88),123.,-74.,8.,0.},
            {7.938,V(-.88,-.65,-8.11),158.,-91.,10.,0.},
            {8.324,V(-8.20,-.12,-7.71),134.,-102.,-3.,0.},
            {8.623,V(-6.42,.34,-7.05),74.,-99.,-5.,0.},
            {8.928,V(-3.,.6,-6.),29.,-76.,-7.,.74},
            {9.,V(-3.,.6,-6.),27.,-72.,-4.,.78}
        };
        constexpr int32 Num=int32(sizeof(Claves)/sizeof(Claves[0]));
        int32 J=1;while(J<Num-1 && F.Q>Claves[J].Q)++J;
        const auto& A=Claves[J-1];const auto& B=Claves[J];
        const double K=S(F.Q,A.Q,B.Q);
        Centro=Entre(Entre(A.O,B.O,K),F.Sitio,L(A.Peso,B.Peso,K));
        D=FMath::Exp(L(FMath::Loge(A.Dist),FMath::Loge(B.Dist),K));
        Azimut=L(A.Yaw,B.Yaw,K);Altitud=L(A.Pitch,B.Pitch,K);
        const double Y=FMath::DegreesToRadians(Azimut),P=FMath::DegreesToRadians(Altitud);
        Ojo=V(-Cos(P)*Cos(Y),-Cos(P)*Sen(Y),Sen(P));
    }
};


static double Visibilidad(const FAccion& F,const FPlano& P,V X,double Escala)
{
    if(F.Corte<.001)return 1.;
    const V Q=X-F.Sitio;
    const double H=V::DotProduct(Q,P.Ojo);
    const double R2=(Q-P.Ojo*H).SizeSquared();
    const double Radio=Escala*(.93+.27*S(H,.10,1.5));
    return 1.-F.Corte*S(H,-.62,-.05)*(1.-S(R2,.58*Radio*Radio,1.37*Radio*Radio));
}
static void Cinta(Esc& E,const FAcervo& M,const FAccion& F,const FPlano& P)
{
    // No se interpolan superficies de pantalla. Cada sección perpendicular
    // a la cadena de carbonos alfa se vuelve a construir en su posición 3D.
    auto& G=E.Piel[0];
    constexpr int32 N=8;
    constexpr double K=.7071067811865475;
    constexpr double X[N]={1.,K,0.,-K,-1.,-K,0.,K};
    constexpr double Y[N]={0.,K,1.,K,0.,-K,-1.,-K};
    FColor Tinta[6];for(int32 D=0;D<6;++D)Tinta[D]=Color(MotorRGB[D]);
    auto Tapa=[&](int32 Ini,bool Primera){
        for(int32 J=1;J<N-1;++J)G.Cara(Ini,Ini+J+(Primera?1:0),Ini+J+(Primera?0:1));
    };
    int32 Previo=-1;
    const int32 Numero=M.Anillos.Num();
    for(int32 J=0;J<Numero;++J){
        const auto& A=M.Anillos[J];
        if(!A.Une && Previo>=0){Tapa(Previo,false);Previo=-1;}
        const V P0=F.Pose.Mundo(F.Proteina.Pos(J));
        const double Visible=Visibilidad(F,P,P0,1.39);
        if(Visible<.066){
            if(Previo>=0){Tapa(Previo,false);Previo=-1;}
            continue;
        }
        const int32 Primero=A.Une?J-1:J;
        const int32 Ultimo=(J+1<Numero && M.Anillos[J+1].Une)?J+1:J;
        const V D=F.Pose.Girar((F.Proteina.Pos(Ultimo)-F.Proteina.Pos(Primero)).GetSafeNormal());
        const V Ancho=F.Pose.Girar(F.Proteina.Ancho(J));
        const V U=(Ancho-D*V::DotProduct(D,Ancho)).GetSafeNormal();
        const V W=(D^U).GetSafeNormal();
        const int32 Base=G.V.Num();
        for(int32 I=0;I<N;++I){
            const V Direccion=U*(X[I]*A.Radio)+W*(Y[I]*A.Espesor);
            const V Normal=(U*(X[I]*A.Espesor)+W*(Y[I]*A.Radio)).GetSafeNormal();
            G.Vertice((P0+Direccion*Visible)*Unidad,Normal,Tinta[A.Dominio]);
        }
        if(Previo<0)Tapa(Base,true);
        else for(int32 I=0;I<N;++I){
            const int32 Siguiente=(I+1)%N;
            G.Cara(Previo+I,Previo+Siguiente,Base+Siguiente);
            G.Cara(Previo+I,Base+Siguiente,Base+I);
        }
        Previo=Base;
    }
    if(Previo>=0)Tapa(Previo,false);
}
static FRumbo Helice(const FAcervo& M,int32 N,double Avance)
{
    return FRumbo((Tau*.5-.5*M.Giro)*N,V(M.Paso*N+Avance,0.,0.));
}
static V SitioFino(const FAcervo& M,const FAccion& F)
{
    const FRumbo H=Helice(M,F.Q<2.746?0:-2,F.Avance);
    return H.Mundo(M.Interfaz);
}
static void ActinaF(Esc& E,const FAcervo& M,const FAccion& F,const FPlano& P)
{
    // B-D-F-E-C son los cinco protómeros depositados. Los extremos y la
    // segunda hebra de tropomiosina se prolongan por simetría helicoidal.
    auto& G=E.Piel[0];
    const FColor Frontal=Color(0xDA8052),Trasero=Color(0xB5573B),Objetivo=Color(Contacto);
    const double Q=F.Q;
    const double Resalte0=1.-S(Q,1.348,1.937);
    const double Resalte1=Ventana(Q,2.840,3.290,6.554,6.946);
    for(int32 N=-16;N<=16;++N){
        const bool Real=N>=-2 && N<=2;
        const auto& A=M.Monomero[Real?N+2:5];
        const FRumbo H=Helice(M,Real?0:N,F.Avance);
        const double Dist=FMath::Abs(M.Paso*N+F.Avance-P.Centro.X);
        if(!Real && Dist>.55*P.D+6.8)continue;
        const int32 Base=G.V.Num();
        const double Luz=N==0?Resalte0:(N==-2?Resalte1:0.);
        const FColor Tinta=N%2==0?Frontal:Trasero;
        for(int32 I=0;I<A.P.Num();++I){
            const FColor T=Luz<.001?Tinta:Mezcla(Tinta,Objetivo,A.Interfaz[I]*(Luz/255.));
            G.Vertice(H.Mundo(A.P[I])*Unidad,H.Girar(A.N[I]),T);
        }
        for(int32 I=0;I<A.Indices.Num();I+=3)G.Cara(Base+A.Indices[I],Base+A.Indices[I+1],Base+A.Indices[I+2]);
    }
    for(int32 N:{-16,-15,-8,-7,0,1,8,9,16,17}){
        if(FMath::Abs(N*M.Paso+F.Avance-P.Centro.X)>.55*P.D+13.)continue;
        const FRumbo H=Helice(M,N,F.Avance);
        for(int32 Hebra=0;Hebra<2;++Hebra){
            TArray<V> Espiral;
            Espiral.Reserve(56);
            const auto& Ruta=M.Tropo[Hebra];
            for(int32 J=0;J<Ruta.Num();++J){
                if((N>=8 || N<=-8) && (J%2==1) && J+1<Ruta.Num())continue;
                const V& O=Ruta[J];
                if(FMath::Abs(O.X+M.Paso*N)<=16.47*M.Paso)Espiral.Add(H.Mundo(O)*Unidad);
            }
            E.Tubo(Espiral,.185*Unidad,Hebra?0x9B425D:0xC55C65,6);
        }
    }
}
static void Anclaje(Esc& E,const V& Inicio,const V& Final,double K,bool Central)
{
    if(K<.002)return;
    const V Delta=Final-Inicio;
    const V U=V(-Delta.Z,0.,Delta.X).GetSafeNormal();
    const V H=(Delta^U).GetSafeNormal();
    const int32 Pasos=Central?26:12;
    for(int32 Lado:{-1,1}){
        TArray<V> S2;S2.Reserve(Pasos+1);
        for(int32 J=0;J<=Pasos;++J){
            const double F=double(J)/Pasos;
            const double Ang=F*Tau*(Central?1.42:.83);
            const V Curva=Arco(Inicio,Final,F,V(-.64,.53,-.65));
            const V Giro=(U*Cos(Ang)+H*Sen(Ang))*(Lado*.15*K*S(F,0.,.13));
            S2.Add((Curva+Giro)*Unidad);
        }
        E.Tubo(S2,.155*K*Unidad,Central?(Lado>0?0xE5A954:0xCC864D):0x42758C,Central?8:5);
    }
}
static void Grueso(Esc& E,const FAccion& F,const FPlano& P)
{
    if(P.D<23.)return;
    // Base geométrica del filamento grueso. El modelo atómico acaba en
    // la región del primer sitio de unión a cadena ligera de la miosina.
    const V Inicio(-44.,-1.83,-22.68),Final(46.,-1.83,-22.68);
    Varilla(E,Inicio,Final,5.16,0x143F52,24);
    for(int32 J=0;J<15;++J){
        TArray<V> Banda;Banda.Reserve(18);
        for(int32 I=0;I<=17;++I){
            const double U=double(I)/17.;
            const double Ang=Tau*J/15.+1.98*U;
            const V X=Entre(Inicio,Final,U)+V(0.,5.22*Cos(Ang),5.22*Sen(Ang));
            Banda.Add(X*Unidad);
        }
        E.Tubo(Banda,.31*Unidad,J%2?0x27596B:0x28647F,6);
    }
    const V Raiz(-3.08,-1.35,-17.37);
    Anclaje(E,F.Cuello,Raiz,1.,true);
    Varilla(E,Raiz,Raiz+V(6.83,-.36,-.41),.285,0xB8814B);
    Esfera(E,Raiz,.34,Oro,9);
}
static double Lejania(double Q)
{
    return 1.-S(Q,.173,.524)+Ventana(Q,6.625,7.105,8.517,8.873);
}
static void Vecinos(Esc& E,const FAcervo& M,const FAccion& F)
{
    const double K=Lejania(F.Q);
    if(K<.004)return;
    const bool Final=F.Q>5.;
    const int32 Inicio[]={-13,-4,4,13};
    const int32 Acaba[]={-15,-11,-6,2,11,15};
    FColor Colores[6];
    for(int32 I=0;I<6;++I)Colores[I]=Mezcla(Color(MotorRGB[I]),Color(0x1B475D),Final?.33:.58);
    const int32 N=Final?6:4;
    for(int32 J=0;J<N;++J){
        const int32 Indice=Final?Acaba[J]:Inicio[J];
        const double U=Frac(.147*E.T+.394*J);
        const double Salto=Ventana(U,.037,.164,.393,.553);
        const double T=8.*(S(U,.161,.415)+S(U,.587,.837)+S(U,.884,.997));
        const FInterpolacion Motor(M,T>=24.?0.:T);
        const double X=Indice*M.Paso+F.Avance;
        FRumbo H=Helice(M,Indice,F.Avance);
        H.D.Z-=2.60*Salto;
        // En primer plano queda una sola cabeza. Las demás se repliegan
        // en la profundidad del filamento al acercarse la cámara.
        const V Fija(X-2.53,-1.47,-17.48);
        auto Destino=[&](V O){return Entre(Fija,H.Mundo(O),K);};
        Anclaje(E,Destino(Motor.Hito(5)),Fija,K,false);
        const V Origen=Destino(Motor.Hito(10));
        auto& G=E.Piel[0];
        const int32 Base=G.V.Num();
        for(int32 I=0;I<M.TipoVecino.Num();++I){
            const V O=Destino(Motor.Lateral(I));
            G.Vertice(O*Unidad,(O-Origen).GetSafeNormal(),Colores[M.TipoVecino[I]]);
        }
        for(int32 I=Base;I<G.V.Num();++I)G.N[I]=V::ZeroVector;
        for(int32 I=0;I<M.CaraVecino.Num();I+=3){
            const int32 A=Base+M.CaraVecino[I],B=Base+M.CaraVecino[I+1],D=Base+M.CaraVecino[I+2];
            const V Normal=(G.V[B]-G.V[A])^(G.V[D]-G.V[A]);
            G.N[A]+=Normal;G.N[B]+=Normal;G.N[D]+=Normal;G.Cara(A,B,D);
        }
        for(int32 I=Base;I<G.V.Num();++I)if(!G.N[I].Normalize())G.N[I]=V::UpVector;
        if(Final && F.Q<8. && K>.9){
            const V Pt=Destino(Motor.Hito(7));
            const double Trae=Ventana(U,.56,.63,.89,.99);
            Esfera(E,Pt+V(.14,.81,.11),.44*Trae,Oro,10);
        }
    }
}


static const V ATPMatriz(-14.52,10.71,-13.44);
struct FSustrato
{
    double Tam,Libre,Separa,FraccionPi,Cubre;
    V Llegada,SalidaPi,SalidaADP;
    V CentroATP,Magnesio,Fosfato;
    bool Partida;
    explicit FSustrato(const FAccion& F)
    {
        const double Q=F.Q;
        double Va=0.,Libera=0.;
        Tam=0.;FraccionPi=0.;Libre=0.;Separa=0.;
        if(Q<6.){
            Tam=Ventana(Q,.852,1.033,5.811,5.928);
            FraccionPi=Ventana(Q,.852,1.033,4.662,4.909);
            Va=S(Q,.886,1.331);
            Separa=S(Q,2.191,2.351);
            Libre=S(Q,4.248,4.821);
            Libera=S(Q,5.609,5.904);
        }else if(Q<8.19){
            Tam=Ventana(Q,6.008,6.207,8.029,8.105);
            FraccionPi=Ventana(Q,6.008,6.207,7.635,7.787);
            Va=S(Q,6.025,6.430);
            Separa=S(Q,7.011,7.133);
            Libre=S(Q,7.489,7.689);
            Libera=S(Q,7.933,8.085);
        }else{
            Tam=S(Q,8.208,8.310);FraccionPi=Tam;
            Va=S(Q,8.297,8.892);
        }
        Llegada=Q<8.19?V(4.06,3.06,-.85)*(1.-Va)+V(-.16,.64,.37)*(4.*Va*(1.-Va)):
            Arco(ATPMatriz,F.Sitio,Va,V(-1.,1.53,3.06))-F.Sitio;
        SalidaPi=V(4.11,6.14,-.37)*Libre+V(-1.58,1.84,.25)*(4.*Libre*(1.-Libre));
        SalidaADP=V(4.84,5.51,-1.1)*Libera+V(-.12,.69,-1.26)*(4.*Libera*(1.-Libera));
        CentroATP=F.Sitio+Llegada+SalidaADP;
        Magnesio=F.Pose.Mundo(F.Proteina.Lig(0))+Llegada+SalidaADP;
        Fosfato=F.Pose.Mundo(F.Proteina.Lig(28))+Llegada+SalidaPi;
        Partida=Separa>.42;
        Cubre=F.Corte*(1.-S(Q,5.35,5.618)+S(Q,6.035,6.233))*(1.-S(Q,6.469,6.659));
    }
};
static void Quimica(Esc& E,const FAcervo& M,const FAccion& F,const FPlano& P,const FSustrato& A)
{
    // Sección de dibujo que deja ver el bolsillo. Las cadenas laterales
    // conservan 17 posiciones equivalentes. Con MgATP se muestra el bolsillo
    // cristalográfico de Dictyostelium, ampliado en el marco de la miosina.
    if(A.Cubre>.06){
        V Atomos[SitioN];
        double Peso[SitioN];
        constexpr uint32 ColorResiduo[]={0x60A3B0,0x3A76B5,0xD87367,0xDBBB71,0xC9AB5F,0x67D1A4};
        for(int32 J=0;J<SitioN;++J){
            const V O=F.Pose.Mundo(F.Proteina.Atomo(J));
            Atomos[J]=O;
            const double Frente=V::DotProduct(O-F.Sitio,P.Ojo);
            const double K=A.Cubre*(1.-.87*S(Frente,.065,.40));
            Peso[J]=K;
            Esfera(E,O,.068*K,ColorResiduo[M.TipoBolsillo[J]],6);
        }
        for(int32 J=0;J<2*LazosN;J+=2){
            const int32 X=M.EnlaceBolsillo[J],Y=M.EnlaceBolsillo[J+1];
            Varilla(E,Atomos[X],Atomos[Y],.024*FMath::Min(Peso[X],Peso[Y]),0x5C97AC,5);
        }
    }
    if(A.Tam<.002)return;
    // Diez átomos de la base, cinco de la ribosa y sus oxígenos,
    // los grupos fosfato y Mg. No se dibujan los hidrógenos de la solución.
    V Pos[33];double Factor[33];
    constexpr uint32 Elemento[]={0xB7B0D2,0x6E8EFF,0xFF786B,0xFFD075,0xFFCD54,0x87F4B2};
    constexpr double Radios[]={.079,.085,.079,.093,.106,.139};
    for(int32 J=0;J<33;++J){
        const bool Terminal=J>=28;
        const int32 Element=M.TipoLigando[J];
        const V O=F.Pose.Mundo(F.Proteina.Lig(J))+A.Llegada+(Terminal?A.SalidaPi:A.SalidaADP);
        const double K=(Terminal?A.FraccionPi:A.Tam)*(J==32?S(A.Separa,.10,.72):1.);
        Pos[J]=O;Factor[J]=K;
        const uint32 Tinta=Terminal && J==28 && A.Partida?Pi:Elemento[Element];
        Esfera(E,O,Radios[Element]*K,Tinta,Element==4 || Element==5?14:10);
    }
    for(int32 I=0;I<66;I+=2){
        const int32 X=M.EnlaceLigando[I],Y=M.EnlaceLigando[I+1];
        const double K=FMath::Min(Factor[X],Factor[Y]);
        const double Sigue=(X==4 && Y==28)?1.-S(A.Separa,.0,.35):1.;
        Varilla(E,Pos[X],Pos[Y],.026*K*Sigue,Nacar,7);
    }
    const double NuevoEnlace=1.-S((Pos[28]-Pos[32]).SizeSquared(),.026,.046);
    Varilla(E,Pos[28],Pos[32],.026*Factor[32]*NuevoEnlace,Nacar,7);
    if(F.Q>4.145 && F.Q<4.918){
        const double R=Ventana(F.Q,4.145,4.394,4.596,4.915);
        E.Capa=1;Esfera(E,A.Fosfato,.38*R,Pi,11);E.Capa=0;
    }
}
// Comparación en el marco del motor. El abanico ilustra el cambio de
// orientación, sin convertir su abertura en una medición de fuerza.
static void Palanca(Esc& E,const FAcervo& M,const FAccion& F)
{
    const double Q=F.Q;
    const double Peso=Ventana(Q,2.522,2.807,3.072,3.672)+Ventana(Q,4.202,4.534,5.324,5.568)
        +Ventana(Q,5.569,5.653,5.931,6.057);
    if(Peso<.005)return;
    const bool AjusteFinal=Q>=5.569;
    const auto& Estado=M.Estado[Q<4.?0:(AjusteFinal?16:8)];
    // En el ajuste final se compara 8EFH con 8EFI, con G768 como
    // referencia común y el último C alfa del tramo 768–796 como punta.
    const V Pivote=AjusteFinal?M.Estado[0].Ref[3]:Estado.Ref[3];
    const V Eje=AjusteFinal?F.Pose.Mundo(Pivote):F.Mundo(3);
    const V VecA=F.Pose.Girar((Estado.Ref[5]-Pivote).GetSafeNormal());
    const V VecB=(F.Cuello-Eje).GetSafeNormal();
    const V Frente(0.,2.28,0.);
    const V Origen=Eje+Frente;
    const V A=Origen+VecA*3.85,B=Origen+VecB*3.85;
    // La referencia se sitúa ligeramente por delante de la cadena ligera.
    for(int32 J=0;J<6;++J){
        const double U=J/6.;
        Varilla(E,Entre(Origen,A,U),Entre(Origen,A,U+.093),.039*Peso,Gris);
    }
    Varilla(E,Origen,B,.073*Peso,Oro);
    Esfera(E,Origen,.12*Peso,Marfil,9);Esfera(E,B,.141*Peso,Oro,9);
    if((B-A).SizeSquared()>.045){
        TArray<V> Paso;
        for(int32 J=0;J<20;++J){
            const V D=Entre(VecA,VecB,J/20.).GetSafeNormal();
            Paso.Add((Origen+D*3.85)*Unidad);
        }
        E.Tubo(Paso,.037*Peso*Unidad,Marfil,6);
        const V Colita=Origen+Entre(VecA,VecB,.945).GetSafeNormal()*3.85;
        Flecha(E,Colita,B,.044*Peso,Marfil);
    }
}
static void Deslizar(Esc& E,const FAcervo& M,const FAccion& F)
{
    const double Q=F.Q;
    const double Aproxima=Ventana(Q,2.913,3.274,3.932,4.340);
    if(Aproxima>.002){
        const V Sitio=Helice(M,-2,F.Avance).Mundo(M.Interfaz);
        TArray<V> Curva;
        for(int32 J=0;J<=28;++J){
            const double A=Tau*J/28.;
            Curva.Add((Sitio+V(1.17*Cos(A),1.97+.53*Sen(A),.74*Sen(A)))*Unidad);
        }
        E.Tubo(Curva,.047*Aproxima*Unidad,Contacto,6);
    }
    const double Empuje=Ventana(Q,4.347,4.772,5.536,5.886);
    if(Empuje>.001){
        const V A(-9.61,5.14,-1.09),B=A+V(6.72,0.,0.);
        Flecha(E,A,B,.095*Empuje,Oro);
        // Una marca permanece en el mismo protómero de actina.
        const V D=Helice(M,-2,F.Avance).Mundo(M.Interfaz)+V(0.,1.34,.0);
        Esfera(E,D,.171*Empuje,Contacto,9);
        Varilla(E,D,D+V(0.,.87,.64),.039*Empuje,Contacto);
    }
}
static void Regla(Esc& E,const FAccion& F,const FPlano& P)
{
    const double K=Ventana(F.Q,.361,.56,.812,.990)+Ventana(F.Q,1.157,1.281,1.513,1.650)
        +Ventana(F.Q,2.161,2.266,2.499,2.651);
    if(K<.003)return;
    const double Lado=F.Q<1.?5.:1.;
    const V Derecho=V(P.Ojo.Y,-P.Ojo.X,0.).GetSafeNormal();
    const V Arriba=(Derecho^P.Ojo).GetSafeNormal();
    const V O=P.Centro+Derecho*(.160*P.D)-Arriba*(.089*P.D)+P.Ojo*(.12*P.D);
    const V D=Derecho*Lado;
    const double R=.0011*P.D;
    Varilla(E,O-D*.5,O+D*.5,R*K,Marfil);
    for(int32 J=0;J<=5;++J){
        const V T=O+D*(.2*J-.5);
        const V H=Arriba*(R*((J==0 || J==5)?5.:2.6));
        Varilla(E,T-H,T+H,R*K,Marfil);
    }
    if(K>.51)Marca(E,O,F.Q<1.?TEXT("5 nm"):TEXT("1 nm"),1,-3.97,Marfil);
}
static void Respiracion(Esc& E,const FAccion& F)
{
    // Pequeño fragmento de la membrana mitocondrial interna. Las partículas
    // de O2 se quedan en el complejo IV. Solo se sigue el ATP al citosol.
    const double K=Ventana(F.Q,7.849,8.075,8.431,8.666);
    if(K<.006)return;
    const V O(-19.6,9.27,-7.30);
    for(int32 Signo:{-1,1}){
        for(int32 J=0;J<=28;++J){
            const double X=.93*J-15.48;
            if(FMath::Abs(X)<3.35 || FMath::Abs(X+10.53)<2.53)continue;
            const V H=O+V(X,.02*J,Signo*1.54)*K;
            Esfera(E,H,.405*K,0xCE8865,7);
            Varilla(E,H,H-V(0.,0.,1.40*Signo*K),.122*K,0xAA654E);
        }
    }
    const V Complejo=O-V(10.53,0.,.0)*K;
    for(int32 I=0;I<7;++I){
        const double Ang=Tau*I/7.;
        E.Bola((Complejo+V(1.83*Cos(Ang),1.24*Sen(Ang),.41*Sen(3.*Ang))*K)*Unidad,
            V(.89,.81,2.93)*Unidad*K,I%2?0xC45C50:0xDD735B,FRotator(11.*Sen(Ang),8.,-9.),9);
    }
    for(int32 I=0;I<4;++I){
        const double U=Frac(E.T*.212+.25*I);
        const V Centro=Complejo+V(L(-6.26,0.,U),.68,-5.24+2.45*U)*K;
        for(int32 Signo:{-1,1})Esfera(E,Centro+V(.31*Signo*K,0,0),.327*K*Ventana(U,.02,.13,.79,1.),Agua);
        const V H=Complejo+V(.17,2.,-2.8+6.87*U)*K;
        Esfera(E,H,.244*K,Verde,7);
    }
    for(int32 I=0;I<8;++I){
        const double A=Tau*I/8.+E.T*1.23;
        const V D=O+V(2.34*Cos(A),1.92*Sen(A),0.)*K;
        Varilla(E,D-V(0.,0.,2.18)*K,D+V(0.,0.,2.18)*K,.77*K,I%2?Agua:Azul,8);
    }
    Varilla(E,O,O-V(0.,0.,5.96)*K,.39*K,Oro,10);
    for(int32 I=0;I<6;++I){
        const double A=I*Tau/6.;
        const V D=O+V(2.22*Cos(A),1.89*Sen(A),-6.80+.23*Sen(2.8*E.T+A))*K;
        E.Bola(D*Unidad,V(1.65,1.39,2.29)*Unidad*K,I%2?0x845FA6:0xB68CCD,FRotator(10.,8.,18.*Sen(A)),11);
    }
    for(int32 I=0;I<11;++I){
        const double U=Frac(E.T*.175+.091*I);
        const V D=O+V(-10.48+10.74*U,1.36,2.8+1.52*Sen(U*3.07))*K;
        Esfera(E,D,.227*K,Verde,7);
    }
    for(int32 I=0;I<5;++I){
        const double U=Frac(E.T*.439+.20*I);
        const V H=O+V(.14,2.44,3.15-6.14*U)*K;
        Esfera(E,H,.223*K*Ventana(U,0.,.11,.87,1.),Verde,7);
    }
    if(F.Q>=8. && F.Q<8.363){
        Marca(E,Complejo+V(1.28,.46,.16)*K,TEXT("Complejo IV y O₂"),-1,2.08,Agua);
        Marca(E,O-V(0.,0.,6.8)*K,TEXT("ATP sintasa"),-1,-2.42,Lila);
    }
}

// Los textos distinguen observación, interpretación y dibujo. Las frases
// siguen siendo las originales y la cronología la controla el atlas.
static void Leyendas(Esc& E,const FAcervo& M,const FAccion& F,const FSustrato& A)
{
    const double Q=F.Q;
    const V Zona=SitioFino(M,F);
    const V Bucle=F.Mundo(8);
    if(Q<.93){
        if(Q<.279){
            Marca(E,V(-10.72,.58,-1.43),TEXT("Actina · filamento fino"),-1,3.01,Actina);
            Marca(E,V(-13.04,2.04,-18.54),TEXT("Filamento grueso"),-1,-3.41,Azul);
            Marca(E,F.Centro,TEXT("Cabeza de miosina"),1,.33,Agua);
            E.Dato(TEXT("Fibra lenta"),TEXT("Dentro del sarcómero"),Marfil);
            E.Dato(TEXT("Miosina humana"),TEXT("MYH7 · beta cardíaca"),Agua);
            E.Dato(TEXT("Filamentos vecinos"),TEXT("Disposición ilustrada"),Gris);
        }else{
            Marca(E,F.Mundo(6),TEXT("Cadena ligera de ratón"),-1,-2.85,Lila);
            Marca(E,Zona,TEXT("Actina porcina"),1,2.80,Contacto);
            Marca(E,Bucle,TEXT("Sitio vacío"),-1,.60,Agua);
            E.Dato(TEXT("Criomicroscopía electrónica"),TEXT("Rigor · PDB 8EFI"),Marfil);
            E.Dato(TEXT("Complejo · resolución"),TEXT("3,4 Å"),Actina);
            E.Dato(TEXT("Bolsillo de la miosina"),TEXT("Sin nucleótido"),Agua);
        }
    }else if(Q<1.763){
        Marca(E,Bucle,TEXT("Bucle de fosfatos"),-1,1.57,Agua);
        Marca(E,A.CentroATP,Q<1.35?TEXT("ATP entrante"):TEXT("ATP unido"),1,.31,Oro);
        if(Q>1.246 && Q<1.561)Marca(E,A.Magnesio,TEXT("Magnesio"),1,3.00,Verde);
        E.Dato(TEXT("ATP con magnesio · PDB 1FMW"),TEXT("Rayos X · Dictyostelium"),Oro);
        E.Dato(TEXT("Vista comparativa"),TEXT("17 residuos homólogos"),Marfil);
        E.Dato(TEXT("Sobre el modelo humano"),TEXT("Encaje ilustrativo"),Agua);
    }else if(Q<2.057){
        Marca(E,Zona,TEXT("Sitio de actina"),1,2.82,Contacto);
        Marca(E,F.ContactoActual,TEXT("Se separa la cabeza"),-1,-.43,Agua);
        Marca(E,F.Sitio,TEXT("ATP unido"),1,-2.26,Oro);
        E.Dato(TEXT("Unión del ATP"),TEXT("Cae la afinidad"),Oro);
        E.Dato(TEXT("Entre actina y miosina"),TEXT("Separación"),Agua);
        E.Dato(TEXT("Recorrido"),TEXT("Ilustrativo"),Gris);
    }else if(Q<2.807){
        const V Base=F.Pose.Mundo(F.Proteina.Lig(21));
        Marca(E,Base,A.Partida?TEXT("ADP"):TEXT("ATP"),-1,-1.85,Lila);
        Marca(E,A.Fosfato,A.Partida?TEXT("Fosfato inorgánico"):TEXT("Último fosfato"),-1,2.49,A.Partida?Pi:Oro);
        if(Q>2.112 && Q<2.721)Marca(E,A.Magnesio,TEXT("Magnesio"),1,1.05,Verde);
        E.Dato(TEXT("Hidrólisis · esquema"),TEXT("ATP + agua"),Oro);
        E.Dato(TEXT("Productos"),TEXT("ADP y fosfato"),Pi);
        E.Dato(TEXT("Destino inmediato"),TEXT("Ambos retenidos"),Agua);
    }else if(Q<3.223){
        Marca(E,F.Sitio,TEXT("ADP y fosfato"),-1,1.10,Pi);
        Marca(E,F.Codo,TEXT("Dominio conversor"),1,.46,Rojo);
        Marca(E,F.Palanca,TEXT("Palanca preparada"),1,-3.04,Oro);
        E.Dato(TEXT("Criomicroscopía · PDB 37PY"),TEXT("Cabeza aislada · 3,2 Å"),Marfil);
        E.Dato(TEXT("Motor humano"),TEXT("Antes del tirón"),Agua);
        E.Dato(TEXT("Posición ante la actina"),TEXT("Ajuste ilustrativo"),Gris);
    }else if(Q<4.236){
        const V Tropo=M.Tropo[0][30]+V(F.Avance,0.,0.);
        if(Q>3.425 && Q<4.115)Marca(E,Tropo,TEXT("Tropomiosina"),1,3.21,Rojo);
        Marca(E,Zona,TEXT("Otro sitio de actina"),-1,1.83,Contacto);
        Marca(E,F.ContactoActual,TEXT("Miosina"),-1,-1.57,Agua);
        E.Dato(TEXT("El calcio se une a"),TEXT("Troponina C · fuera de vista"),Verde);
        E.Dato(TEXT("Efecto sobre la actina"),TEXT("Sitios accesibles"),Actina);
        E.Dato(TEXT("Aproximación"),TEXT("Recreada en 3D"),Gris);
    }else if(Q<5.212){
        Marca(E,Zona,TEXT("Actina y miosina"),-1,2.52,Contacto);
        Marca(E,F.Palanca,TEXT("Palanca"),-1,-2.85,Oro);
        if(Q<4.755)Marca(E,A.Fosfato,TEXT("Sale el fosfato"),1,.83,Pi);
        else Marca(E,V(-2.89,5.14,-1.09),TEXT("Hacia el centro"),1,2.77,Oro);
        E.Dato(TEXT("Generación de fuerza"),TEXT("Giro de la palanca"),Oro);
        E.Dato(TEXT("Línea discontinua"),TEXT("Orientación inicial"),Gris);
        E.Dato(TEXT("Entre estructuras"),TEXT("Trayectoria recreada"),Agua);
    }else if(Q<6.){
        if(Q<5.571){
            Marca(E,Zona,TEXT("Actina desplazada"),1,3.09,Contacto);
            Marca(E,F.Palanca,TEXT("Tras el tirón"),-1,-2.56,Oro);
            Marca(E,F.Sitio,TEXT("ADP retenido"),1,-1.64,Lila);
            E.Dato(TEXT("Criomicroscopía · PDB 8EFH"),TEXT("Con ADP · 3,3 Å"),Marfil);
            E.Dato(TEXT("Filamento fino"),TEXT("Hacia el centro"),Oro);
            E.Dato(TEXT("Si la carga se lo permite"),TEXT("Deslizamiento"),Agua);
        }else{
            Marca(E,F.Palanca,TEXT("Ajuste de la palanca"),-1,-2.88,Oro);
            if(Q<5.809)Marca(E,A.CentroATP,TEXT("Se libera ADP"),1,.75,Lila);
            else Marca(E,F.Sitio,TEXT("Sitio libre"),1,-.88,Agua);
            E.Dato(TEXT("Al liberar ADP · Doran y cols."),TEXT("Giro adicional de 16°"),Oro);
            E.Dato(TEXT("Comparación experimental"),TEXT("Con ADP y en rigor"),Marfil);
            E.Dato(TEXT("Última fase del tirón"),TEXT("Antes del rigor"),Gris);
        }
    }else if(Q<6.952){
        if(Q<6.67){
            if(Q<6.56)Marca(E,Bucle,TEXT("Bolsillo de unión"),-1,1.18,Agua);
            if(Q>6.096)Marca(E,A.CentroATP,TEXT("Otro ATP"),1,-.53,Oro);
        }else{
            Marca(E,Zona,TEXT("Actina"),1,2.37,Actina);
            Marca(E,F.ContactoActual,TEXT("Se suelta"),-1,.15,Agua);
            Marca(E,F.Palanca,TEXT("Palanca"),-1,-2.74,Oro);
        }
        E.Dato(TEXT("Reinicio del ciclo"),TEXT("Unión de otro ATP"),Oro);
        E.Dato(TEXT("Sin ATP disponible"),TEXT("Persiste el rigor"),Marfil);
        E.Dato(TEXT("Secuencia animada"),TEXT("Tiempo ampliado"),Agua);
    }else if(Q<8.){
        Marca(E,F.Centro,TEXT("Cabeza seguida"),-1,.16,Agua);
        if(Q>7.069)Marca(E,V(-9.71,1.01,-17.83),TEXT("Filamento grueso"),-1,-3.14,Azul);
        Marca(E,V(10.43,1.15,-1.64),TEXT("Actina compartida"),1,2.84,Actina);
        E.Dato(TEXT("Cabezas vecinas · esquema"),TEXT("Ciclos desfasados"),Agua);
        E.Dato(TEXT("Pinzas ópticas · Finer y cols."),TEXT("Una molécula"),Marfil);
        E.Dato(TEXT("Experimento isométrico"),TEXT("Pulsos medios de 3 a 4 pN"),Oro);
    }else{
        Marca(E,F.Centro,TEXT("Motor de miosina"),1,2.04,Agua);
        if(Q>8.319)Marca(E,A.CentroATP,TEXT("ATP"),1,-1.76,Oro);
        E.Dato(TEXT("Oxígeno en la mitocondria"),TEXT("Acepta electrones"),Agua);
        E.Dato(TEXT("Combustible de la miosina"),TEXT("ATP"),Oro);
        E.Dato(TEXT("Salida de ATP al citosol"),TEXT("Transporte abreviado"),Gris);
    }
}
} // namespace AstraSarcoMotor

bool AstraMotorMiosina(FAstraDibujo& E)
{
    using namespace AstraSarcoMotor;
    if(E.Id!=TEXT("m_motor"))return false;
    static const FAcervo M;
    if(!M.Valido)return false;
    const int32 CapaInicial=E.Capa;
    E.Capa=0;
    const double Q=FMath::Clamp(double(E.Frase)+E.Fase,0.,9.);
    const FAccion F(M,Q);
    const FPlano P(F);
    const FSustrato A(F);
    E.Camara(P.Centro*Unidad,P.D*Unidad,P.Azimut,P.Altitud);
    Grueso(E,F,P);
    Vecinos(E,M,F);
    ActinaF(E,M,F,P);
    Cinta(E,M,F,P);
    Quimica(E,M,F,P,A);
    Palanca(E,M,F);
    Deslizar(E,M,F);
    Respiracion(E,F);
    Regla(E,F,P);
    Leyendas(E,M,F,A);
    E.Capa=CapaInicial;
    return true;
}
