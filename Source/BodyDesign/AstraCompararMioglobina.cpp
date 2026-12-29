// Cotejo rígido de las dos mioglobinas publicadas, sin deformar las cadenas.
// 1MBO y coeficientes de validación, wwPDB y PDBe (CC0).
// AF-P02185-F1 v6, Google DeepMind y EMBL-EBI (CC BY 4.0), adaptado.
// Coordenadas, licencias y transformaciones en Datos/Astra/mioglobina_af.json.
#include "AstraDibujo.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace AstraMioComparada
{
using V=FVector;
using D=FAstraDibujo;
constexpr uint32 Azul=0x67BEEE,Dorado=0xF0AF54,Claro=0xF5F0DE,Mar=0x6FDBC6,
    Hierro=0xF5A957,Oxigeno=0xFC6653,Morado=0xBE99F1,Tenue=0xB9CBDE,Vivo=0xFFDB76;
constexpr int32 NumCA=153,NumAnillos=457;
constexpr double UnidadOriginal=.268;

static double S(double X,double A,double B)
{
    const double K=FMath::Clamp((X-A)/(B-A),0.,1.);
    return K*K*(3.-2.*K);
}
static double Ventana(double X,double A,double B,double C,double H){return S(X,A,B)*(1.-S(X,C,H));}
static double L(double A,double B,double T){return A+(B-A)*T;}
static V Mezcla(V A,V B,double T){return A+(B-A)*T;}
static double Distancia(V A,V B){return FMath::Sqrt((A-B).SizeSquared());}
static FColor Tinta(uint32 C){return AstraColor(C).ToFColor(false);}
static FString Centesimas(double X,const TCHAR* Sufijo)
{
    const int32 N=int32(100.*X+.5);
    return FString::Printf(TEXT("%d,%02d%s"),N/100,N%100,Sufijo);
}
struct FLector
{
    const TArray<uint8>& Buf;
    int32 I=0;
    bool Ok=true;
    uint8 Byte()
    {
        if(!Buf.IsValidIndex(I)){Ok=false;return 0;}
        return Buf[I++];
    }
    int32 U16(){const int32 A=Byte(),B=Byte();return A+256*B;}
    uint32 U32(){const uint32 A=uint32(U16()),B=uint32(U16());return A+(B<<16);}
    V Breve(double Multiplo)
    {
        const int32 X=int16(U16()),Y=int16(U16()),Z=int16(U16());
        return V(X,Y,Z)*Multiplo;
    }
    V Punto()
    {
        const int32 X=int32(U32()),Y=int32(U32()),Z=int32(U32());
        return V(X,Y,Z)*.000001;
    }
    void Lista(TArray<V>& Salida,int32 Cantidad)
    {
        Salida.Reserve(Cantidad);
        for(int32 I0=0;I0<Cantidad;++I0)Salida.Add(Punto());
    }
    void Enteros(TArray<uint8>& Salida,int32 Cantidad,int32 Limite)
    {
        Salida.Reserve(Cantidad);
        for(int32 I0=0;I0<Cantidad;++I0){
            const uint8 X=Byte();
            if(int32(X)>=Limite)Ok=false;
            Salida.Add(X);
        }
    }
};
struct FContorno
{
    int32 Eje=0;
    double Altura=0.;
    TArray<V> P;
};
struct FCadena
{
    TArray<V> P,U,His;
    V CA(int32 J)const{return P[J*3];}
};
struct FPar
{
    FCadena Traza[2];
    V Eje,Met,PicoMalla;
    TArray<double> Confianza;
    TArray<uint8> Ancho;
    TArray<V> Hemo,Reciproca;
    TArray<uint8> Atomo,UnionHemo,UnionHis;
    TArray<double> Amplitud;
    TArray<FContorno> Curvas;
    double Angulo=0.,Rms=0.,Ultima=0.,DistFeO=0.;
    int32 Dentro=0;
    bool Valido=false;
    FPar()
    {
        const FString Ruta=FPaths::Combine(FPaths::ProjectContentDir(),TEXT("Datos/Astra/mioglobina_af.bin"));
        TArray<uint8> Bytes;
        if(!FFileHelper::LoadFileToArray(Bytes,*Ruta)||Bytes.Num()!=47756)return;
        FLector Ar{Bytes};
        if(Ar.U32()!=0x41545341u||Ar.U32()!=0x31304D46u||Ar.U32()!=uint32(Bytes.Num()-16))return;
        const uint32 Control=Ar.U32();
        uint32 A=1,B=0;
        for(int32 J=16;J<Bytes.Num();++J){
            A+=Bytes[J];if(A>=65521u)A-=65521u;
            B+=A;if(B>=65521u)B-=65521u;
        }
        if(Control!=0x68E13806u||Control!=A+(B<<16))return;
        constexpr uint32 Dimensiones[]={153,154,457,45,52,14,14,196,2723,1510,18494,17393};
        for(uint32 N:Dimensiones)if(Ar.U32()!=N)return;
        const V Giro=Ar.Punto();
        Eje=Giro.GetSafeNormal();Angulo=FMath::Sqrt(Giro.SizeSquared());
        Met=Ar.Punto();
        if(Angulo<1.08||Angulo>1.11)return;
        Confianza.Reserve(154);
        for(int32 J=0;J<154;++J){
            const double F=.01*Ar.U16();if(F<0.||F>100.)return;
            Confianza.Add(F);
        }
        Ar.Enteros(Ancho,NumAnillos,256);
        for(auto& R:Traza){
            Ar.Lista(R.P,NumAnillos);R.U.Reserve(NumAnillos);
            for(int32 J=0;J<NumAnillos;++J)R.U.Add(Ar.Breve(1./30000.));
        }
        Ar.Lista(Hemo,45);Ar.Enteros(Atomo,45,4);Ar.Enteros(UnionHemo,104,45);
        for(auto& R:Traza)Ar.Lista(R.His,14);
        Ar.Enteros(UnionHis,28,14);
        Curvas.Reserve(196);
        int32 Puntos=0;
        double Mejor=1.e9;
        for(int32 J=0;J<196;++J){
            FContorno C;
            C.Eje=Ar.Byte();C.Altura=.01*int16(Ar.U16());
            const int32 NP=Ar.U16();
            Puntos+=NP;
            if(C.Eje>=3||NP<2||NP>512||Puntos>2723)return;
            C.P.Reserve(NP);
            for(int32 K=0;K<NP;++K){
                const V P=Ar.Breve(.001);
                C.P.Add(P);
                const double Puntaje=(P-Hemo[42]-V(1.85,1.14,2.11)).SizeSquared();
                if(Puntaje<Mejor){Mejor=Puntaje;PicoMalla=P;}
            }
            Curvas.Add(MoveTemp(C));
        }
        if(Puntos!=2723)return;
        Reciproca.Reserve(1510);Amplitud.Reserve(1510);
        for(int32 J=0;J<1510;++J)Reciproca.Add(Ar.Breve(1./75000.));
        for(int32 J=0;J<1510;++J)Amplitud.Add(double(Ar.U16()));
        if(!Ar.Ok||Ar.I!=Bytes.Num())return;
        double Sum=0.;
        for(int32 J=0;J<NumCA;++J){
            const double R2=(Traza[0].CA(J)-Traza[1].CA(J)).SizeSquared();
            if(R2<1.)++Dentro;
            Sum+=R2;
        }
        Rms=FMath::Sqrt(Sum/NumCA);
        Ultima=Distancia(Traza[0].CA(152),Traza[1].CA(152));
        DistFeO=Distancia(Hemo[42],Hemo[43]);
        Valido=Dentro==147&&FMath::Abs(Rms-.500057154)<.00001&&FMath::Abs(Ultima-2.3961321)<.00001&&
            FMath::Abs(DistFeO-1.8265095)<.00001;
    }
};

// Las coordenadas internas de ambos modelos comparten el marco de 1MBO
// en ångströms. En el eje del tiempo Q, cada unidad equivale a una frase.
struct FPlano
{
    double Q,Dst,Unidad,Yaw,Pitch,Giro,CosG,SenG;
    double Hilos,Abre,Par,Detalle,FinalCadena,Alfas,MetVisible;
    V Ojo,Derecha,Arriba,Centro,Eje,Traslado[2];
    explicit FPlano(const FPar& Datos,double Tiempo):Q(Tiempo)
    {
        const V O(0.,0.,0.),Fe=Datos.Hemo[42];
        const V Final=Mezcla(Datos.Traza[0].CA(152),Datos.Traza[1].CA(152),.5);
        const V Extremo=Final+V(.72,-1.12,.64);
        struct FClave {double T;V Foco;double Dist,Az,El,Separa,Panel;};
        const FClave Claves[]={
            {0.,O,43./UnidadOriginal,-110.+22.*FMath::Sin(.8*16.),12.+8.*FMath::Sin(.82*16.),0.,0.},
            {.163,Fe*.16,137.,-111.,11.,0.,0.},
            {.435,Fe,72.,-131.,8.,0.,6.88},
            {.623,Fe,56.,-146.,3.,0.,7.72},
            {.796,Fe,53.,-154.,-2.,0.,7.69},
            {1.005,Fe*.52,130.,-161.,3.,2.81,.0},
            {1.241,O,185.,-182.,9.,27.92,.0},
            {1.512,O,178.,-213.,14.,27.49,.0},
            {1.860,V(0.,-2.,2.57),163.,-241.,19.,26.91,.0},
            {2.133,V(0.,-1.,1.44),169.,-256.,16.,27.5,.0},
            {2.460,O,175.,-272.,7.,24.91,.0},
            {2.929,O,145.,-286.,-8.,0.,.0},
            {3.181,O,137.,-298.,-12.,0.,.0},
            {3.417,Extremo*.62,91.,-308.,-17.,0.,.0},
            {3.679,Extremo,41.,-299.,-8.,0.,.0},
            {3.883,Extremo,30.,-285.,-14.,0.,.0},
            {4.006,Extremo*.91,50.,-269.,-11.,0.,.0},
            {4.192,Fe*.34,136.,-244.,-6.,19.6,.0},
            {4.388,Fe,89.,-216.,4.,13.33,.0},
            {4.666,Fe,59.,-184.,12.,9.40,.0},
            {4.878,Fe,55.,-156.,9.,8.85,.0},
            {5.107,Fe*.89,89.,-137.,8.,14.06,.0},
            {5.357,Fe*.07,176.,-124.,10.,27.34,.0},
            {5.739,O,159.,-105.,14.,0.,.0},
            {6.,O,43./UnidadOriginal,-110.+22.*FMath::Sin(.8*17.),12.+8.*FMath::Sin(.82*17.),0.,0.}
        };
        constexpr int32 Cant=int32(sizeof(Claves)/sizeof(Claves[0]));
        int32 I=1;while(I<Cant-1&&Q>Claves[I].T)++I;
        const FClave& A=Claves[I-1];const FClave& B=Claves[I];
        const double K=S(Q,A.T,B.T);
        Dst=FMath::Exp(L(FMath::Loge(A.Dist),FMath::Loge(B.Dist),K));
        Unidad=FMath::Max(UnidadOriginal,39./Dst);
        Centro=Mezcla(A.Foco,B.Foco,K);
        Yaw=L(A.Az,B.Az,K);Pitch=L(A.El,B.El,K);
        const double Y=FMath::DegreesToRadians(Yaw),P=FMath::DegreesToRadians(Pitch);
        Ojo=V(-FMath::Cos(Y)*FMath::Cos(P),-FMath::Sin(Y)*FMath::Cos(P),FMath::Sin(P));
        Derecha=V(-FMath::Sin(Y),FMath::Cos(Y),0.);
        Arriba=(Derecha^Ojo).GetSafeNormal();
        const double Sep=L(A.Separa,B.Separa,K);
        Traslado[0]=Derecha*(L(A.Panel,B.Panel,K)-Sep);
        Traslado[1]=Derecha*Sep;
        Eje=Datos.Eje;
        Giro=Datos.Angulo*(1.-S(Q,2.012,2.623));
        CosG=FMath::Cos(Giro);SenG=FMath::Sin(Giro);
        Hilos=Ventana(Q,.218,.503,.838,.995);
        Abre=Ventana(Q,.179,.437,.859,1.145);
        Par=Ventana(Q,1.015,1.295,5.706,5.971);
        Detalle=Ventana(Q,4.151,4.475,4.978,5.313);
        FinalCadena=Ventana(Q,3.199,3.588,3.958,4.179);
        Alfas=Ventana(Q,1.996,2.677,3.978,4.317)+.84*Ventana(Q,5.312,5.606,5.76,5.975);
        MetVisible=Ventana(Q,1.044,1.398,1.841,2.097);
    }
    V Rota(int32 Lado,V P)const
    {
        if(!Lado||Giro<.000001)return P;
        return P*CosG+(Eje^P)*SenG+Eje*(V::DotProduct(Eje,P)*(1.-CosG));
    }
    V Pos(int32 Lado,V P)const{return Rota(Lado,P)+Traslado[Lado];}
    V Salida(int32 Lado,V P)const{return Pos(Lado,P)*Unidad;}
};

static void Bola(D& E,const FPlano& F,V O,double R,uint32 RGB,int32 N=9)
{
    if(R>.002)E.Bola(O*F.Unidad,V(R,R,R)*F.Unidad,RGB,FRotator::ZeroRotator,N);
}
static void Linea(D& E,const FPlano& F,V A,V B,double R,uint32 RGB,int32 N=7)
{
    if(R>.002&&(B-A).SizeSquared()>.00001)E.Tubo({A*F.Unidad,B*F.Unidad},R*F.Unidad,RGB,N);
}
static void Marca(D& E,const FPlano& F,V O,const TCHAR* Texto,int32 Lado,double Z,uint32 RGB)
{
    E.Rotulo(O*F.Unidad,Texto,Lado,Z,RGB);
}
// Recortes de visualización. Se retira la parte anterior para ver el hemo.
// En el último extremo se aísla la cadena C-terminal de cada modelo.
static double Recorte(const FPar& Datos,const FPlano& F,int32 J,int32 Residuo,V P)
{
    double K=J?F.Par:1.;
    if(F.FinalCadena>.0001)K*=1.-F.FinalCadena*(1.-S(double(Residuo),141.,146.));
    const double Apertura=F.Abre+F.Detalle;
    if(Apertura>.0001){
        const V R=P-Datos.Hemo[42];
        const double H=V::DotProduct(R,F.Ojo);
        const double Lado=(R-F.Ojo*H).SizeSquared();
        const double Fondo=(1.-S(R.SizeSquared(),49.,116.))*
            (1.-S(H,-2.1,-.3)*(1.-S(Lado,27.,48.)));
        K*=L(1.,Fondo,Apertura);
    }
    return K;
}
static void Cinta(D& E,const FPar& Datos,const FPlano& F,int32 J)
{
    if(J&&F.Par<.002)return;
    const FCadena& R=Datos.Traza[J];
    const bool Original=!J&&(F.Q<.008||F.Q>5.996);
    const double Estilo=Ventana(F.Q,.004,.293,5.731,5.994);
    if(Original){
        TArray<V> Ruta;
        Ruta.Reserve(NumAnillos);
        for(const auto& P:R.P)Ruta.Add(F.Salida(J,P));
        E.Tubo(Ruta,.259,0x62ABC7,8);
    }else{
        constexpr int32 N=8;
        constexpr double T=.7071067811865475;
        constexpr double H[N]={1.,T,0.,-T,-1.,-T,0.,T};
        constexpr double Z[N]={0.,T,1.,T,0.,-T,-1.,-T};
        auto& G=E.Piel[0];
        auto Tapa=[&](int32 Base,bool Primera){
            for(int32 I=1;I<N-1;++I)G.Cara(Base,Base+I+(Primera?1:0),Base+I+(Primera?0:1));
        };
        const FColor Color=Tinta(J?Dorado:Azul);
        const FColor Cerca=Tinta(J?0xFFCB72:0x91E2FF);
        int32 Prev=-1;
        for(int32 I=0;I<NumAnillos;++I){
            const V& O=R.P[I];
            const double K=Recorte(Datos,F,J,I/3,O);
            if(K<.027){
                if(Prev>=0){Tapa(Prev,false);Prev=-1;}
                continue;
            }
            const double P=Datos.Ancho[I]/255.;
            const double W=K*L(L(.259/UnidadOriginal,L(.41,1.12,P),Estilo),.108,F.Alfas);
            const double Alt=K*L(L(.259/UnidadOriginal,L(.41,.247,P),Estilo),.108,F.Alfas);
            const V Eje=F.Rota(J,(R.P[FMath::Min(I+1,NumAnillos-1)]-R.P[FMath::Max(I-1,0)]).GetSafeNormal());
            const V Bruto=F.Rota(J,R.U[I]);
            const V U=(Bruto-Eje*V::DotProduct(Bruto,Eje)).GetSafeNormal(),Vt=(Eje^U).GetSafeNormal();
            const V Local=F.Pos(J,O);
            const int32 Base=G.V.Num();
            for(int32 K0=0;K0<N;++K0){
                const V Normal=(U*(H[K0]*Alt)+Vt*(Z[K0]*W)).GetSafeNormal();
                const V X=Local+U*(H[K0]*W)+Vt*(Z[K0]*Alt);
                G.Vertice(X*F.Unidad,Normal,(I>=3*147&&F.FinalCadena>.45)?Cerca:Color);
            }
            if(Prev<0)Tapa(Base,true);
            else for(int32 M0=0;M0<N;++M0){
                const int32 Sig=(M0+1)%N;
                G.Cara(Prev+M0,Prev+Sig,Base+Sig);G.Cara(Prev+M0,Base+Sig,Base+M0);
            }
            Prev=Base;
        }
        if(Prev>=0)Tapa(Prev,false);
    }
    // Cuando se mide la separación se usan los 153 carbonos alfa
    // originales. Los puntos de la curva intermedia no entran en el ajuste.
    for(int32 I=0;I<NumCA;++I){
        const double RadioBase=(!J&&(I%3==0))?(.259/UnidadOriginal)*(1.-Estilo):0.;
        const double K=Recorte(Datos,F,J,I,R.CA(I));
        const double Radio=K*(RadioBase+F.Alfas*(I==152?.302:.198));
        if(Radio<.005)continue;
        const uint32 RGB=RadioBase>.0?0xAADEE5:(J?0xFFC564:0x87D9FC);
        Bola(E,F,F.Pos(J,R.CA(I)),Radio,RGB,I==152?14:7);
    }
    if(J&&F.MetVisible>.005){
        const V A=F.Pos(1,Datos.Met),B=F.Pos(1,R.CA(0));
        Bola(E,F,A,.913*F.MetVisible,Morado,13);
        Linea(E,F,A,B,.304*F.MetVisible,Morado,9);
    }
}
static void Sitio(D& E,const FPar& Datos,const FPlano& F)
{
    const double Q=F.Q;
    const double Presencia=1.-Ventana(Q,1.957,2.373,3.962,4.192);
    const double Zoom=F.Abre+F.Detalle;
    const double Estilo=Ventana(Q,.01,.235,5.745,5.993);
    if(Presencia>.004){
        // Solo el cristal incluye HEM 155 y OXY 555. O1 es el átomo de O₂
        // más próximo al hierro. Su posición se mantiene intacta.
        const double Ancho=L(.07/UnidadOriginal,.101,Zoom)*Presencia;
        for(int32 I=0;I<104;I+=2){
            const int32 A=Datos.UnionHemo[I],B=Datos.UnionHemo[I+1];
            const bool Extra=A>=42 || B>=42;
            const double H=Extra?Estilo:1.;
            const uint32 RGB=(A>=43||B>=43)?0xECA391:Extra?0xE6BE86:0xBC6455;
            Linea(E,F,F.Pos(0,Datos.Hemo[A]),F.Pos(0,Datos.Hemo[B]),Ancho*H,RGB,6);
        }
        constexpr uint32 Colores[]={0xBE685A,0x8094F3,0xEA6455,Hierro};
        for(int32 I=0;I<45;++I){
            const int32 Elemento=Datos.Atomo[I];
            const double Radio=I==42?L(.31/UnidadOriginal,.584,Zoom):(I>42?L(.197/UnidadOriginal,.391,Zoom):L(.126/UnidadOriginal,.224,Zoom));
            const uint32 Color=I>=43?Oxigeno:(I<42&&Estilo<.5?0xC35448:Colores[Elemento]);
            Bola(E,F,F.Pos(0,Datos.Hemo[I]),Radio*Presencia,Color,I==42?17:(I>42?11:8));
        }
    }
    if(Zoom<.015)return;
    for(int32 J=0;J<2;++J){
        const FCadena& R=Datos.Traza[J];
        const double K=Zoom*(J?F.Par:1.);
        if(K<.01)continue;
        const uint32 Base=J?0xE2A35A:0x61B6D9;
        for(int32 I=0;I<14;++I){
            const V O=F.Pos(J,R.His[I]);
            const bool N=(I%7==3||I%7==6);
            Bola(E,F,O,(N?.292:.227)*K,N?0x8D94F9:Base,9);
        }
        for(int32 I=0;I<28;I+=2){
            const int32 A=Datos.UnionHis[I],B=Datos.UnionHis[I+1];
            Linea(E,F,F.Pos(J,R.His[A]),F.Pos(J,R.His[B]),.111*K,Base);
        }
        if(!J)Linea(E,F,F.Pos(0,R.His[13]),F.Pos(0,Datos.Hemo[42]),.077*K,Hierro);
    }
}
static void Pares(D& E,const FPar& Datos,const FPlano& F)
{
    const double K=Ventana(F.Q,2.324,2.525,2.815,2.934);
    if(K>.01){
        for(int32 I:{0,31,63,92,121,149}){
            const V A=F.Pos(0,Datos.Traza[0].CA(I));
            const V B=F.Pos(1,Datos.Traza[1].CA(I));
            for(int32 J=0;J<13;++J){
                const double T=J/13.;
                Linea(E,F,Mezcla(A,B,T),Mezcla(A,B,T+.039),.058*K,0x92A8B8,5);
            }
            Bola(E,F,A,.43*K,Azul,9);Bola(E,F,B,.43*K,Dorado,9);
        }
    }
    const double Cerca=Ventana(F.Q,3.288,3.622,3.913,4.005);
    if(Cerca<.01)return;
    // El intervalo no se agranda artificialmente, solo se acerca la cámara.
    const V A=F.Pos(0,Datos.Traza[0].CA(152)),B=F.Pos(1,Datos.Traza[1].CA(152));
    for(int32 J=0;J<6;++J){
        const double T=.13+.126*J;
        Linea(E,F,Mezcla(A,B,T),Mezcla(A,B,T+.076),.037*Cerca,Claro);
    }
    const double Escala=Ventana(F.Q,3.471,3.658,3.916,3.986);
    if(Escala>.006){
        const V Medio=(A+B)*.5;
        const double Altura=V::DotProduct(Medio-F.Centro,F.Ojo);
        const V O=F.Centro+F.Ojo*Altura+F.Derecha*(.126*F.Dst)-F.Arriba*(.075*F.Dst);
        const V P=O-F.Derecha*.5,R=O+F.Derecha*.5;
        const double Ancho=.00092*F.Dst*Escala;
        Linea(E,F,P,R,Ancho,Claro);
        const V Tope=F.Arriba*(Ancho*4.01);
        Linea(E,F,P-Tope,P+Tope,Ancho,Claro);
        Linea(E,F,R-Tope,R+Tope,Ancho,Claro);
        if(Escala>.48)Marca(E,F,O,TEXT("1 Å"),1,-3.54,Claro);
    }
}

struct FBaseReciproca
{
    V O,X,Y,Z;
    explicit FBaseReciproca(const FPlano& F)
    {
        O=F.Centro-F.Derecha*8.32+F.Arriba*.51;
        const double G=.48-.81*S(F.Q,.289,.94);
        X=F.Derecha*FMath::Cos(G)+F.Ojo*FMath::Sin(G);
        Y=F.Ojo*FMath::Cos(G)-F.Derecha*FMath::Sin(G);
        Z=F.Arriba;
    }
    V Punto(V P)const{return O+(X*P.X+Y*P.Y+Z*P.Z)*16.62;}
};
// Espacio recíproco en una escala propia a la izquierda. Los 1.510
// glifos corresponden a las amplitudes F observadas de dos niveles de k.
// El tamaño y el brillo orientan la vista. No se simula una placa fotográfica.
static void Reflexiones(D& E,const FPar& Datos,const FPlano& F)
{
    const double K=Ventana(F.Q,.269,.423,.797,.954);
    if(K<.009)return;
    const FBaseReciproca R0(F);
    const V Dir[6]={R0.X,R0.Y,-R0.X,-R0.Y,R0.Z,-R0.Z};
    auto& M=E.Piel[0];
    for(int32 J=0;J<Datos.Reciproca.Num();++J){
        const V& P=Datos.Reciproca[J];
        const double Intensidad=FMath::Sqrt(Datos.Amplitud[J]/9968.);
        const FColor RGB=Tinta(Intensidad>.72?0xFFE3A4:Intensidad>.50?0xABE2F3:Intensidad>.32?0x71B9D3:0x4276A0);
        const V Punto=R0.Punto(P);
        const double R=(.024+.096*Intensidad)*K;
        const int32 Base=M.V.Num();
        for(const auto& N:Dir)M.Vertice((Punto+N*R)*F.Unidad,N,RGB);
        for(int32 L0=0;L0<4;++L0){
            const int32 A=Base+L0,B=Base+(L0+1)%4;
            M.Cara(A,B,Base+4);M.Cara(B,A,Base+5);
        }
    }
}
// El enrejado se obtuvo al cortar el mapa 2Fo−Fc a 1,5 sigma con
// tres familias de planos. Las coordenadas proceden del mapa, no de
// una envolvente artificial construida alrededor de los átomos.
static void Densidad(D& E,const FPar& Datos,const FPlano& F)
{
    if(F.Hilos<.008)return;
    constexpr uint32 Color[]={0x66C9C5,0x76B8D1,0x65A7C4};
    for(const auto& C:Datos.Curvas){
        const double Cota=(C.Altura+5.4)/10.8;
        const double K=F.Hilos*S(F.Q,.235+.196*Cota,.322+.196*Cota);
        if(K<.037)continue;
        TArray<V> P;P.Reserve(C.P.Num());
        for(const auto& X:C.P)P.Add(F.Salida(0,X));
        E.Tubo(P,.0217*K*F.Unidad,Color[C.Eje],4);
    }
}
static void Texto(D& E,const FPar& Datos,const FPlano& F)
{
    const double Q=F.Q;
    const auto& X=Datos.Traza[0];
    const auto& A=Datos.Traza[1];
    const V Fe=F.Pos(0,Datos.Hemo[42]);
    if(Q<.372){
        Marca(E,F,Fe,TEXT("Hierro del hemo"),1,1.74,Hierro);
        if(Q<.24)Marca(E,F,F.Pos(0,X.CA(18)),TEXT("Mioglobina"),-1,2.66,Azul);
        E.Dato(TEXT("Cachalote"),TEXT("Cadena madura"),Azul);
        E.Dato(TEXT("Cristalografía de rayos X"),TEXT("1MBO · 1,6 Å"),Claro);
        E.Dato(TEXT("Unión de oxígeno"),TEXT("Hemo con hierro"),Hierro);
    }else if(Q<.909){
        // La línea termina en la reflexión observada (−3,0,11).
        Marca(E,F,FBaseReciproca(F).Punto(Datos.Reciproca[643]),TEXT("Amplitudes observadas"),-1,1.23,Azul);
        Marca(E,F,F.Pos(0,Datos.PicoMalla),TEXT("Densidad electrónica"),1,2.50,Mar);
        Marca(E,F,Fe,TEXT("Hierro"),1,-1.08,Hierro);
        E.Dato(TEXT("Dos capas de difracción"),TEXT("1.510 reflexiones"),Azul);
        E.Dato(TEXT("Mapa local de 1MBO"),TEXT("2Fo−Fc · 1,5 σ"),Mar);
        E.Dato(TEXT("Cálculo de las fases"),TEXT("Depende del modelo"),Claro);
    }else if(Q<2.265){
        Marca(E,F,F.Pos(0,X.CA(87)),TEXT("Cristal · 1MBO"),-1,1.91,Azul);
        if(Q>1.184)Marca(E,F,F.Pos(1,A.CA(143)),TEXT("AlphaFold 2"),1,-1.91,Dorado);
        if(Q>1.431&&Q<1.985)Marca(E,F,F.Pos(1,Datos.Met),TEXT("Metionina 1"),1,2.49,Morado);
        E.Dato(TEXT("UniProt · P02185"),TEXT("Mioglobina de cachalote"),Azul);
        E.Dato(TEXT("AlphaFold DB · CC BY 4.0"),TEXT("AF-P02185-F1 · v6"),Dorado);
        E.Dato(TEXT("Cadena madura"),TEXT("Se excluye Met 1"),Morado);
    }else if(Q<3.415){
        Marca(E,F,F.Pos(0,X.CA(147)),TEXT("Cristal"),-1,2.43,Azul);
        Marca(E,F,F.Pos(1,A.CA(139)),TEXT("Predicción"),1,-1.91,Dorado);
        if(Q<2.914){
            E.Dato(TEXT("Ajuste rígido"),TEXT("Giro y traslación"),Claro);
            E.Dato(TEXT("153 pares de carbonos alfa"),TEXT("Cristal · 1 a 153"),Azul);
            E.Dato(TEXT("Metionina excluida"),TEXT("AlphaFold · 2 a 154"),Dorado);
        }else{
            E.Dato(TEXT("Ajuste de 153 pares"),TEXT("Carbonos alfa"),Claro);
            E.Dato(TEXT("RMSD · distancia global"),Centesimas(Datos.Rms,TEXT(" Å")),Mar);
            E.Dato(TEXT("A menos de 1 Å"),FString::Printf(TEXT("%d de 153 pares"),Datos.Dentro),Dorado);
        }
    }else if(Q<4.006){
        Marca(E,F,F.Pos(0,X.CA(152)),TEXT("Glicina 153 · cristal"),1,1.82,Azul);
        Marca(E,F,F.Pos(1,A.CA(152)),TEXT("Glicina 154 · predicción"),-1,-1.89,Dorado);
        E.Dato(TEXT("RMSD · 153 pares"),Centesimas(Datos.Rms,TEXT(" Å")),Mar);
        E.Dato(TEXT("Distancia del último par"),Centesimas(Datos.Ultima,TEXT(" Å")),Claro);
        E.Dato(TEXT("pLDDT · confianza local"),Centesimas(Datos.Confianza[153],TEXT(" / 100")),Dorado);
    }else if(Q<5.178){
        if(Q>4.133)Marca(E,F,Fe,TEXT("Hierro del hemo"),-1,1.93,Hierro);
        if(Q>4.269)Marca(E,F,F.Pos(0,Datos.Hemo[44]),TEXT("Oxígeno unido"),-1,-1.68,Oxigeno);
        if(Q>4.208)Marca(E,F,F.Pos(1,A.His[6]),TEXT("Histidina 65"),1,-1.82,Dorado);
        if(Q>4.329)Marca(E,F,F.Pos(1,A.His[13]),TEXT("Histidina 94"),1,1.87,Dorado);
        E.Dato(TEXT("1MBO · cristal"),TEXT("Hemo y oxígeno"),Azul);
        E.Dato(TEXT("Hierro al oxígeno más cercano"),Centesimas(Datos.DistFeO,TEXT(" Å")),Claro);
        E.Dato(TEXT("Predicción de la cadena"),TEXT("Sin hemo ni oxígeno"),Dorado);
    }else{
        Marca(E,F,F.Pos(0,X.CA(65)),TEXT("Cristal · 1MBO"),-1,1.78,Azul);
        if(Q<5.862)Marca(E,F,F.Pos(1,A.CA(62)),TEXT("AlphaFold 2"),1,-1.71,Dorado);
        E.Dato(TEXT("Primera publicación de 1MBO"),TEXT("1982"),Azul);
        E.Dato(TEXT("Durante el entrenamiento"),TEXT("Posible exposición"),Dorado);
        E.Dato(TEXT("Límite de la comparación"),Q<5.65?TEXT("Sin prueba independiente"):TEXT("Sin trayectoria térmica"),Claro);
    }
}
} // namespace AstraMioComparada

bool AstraCompararMioglobina(FAstraDibujo& E,double U)
{
    using namespace AstraMioComparada;
    if(E.Id!=TEXT("k_pliegue"))return false;
    static const FPar Datos;
    if(!Datos.Valido)return false;
    const FPlano F(Datos,6.*FMath::Clamp(U,0.,1.));
    const int32 CapaInicial=E.Capa;
    E.Capa=0;
    E.Camara(F.Centro*F.Unidad,F.Dst*F.Unidad,F.Yaw,F.Pitch);
    Cinta(E,Datos,F,0);
    Cinta(E,Datos,F,1);
    Sitio(E,Datos,F);
    Reflexiones(E,Datos,F);
    Densidad(E,Datos,F);
    Pares(E,Datos,F);
    Texto(E,Datos,F);
    E.Capa=CapaInicial;
    return true;
}
