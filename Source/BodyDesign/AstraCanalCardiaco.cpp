// Anatomy Astra · Miocardio ventricular y acoplamiento excitación-contracción.
// Referencias humanas en origenes/auditoria.json. El ensamblaje local de ambas
// estructuras y la deformación de la fibra son representaciones didácticas.
#include "AstraCanalCardiaco.h"

namespace AstraCanalCardiaco
{
namespace DetalleCanal
{
#include "AstraCardiacoDatos.inl"
using namespace PoroCardiaco;
using V=FVector;
using C=FColor;
using M=FAstraPiel;
static constexpr double Pi=3.14159265358979323846264338;
static double Sen(double X){return FMath::Sin(X);}
static double Cos(double X){return FMath::Cos(X);}
static V Unitario(V X){return X.GetSafeNormal();}
static V Interp(V A,V B,double K){return A+(B-A)*K;}
static double Limita(double K){return FMath::Clamp(K,0.,1.);}
static double Paso(double A,double B,double X)
{
    const double K=Limita((X-A)/(B-A));
    return K*K*(3.-2.*K);
}
static uint8 Canal(double X){return uint8(FMath::Clamp(X+.5,0.,255.));}
static C Tinta(uint32 X){return AstraColor(X).ToFColor(false);}
static C Tono(C Color,double K){return C(Canal(Color.R*K),Canal(Color.G*K),Canal(Color.B*K),255);}
static C Mezcla(C A,C B,double K)
{
    K=Limita(K);
    return C(Canal(A.R+(B.R-A.R)*K),Canal(A.G+(B.G-A.G)*K),Canal(A.B+(B.B-A.B)*K),255);
}
static double Cuadrado(double X){return X*X;}
static double Raiz(double X){return FMath::Sqrt(FMath::Max(X,0.));}
static double Carrera(double T,double A,double B)
{
    return T>A&&T<B?Cuadrado(Sen(Pi*(T-A)/(B-A))):0.;
}
template<class TPunto> static V EnNm(const TPunto& P){return V(P.X,P.Y,P.Z)*.001;}
static V Ca(int32 I){return EnNm(Nodos[I]);}
static V Parche(){return V(0.,7.8,-.200);}
static V DeNm(V Q){return Parche()+Q*.001;}
static void Cara(M& G,int32 A,int32 B,int32 D)
{
    const V Normal=(G.V[B]-G.V[A])^(G.V[D]-G.V[A]);
    if(V::DotProduct(Normal,G.N[A]+G.N[B]+G.N[D])<0.)G.Cara(A,D,B);
    else G.Cara(A,B,D);
}
static void Une(M& G,int32 Desde,int32 Hasta,int32 L)
{
    for(int32 J=0;J<L;++J){
        const int32 K=(J+1)%L;
        Cara(G,Desde+J,Desde+K,Hasta+K);
        Cara(G,Desde+J,Hasta+K,Hasta+J);
    }
}
static void Esfera(M& G,V P,V R,C Mat,int32 L,int32 H,double Fase=0.,double Ruido=0.)
{
    const int32 Sur=G.V.Num();
    G.Vertice(P-V(0.,0.,R.Z),V(0.,0.,-1.),Tono(Mat,.76));
    for(int32 I=1;I<H;++I){
        const double T=Pi*(double(I)/H-.5),U=Cos(T),Z=Sen(T);
        const int32 B=G.V.Num();
        for(int32 J=0;J<L;++J){
            const double A=2.*Pi*J/L,X=Cos(A)*U,Y=Sen(A)*U;
            const double K=1.+Ruido*Sen(3.*A+2.*T+Fase)*U;
            const V Q=P+V(R.X*X*K,R.Y*Y*K,R.Z*Z);
            const V N=Unitario(V(X/R.X,Y/R.Y,Z/R.Z));
            G.Vertice(Q,N,Tono(Mat,(.92+.14*Z+.064*Y)*K));
        }
        if(I==1)for(int32 J=0;J<L;++J)Cara(G,Sur,B+(J+1)%L,B+J);
        else Une(G,B-L,B,L);
    }
    const int32 Norte=G.V.Num();
    G.Vertice(P+V(0.,0.,R.Z),V(0.,0.,1.),Tono(Mat,1.10));
    for(int32 J=0;J<L;++J)Cara(G,Norte,Norte-L+J,Norte-L+(J+1)%L);
}
static void Bola(M& G,V P,double R,C Mat,int32 L=8)
{
    Esfera(G,P,V(R,R,R),Mat,L,FMath::Max(3,L/2));
}
static void TramoRecto(M& G,V A,V B,double R,C Mat,int32 L)
{
    const V T=Unitario(B-A);
    const V U=Unitario(T^(FMath::Abs(T.Z)>.72?V(0.,1.,0.):V(0.,0.,1.)));
    const V W=T^U;
    const int32 Ini=G.V.Num();
    for(int32 J=0;J<2;++J){
        const V P=J?B:A;
        for(int32 I=0;I<L;++I){
            const double F=2.*Pi*I/L;
            const V N=U*Cos(F)+W*Sen(F);
            G.Vertice(P+N*R,N,Mat);
        }
    }
    Une(G,Ini,Ini+L,L);
}
// Tramo de revolución sobre secciones ortogonales a la dirección local.
// Las dos bases se cierran únicamente para segmentos expuestos al corte.
template<typename TPos,typename TRad,typename TMat>
static void Rama(M& G,TPos Punto,TRad Radio,TMat Color,int32 N,int32 L,bool Tapas=false)
{
    V U(0.,0.,1.);
    int32 Prev=-1;
    for(int32 I=0;I<=N;++I){
        const double T=double(I)/N;
        const V A=Punto(T);
        const V D=Unitario(Punto(FMath::Min(1.,T+.28/N))-Punto(FMath::Max(0.,T-.28/N)));
        U-=D*V::DotProduct(U,D);
        if(!U.Normalize())U=Unitario(D^(FMath::Abs(D.Z)<.9?V(0.,0.,1.):V(0.,1.,0.)));
        const V W=D^U;
        const double R=Radio(T);
        const C Mat=Color(T);
        const int32 Base=G.V.Num();
        for(int32 J=0;J<L;++J){
            const double F=2.*Pi*J/L;
            const V Aro=U*Cos(F)+W*Sen(F);
            G.Vertice(A+Aro*R,Aro,Tono(Mat,.94+.13*Aro.Z+.055*Aro.Y));
        }
        if(Prev>=0)Une(G,Prev,Base,L);
        Prev=Base;
        if(Tapas&&(I==0||I==N)){
            const int32 K=G.V.Num();
            G.Vertice(A,I?D:-D,Tono(Mat,.73));
            for(int32 J=0;J<L;++J)Cara(G,K,Base+J,Base+(J+1)%L);
        }
    }
}
// Geometría molecular en nanómetros. La bicapa sigue una sección cilíndrica
// de radio medio 200 nm. La cara citosólica del RS dista 15 nm de la del T.
static constexpr double RadioT=200.,RadioRS=219.;
static double ZPared(double X,bool RS){return RadioT-Raiz(Cuadrado(RS?RadioRS:RadioT)-X*X);}
struct FPostura
{
    V Base;
    double S,K;
    explicit FPostura(double X):Base(X,0.,ZPared(X,true)),S(X/RadioRS),K(Raiz(1.-S*S)){}
    V Gira(V Q)const{return V(Q.X*K-Q.Z*S,Q.Y,Q.X*S+Q.Z*K);}
    V Pos(V Q)const{return Base+Gira(Q);}
};

// Envolvente de lectura calculada a partir de posiciones atómicas, no densidad EM.
// En 7UA5 se usa un campo sobre los Cα del tetrámero por la escala de la díada.
static V PosicionPm(int32 I)
{
    const auto& A=Pesados[I];
    return V(double(A.X)*.001,double(A.Y)*.001,double(A.Z)*.001);
}
struct FCelda
{
    double D=0.;
    V Normal=V(0.,0.,0.);
    int32 Indice=-1;
};
static void Volumen(M& G,const FGrupo& Grupo)
{
    const bool RyR=Grupo.Cadena==3;
    const double H=RyR?.79:Grupo.Cadena==0?.324:.317;
    const double Radio=RyR?1.09:.545,Umbral=RyR?1.31:1.10;
    const double R2=Radio*Radio;
    V Minimo=PosicionPm(Grupo.Primero),Maximo=Minimo;
    for(int32 I=Grupo.Primero+1;I<Grupo.Fin;++I){
        const V P=PosicionPm(I);
        Minimo=V(FMath::Min(Minimo.X,P.X),FMath::Min(Minimo.Y,P.Y),FMath::Min(Minimo.Z,P.Z));
        Maximo=V(FMath::Max(Maximo.X,P.X),FMath::Max(Maximo.Y,P.Y),FMath::Max(Maximo.Z,P.Z));
    }
    const double Margen=Radio+H*1.5;
    Minimo-=V(Margen,Margen,Margen);Maximo+=V(Margen,Margen,Margen);
    const V Dim=Maximo-Minimo;
    const int32 NX=2+FMath::FloorToInt(Dim.X/H),NY=2+FMath::FloorToInt(Dim.Y/H),NZ=2+FMath::FloorToInt(Dim.Z/H);
    const int32 Plano=NX*NY,Total=Plano*NZ;
    TArray<FCelda> Campo;
    Campo.Reserve(Total);
    for(int32 Id=0;Id<Total;++Id)Campo.Add(FCelda{});
    auto Indice=[&](int32 X,int32 Y,int32 Z){return X+NX*Y+Plano*Z;};
    auto Pos=[&](int32 X,int32 Y,int32 Z){return Minimo+V(double(X),double(Y),double(Z))*H;};
    const int32 Talla=1+FMath::FloorToInt(Radio/H);
    for(int32 I=Grupo.Primero;I<Grupo.Fin;++I){
        const V Q=PosicionPm(I),Local=(Q-Minimo)*(1./H);
        const int32 X0=FMath::FloorToInt(Local.X),Y0=FMath::FloorToInt(Local.Y),Z0=FMath::FloorToInt(Local.Z);
        for(int32 Z=Z0-Talla;Z<=Z0+Talla;++Z){
            for(int32 Y=Y0-Talla;Y<=Y0+Talla;++Y){
                for(int32 X=X0-Talla;X<=X0+Talla;++X){
                    const V D=Pos(X,Y,Z)-Q;
                    const double U=1.-D.SizeSquared()/R2;
                    if(U<=0.)continue;
                    FCelda& F=Campo[Indice(X,Y,Z)];
                    F.D+=U*U*U;
                    F.Normal+=D*(U*U);
                }
            }
        }
    }
    const int32 Esquinas[]={0,1,NX,NX+1,Plano,Plano+1,Plano+NX,Plano+NX+1};
    const V Salto[]={V(0.,0.,0.),V(H,0.,0.),V(0.,H,0.),V(H,H,0.),
                     V(0.,0.,H),V(H,0.,H),V(0.,H,H),V(H,H,H)};
    const uint32 Paleta[]={0x309FAA,0x8AC69B,0xBC7894,0xD57046};
    const C Base=Tinta(Paleta[Grupo.Cadena]);
    // Un vértice por celda cruzada. La posición es el promedio de intersecciones
    // con sus aristas y la normal sigue el gradiente del campo continuo.
    for(int32 Z=0;Z<NZ-1;++Z)for(int32 Y=0;Y<NY-1;++Y)for(int32 X=0;X<NX-1;++X){
        const int32 Id=Indice(X,Y,Z);
        int32 Mascara=0;
        for(int32 K=0;K<8;++K)if(Campo[Id+Esquinas[K]].D>=Umbral)Mascara|=1<<K;
        if(Mascara==0||Mascara==255)continue;
        V Centro(0.,0.,0.),N(0.,0.,0.);
        int32 Cuenta=0;
        for(int32 K=0;K<8;++K)for(int32 J=1;J<=4;J*=2){
            if((K&J)!=0)continue;
            const int32 S=K+J;
            const FCelda& A=Campo[Id+Esquinas[K]];
            const FCelda& B=Campo[Id+Esquinas[S]];
            if((A.D>=Umbral)==(B.D>=Umbral))continue;
            const double T=(Umbral-A.D)/(B.D-A.D);
            Centro+=Interp(Salto[K],Salto[S],T);
            N+=Interp(A.Normal,B.Normal,T);
            ++Cuenta;
        }
        const V P=Pos(X,Y,Z)+Centro*(1./double(Cuenta));
        if(!N.Normalize())N=Unitario(P-(Minimo+Maximo)*.5);
        const double Textura=.86+.15*N.Z+.081*N.Y+.067*Cos(P.X*4.12+P.Y*2.81+P.Z*3.13)
                           +.073*Sen(P.X*9.18-P.Y*6.39+P.Z*4.61);
        C Mat=Grupo.Cadena==0?Mezcla(Base,Tinta(0x6BEACF),Paso(-1.59,2.44,P.Z)*.62):Base;
        if(RyR){
            const double Modo=FMath::Abs(P.Y)>FMath::Abs(P.X)?.35:.03;
            Mat=Mezcla(Base,Tinta(0xF7B75C),.43*Paso(-1.,14.,P.Z)+Modo);
            Mat=Tono(Mat,.83+.19*Paso(-7.,8.,P.Y));
        }
        Campo[Id].Indice=G.V.Num();
        G.Vertice(P,N,Tono(Mat,Textura));
    }
    const int32 Ejes[]={1,NX,Plano};
    for(int32 Z=1;Z<NZ-1;++Z)for(int32 Y=1;Y<NY-1;++Y)for(int32 X=1;X<NX-1;++X){
        const int32 Id=Indice(X,Y,Z);
        const int32 A=Campo[Id].Indice;
        if(A<0)continue;
        for(int32 Dir=0;Dir<3;++Dir){
            const bool Ahora=Campo[Id].D>=Umbral,Vecino=Campo[Id+Ejes[Dir]].D>=Umbral;
            if(Ahora==Vecino)continue;
            const int32 EjeU=Ejes[(Dir+1)%3],EjeV=Ejes[(Dir+2)%3];
            const int32 B=Campo[Id-EjeU].Indice,D=Campo[Id-EjeU-EjeV].Indice,F=Campo[Id-EjeV].Indice;
            if(B<0||D<0||F<0)continue;
            if((G.V[A]-G.V[D]).SizeSquared()<(G.V[B]-G.V[F]).SizeSquared()){
                Cara(G,A,B,D);Cara(G,A,D,F);
            }else{
                Cara(G,A,B,F);Cara(G,B,D,F);
            }
        }
    }
}
static V CentroSpline(int32 I,double T,int32 MinI,int32 MaxI)
{
    const V A=Ca(FMath::Max(MinI,I-1)),B=Ca(I),D=Ca(I+1),F=Ca(FMath::Min(MaxI,I+2));
    const double S=1.-T;
    return B*(S*S*(1.+2.*T))+D*(T*T*(3.-2.*T))+
        (D-A)*(.5*T*S*S)-(F-B)*(.5*T*T*S);
}
static C Pigmento(const FNodo& A,int32)
{
    if(A.Zona==1)return Tinta(0xFD725A);
    if(A.Zona==2)return Tinta(0xFFC76D);
    if(A.Zona==3)return Tinta(0x71E9E1);
    const uint32 Dom[]={0x4CA5C2,0x39BFAF,0x759CDE,0x657DC5};
    return Tinta(Dom[A.Dominio]);
}
static double LadoLargo(const FNodo& A,int32){return A.Forma?.131:.063;}
static void Cinta(M& G,int32 A,int32 B,int32 Vista,int32 Muestras,int32 L)
{
    if(B<=A)return;
    V Eje(0.,0.,1.);
    int32 Anterior=-1;
    for(int32 I=A;I<B;++I){
        const auto& R=Nodos[I];const auto& Q=Nodos[I+1];
        const C Mat0=Pigmento(R,Vista),Mat1=Pigmento(Q,Vista);
        const double L0=LadoLargo(R,Vista),L1=LadoLargo(Q,Vista);
        // La dirección de cuatro carbonos por lado suaviza la cinta de las
        // hélices. El centro aún atraviesa cada carbono alfa observado.
        const auto EjeHelice=[&](int32 K){
            V Direccion(0.,0.,0.);
            for(int32 D=0;D<4;++D)
                Direccion+=Ca(FMath::Min(B,K+D+1))-Ca(FMath::Max(A,K-D));
            return Direccion;
        };
        const V Tramo=EjeHelice(I),Proximo=EjeHelice(I+1);
        for(int32 J=I==A?0:1;J<=Muestras;++J){
            const double T=double(J)/Muestras,K=Paso(0.,1.,T);
            const V P=CentroSpline(I,T,A,B),Prev=CentroSpline(I,T-.054,A,B),Sig=CentroSpline(I,T+.054,A,B);
            const V Tang=Unitario(Sig-Prev);
            Eje-=Tang*V::DotProduct(Eje,Tang);
            if(!Eje.Normalize())Eje=Unitario(Tang^(FMath::Abs(Tang.Z)<.8?V(0.,0.,1.):V(1.,0.,0.)));
            V Ref=R.Forma==1?Interp(Tramo,Proximo,T):V(0.,1.,0.)^Tang;
            Ref-=Tang*V::DotProduct(Ref,Tang);
            if(Ref.Normalize()){
                if(V::DotProduct(Eje,Ref)<0.)Ref=-Ref;
                Eje=Unitario(Eje+Ref*(R.Forma==1?1.37:.38));
            }
            const V Corto=Tang^Eje;
            const double Ventana=Paso(.03,.56,P.Y)*Paso(Vista==4?1.31:1.73,Vista==4?.25:.53,FMath::Abs(P.X))*
                Paso(-2.34,-1.41,P.Z)*Paso(3.33,1.26,P.Z);
            const double Largo=(L0+(L1-L0)*K)*(1.-(Vista==4?.78:.916)*Ventana);
            const double Ancho=FMath::Min(Largo,.045)*(1.-.5*Ventana);
            const C Color=Mezcla(Mat0,Mat1,K);
            const double Prof=.84+.16*Paso(-1.8,.85,P.Y);
            const double Matiz=Prof*(.91+.08*Sen((I+T)*.53))*(1.-.824*Ventana);
            const V Curvatura=(Sig+Prev-P*2.)*(4./FMath::Max(1.e-10,(Sig-Prev).SizeSquared()));
            const int32 Ini=G.V.Num();
            for(int32 S=0;S<L;++S){
                const double F=2.*Pi*S/L,Cf=Cos(F),Sf=Sen(F);
                const V N=Unitario(Eje*(Cf/Largo)+Corto*(Sf/Ancho));
                V Desp=Eje*(Cf*Largo)+Corto*(Sf*Ancho);
                const double Interno=V::DotProduct(Curvatura,Desp);
                if(Interno>.67)Desp=Desp*(.67/Interno);
                G.Vertice(P+Desp,N,Tono(Color,Matiz*(.98+.10*N.Z+.045*Sf+.067*N.Y)));
            }
            if(Anterior>=0)Une(G,Anterior,Ini,L);
            Anterior=Ini;
            if((I==A&&!J)||(I==B-1&&J==Muestras)){
                const bool Primero=I==A&&!J;
                const int32 Extremo=G.V.Num();
                G.Vertice(P,Primero?-Tang:Tang,Tono(Color,.84));
                for(int32 S=0;S<L;++S)Cara(G,Extremo,Ini+S,Ini+(S+1)%L);
            }
        }
    }
}
static void Poro(M& G,bool Detalle)
{
    if(Detalle){
        // P1, P2 y segmentos de S6 visibles alrededor del eje. Recorte por
        // tramos del depósito, sin unir huecos ni ajustar el cierre.
        static constexpr int32 Ventanas[][2]={
            {349,377},{385,414},{691,719},{732,763},
            {1120,1145},{1162,1193},{1449,1474},{1499,1526}
        };
        for(const auto& R:Ventanas)for(const auto& S:Segmentos){
            int32 I=S.Primero,J=S.Ultimo;
            while(I<=J&&Nodos[I].Residuo<R[0])++I;
            while(J>I&&Nodos[J].Residuo>R[1])--J;
            if(J>I)Cinta(G,I,J,4,5,10);
        }
    }else{
        for(const auto& S:Segmentos)Cinta(G,S.Primero,S.Ultimo,2,3,6);
    }
    for(const auto& E:Enlaces){
        const FLateral& U=Laterales[E.A];
        const FLateral& W=Laterales[E.B];
        TramoRecto(G,EnNm(U),EnNm(W),.028,Tinta(U.Filtro?0xFFB19C:0xF3BC66),Detalle?12:6);
    }
    for(const auto& A:Laterales){
        const uint32 RGB=A.Oxigeno?0xF45E54:A.Filtro?0xFFE0B2:0xF5AE52;
        const double Radio=Detalle&&!A.Filtro?.105:(A.Oxigeno?.078:.064);
        Bola(G,EnNm(A),Radio,Tinta(RGB),Detalle?17:7);
    }
    // Los dos iones siguen las coordenadas depositadas. Son parte de la
    // referencia estática y no dependen de los controles de Ca libre.
    for(const auto& I:CalcioDepositado)Bola(G,EnNm(I),.114,Tinta(0xD8FC87),Detalle?23:14);
}
static constexpr double DespRyR=25.1;
static void ParRyR(M& G)
{
    M Q;
    Volumen(Q,Grupos[3]);
    for(int32 J=0;J<2;++J){
        const FPostura R(J?DespRyR:-DespRyR);
        const int32 Base=G.V.Num();
        for(int32 I=0;I<Q.V.Num();++I)G.Vertice(R.Pos(Q.V[I]),R.Gira(Q.N[I]),Q.C[I]);
        for(int32 K:Q.I)G.I.Add(K+Base);
    }
}
// Lípidos esquemáticos con dos cadenas por cabeza. Las piezas se interrumpen
// cerca de cada complejo para que sea visible el corte de las hélices.
static void Bicapa(M& G,bool RS,bool Cerca)
{
    const int32 Lim=Cerca?24:57;
    const double Delta=.814;
    const C Capa=Tinta(RS?0xBA8075:0x7297B0),Cola=Tinta(RS?0x763F49:0x374B6B);
    auto SitioLibre=[&](double X,double Y){
        if(!RS){
            const double Ancho=X<0.?4.42:4.51;
            return (X*X+.64*Y*Y>Ancho*Ancho)&&FMath::Abs(X)>3.38;
        }
        const double S=FMath::Abs(X)-DespRyR;
        return S*S+Y*Y>33.;
    };
    for(int32 I=-Lim;I<=Lim;++I){
        for(int32 J=Cerca?-3:-1;J<=0;++J){
            const double F=I*2.185+J*3.71+.18*Cos(I*8.15+J);
            const double X=Delta*I+.385*(J%2)+.024*Sen(F);
            const double Y=(Cerca?2.65:1.9)+.735*J+.086*Cos(F*7.35);
            if(!SitioLibre(X,Y))continue;
            const V P(X,Y,ZPared(X,RS));
            const double S=-X/(RS?RadioRS:RadioT),K=Raiz(1.-S*S);
            const V U(K,0.,-S);
            for(int32 Lado=0;Lado<2;++Lado){
                const V N=V(S,0.,K)*(Lado?1.:-1.);
                const double H=F+1.89*Lado;
                const double Opacidad=(Cerca?.59:.92)*(J==0?1.:.65)*(.89+.16*Cos(F*1.93));
                const V A=P+N*(1.756+.06*Cos(H*2.2))+U*(.06*Sen(H));
                const C Color=Tono(Capa,Opacidad);
                Esfera(G,A,V(.379,.343,.266),Color,Cerca?8:5,Cerca?4:3,H,.066);
                if(J<0)continue;
                for(int32 D=0;D<2;++D){
                    const double Signo=D?1.:-1.;
                    const V B=A-N*.184+U*(.155*Signo);
                    const V Codo=P+N*(.91+.12*Sen(H))+U*(.185*Signo+.046*Cos(H));
                    const V Fin=P+N*.028+U*(.16*Signo+.041*Sen(H));
                    TramoRecto(G,B,Codo,.118,Tono(Cola,Opacidad),Cerca?6:4);
                    TramoRecto(G,Codo,Fin,.096,Tono(Cola,Opacidad*.69),Cerca?6:4);
                }
            }
        }
    }
    // Plano de corte profundo para leer las dos caras sin confundir el
    // hueco de exposición de las proteínas con una rotura de la membrana.
    const int32 Frentes=3;
    for(int32 J=0;J<Frentes;++J){
        const double Z1=J==0?1.76:J==1?-1.76:1.53;
        const double Z2=J==2?-1.53:Z1;
        const C Mat=Tono(J==2?Cola:Capa,Cerca?.41:.54);
        int32 Prev=-1;
        for(int32 I=-Lim;I<=Lim;++I){
            const double X=I*Delta;
            if(!SitioLibre(X,-.16)){Prev=-1;continue;}
            const double Z=ZPared(X,RS);
            const int32 Base=G.V.Num();
            const V N=J==2?V(0.,1.,0.):Unitario(V(-X/(RS?RadioRS:RadioT),0.,1.))*(J?-1.:1.);
            G.Vertice(V(X,-.16,Z+Z1),N,Mat);
            G.Vertice(V(X,J==2?-.16:-6.5,Z+Z2),N,Tono(Mat,.57));
            if(Prev>=0){Cara(G,Prev,Prev+1,Base);Cara(G,Base,Prev+1,Base+1);}
            Prev=Base;
        }
    }
}

// Lectura temporal. La referencia eléctrica nombra una fase, no integra un
// potencial de acción. Los coeficientes mecánicos son elecciones de la escena.
struct FCiclo
{
    int Estado;
    double T,Base,Onda,Qrs,Ry;
    FCiclo(double Tiempo,int Modo):Estado(FMath::Clamp(Modo,0,2))
    {
        if(!FMath::IsFinite(Tiempo)||FMath::Abs(Tiempo)>100000000.)Tiempo=0.;
        T=Tiempo-.8*FMath::FloorToInt(Tiempo/.8);
        Qrs=Estado?Carrera(T,.16,.226):0.;
        Ry=Estado?Carrera(T,.174,.261):0.;
        if(Estado==2){
            const double A=.018*Carrera(T,.207,.513),B=.014*Carrera(T,.257,.636);
            Base=A+B;Onda=.57*(A-B);
        }else{
            Base=Estado?.085*Carrera(T,.19,.48):0.;Onda=0.;
        }
    }
    double K(double X)const{return 1.-Base-Onda*Sen(Pi*.05*X);}
    double Desplaza(double X)const{return X*(1.-Base)-Onda*(1.-Cos(Pi*.05*X))/(Pi*.05);}
    // En las miofibrillas se conserva la longitud de la banda A (1,56 µm).
    // La banda I se estrecha. El resto del volumen acompaña la deformación.
    struct FSeccion
    {
        double X,Transversal,Derivada,GiroLocal;
        V Punto(V P)const{return V(X,P.Y*Transversal,P.Z*Transversal);}
        V Normal(V P,V N)const{
            return Unitario(V((N.X-GiroLocal*(P.Y*N.Y+P.Z*N.Z))/Derivada,
                              N.Y/Transversal,N.Z/Transversal));
        }
    };
    FSeccion Deforma(double X,bool Mio)const
    {
        const double Local=K(X);
        FSeccion R{Desplaza(X),1./Raiz(Local),Local,.5*Onda*Pi*.05*Cos(Pi*.05*X)/Local};
        if(Mio){
            const double Izq=2.*FMath::FloorToInt(X*.5),D=X-Izq-1.;
            const double A=Desplaza(Izq),B=Desplaza(Izq+2.);
            const double Dist=FMath::Abs(D),Mitad=(B-A)*.5;
            R.Derivada=Dist<.78?1.:(Mitad-.78)/.22;
            const double Mov=Dist<.78?Dist:.78+(Dist-.78)*R.Derivada;
            R.X=(A+B)*.5+(D<0.?-Mov:Mov);
        }
        return R;
    }
    V Mueve(V P,bool Mio)const{return Deforma(P.X,Mio).Punto(P);}
};
// El sarcolema se recorta con un borde continuo. La posición anterior del
// túbulo en reposo es (0,9,0), coincidente con el orificio del atlas.
static double Disco(double A)
{
    return .42*Sen(4.*A)+.22*Cos(7.*A)+.15*Sen(13.*A);
}
static V EnCelula(double X,double A,double R)
{
    const double Pliegue=.13*(Cos(Pi*X)-1.)+.191*Sen(.31*X+3.*A)+.115*Sen(.84*X+5.*A)+.07*Sen(13.*A-.13*X);
    const double S=R+Pliegue-.34*Paso(36.,40.,FMath::Abs(X));
    return V(X+Disco(A)*Paso(37.,40.,FMath::Abs(X)),S*Cos(A),S*Sen(A));
}
static void Envoltura(M& G)
{
    constexpr int32 L=38;
    const C Claro=Tinta(0xDB7960),Zeta=Tinta(0x7E343B),Rojo=Tinta(0xC65945),Oscuro=Tinta(0x522032);
    int32 Prev=-1;
    for(int32 I=0;I<=320;++I){
        const double X=.25*I-40.;
        const double Corte=Paso(25.,17.,FMath::Abs(X-1.5));
        const double Arriba=(1.052+.058*Sen(.29*X))*Corte;
        const double Abajo=(-.869+.057*Cos(.21*X))*Corte;
        const double Z=Cuadrado(FMath::Max(0.,Cos(Pi*X)));
        const int32 Base=G.V.Num();
        for(int32 J=0;J<=L;++J){
            const double A=Arriba+(2.*Pi+Abajo-Arriba)*J/L;
            const V P=EnCelula(X,A,9.);
            const V N=Unitario(V(.203*Sen(Pi*X)+.133*Sen(5.*A+.43*X),Cos(A)+.034*Sen(7.*A),Sen(A)+.047*Cos(13.*A)));
            const C Banda=Mezcla(Mezcla(Rojo,Claro,.78*Paso(-.1,.92,Cos(Pi*X))),Zeta,.695*Z);
            const double K=.84+.15*N.Z+.19*N.Y+.085*Cos(18.*A+X*.316)+.072*Sen(7.*A+X);
            G.Vertice(P,N,Tono(FMath::Abs(X)>39.7?Oscuro:Banda,K));
        }
        if(Prev>=0){
            for(int32 J=0;J<L;++J){
                Cara(G,Prev+J,Base+J,Base+J+1);Cara(G,Prev+J,Base+J+1,Prev+J+1);
            }
        }
        Prev=Base;
    }
    for(int32 B=0;B<2;++B){
        auto Margen=[&](double U){
            const double X=1.5-25.+50.*U;
            const double A=(B?1.052+.058*Sen(.29*X):-.869+.057*Cos(.21*X))*Paso(25.,17.,FMath::Abs(X-1.5));
            return EnCelula(X,A,8.97);
        };
        Rama(G,Margen,[](double){return .117;},[&](double T){return Mezcla(Claro,Rojo,.41+.33*Cos(50.*Pi*T));},155,6);
    }
    for(int32 B=0;B<2;++B){
        const double Extremo=B?40.:-40.;
        const int32 Centro=G.V.Num();
        G.Vertice(V(Extremo,0.,0.),V(B?1.:-1.,0.,0.),Oscuro);
        for(int32 J=0;J<L;++J){
            const double A=2.*Pi*J/L;
            G.Vertice(EnCelula(Extremo,A,9.),V(B?1.:-1.,0.,0.),Tono(Oscuro,1.+.27*Sen(A*8.)));
        }
        for(int32 J=0;J<L;++J)Cara(G,Centro,Centro+1+J,Centro+1+(J+1)%L);
        Rama(G,[&](double T){return EnCelula(Extremo,2.*Pi*T,8.66);},
             [](double T){return .27+.07*Cos(48.*Pi*T);},[&](double){return Oscuro;},84,6);
    }
}
// Disposición longitudinal y bandas que permiten leer la distancia de Z a Z.
static void Fibrilla(M& G,V Medio,double R,int32 Primero,int32 Ultimo,int32 L)
{
    static constexpr double Pasos[]={0.,.06,.22,.97,1.03,1.78,1.94};
    static constexpr uint32 RGB[]={0x702E3A,0xF4A976,0xA84B40,0xD57057,0xD57057,0xA94943,0xF4A976};
    int32 Prev=-1;
    for(int32 I=Primero;I<=Ultimo;++I){
        for(int32 K=0;K<(I==Ultimo?1:7);++K){
            const double X=2.*I+Pasos[K];
            const double A=.58*X+Medio.Z,B=.36*X+Medio.Y;
            const V Centro=Medio+V(X,.104*Sen(A),.138*Sen(B));
            const C TonoBase=Tinta(RGB[K]);
            const int32 Base=G.V.Num();
            for(int32 J=0;J<L;++J){
                const double F=2.*Pi*J/L;
                const V N(0.,Cos(F),Sen(F));
                const double KColor=.79+.20*N.Y+.135*N.Z+.082*Cos(3.*F+B)+.05*Sen(.7*X+F*5.);
                G.Vertice(Centro+N*(R*(K==0?.964:.997)),N,Tono(TonoBase,KColor));
            }
            if(Prev>=0)Une(G,Prev,Base,L);
            Prev=Base;
        }
    }
}
static void Miofibrillas(M& G)
{
    for(int32 I=-4;I<=4;++I)Fibrilla(G,V(0.,-1.,I*1.68),.85,-13,15,6);
    for(int32 I=-3;I<=3;++I){
        if(FMath::Abs(I)>=2)Fibrilla(G,V(0.,4.85,1.77*I),.807,-13,14,8);
        else{
            Fibrilla(G,V(0.,5.9,1.77*I),.81,-13,-7,7);
            Fibrilla(G,V(0.,5.55,1.77*I),.779,1,14,7);
        }
    }
}
static void Mitocondria(M& G,V P,double Esc,double F)
{
    const C Color=Tinta(0xB47B4D),Pliegue=Tinta(0xF4BD74);
    Esfera(G,P,V(.88,.431,.42)*Esc,Color,9,5,F,.063);
    for(int32 I=0;I<4;++I){
        const double X=-.49+.322*I;
        const V A=P+V(X,.388-.27*X*X,-.19)*Esc;
        const V B=P+V(X+.083*Sen(F+I),.431-.26*X*X,.118)*Esc;
        TramoRecto(G,A,B,.047*Esc,Pliegue,4);
    }
}
static void Entorno(M& G)
{
    Esfera(G,V(-7.4,2.5,.85),V(5.47,3.14,3.11),Tinta(0x713247),30,14,.3,.048);
    Esfera(G,V(-6.1,5.19,1.34),V(.82,.409,.661),Tinta(0xA76979),13,8,.21,.075);
    for(int32 I=0;I<17;++I){
        const double A=I*2.4,U=I/8.-1.,W=Raiz(1.-U*U);
        const V P(-7.4+4.92*U,2.5+3.09*W*Cos(A),.85+3.*W*Sen(A));
        Esfera(G,P,V(.228,.11,.134),Tinta(0x975970),6,3);
    }
    for(int32 J=-1;J<=1;J+=2){
        for(int32 I=-9;I<11;++I){
            const double F=2.39*I+J;
            Mitocondria(G,V(I*2.+1.+.201*Sen(F),5.75+.41*Sen(F),4.41*J+.154*Sen(F)),.95+.206*Sen(F*5.1),F);
        }
        for(int32 I=-10;I<11;++I){
            const bool Cerca=FMath::Abs(I)<2;
            const C Color=Tinta(Cerca?0xDD9672:0xAC5E56);
            for(int32 K=0;K<2;++K){
                auto Trayecto=[&](double T){
                    return V(I*2.+2.*T,5.62+.095*Sen(2.*Pi*T+I),
                        J*(3.39+(K?1.:-1.)*(.287+.148*Sen(I+2.*Pi*T))));
                };
                Rama(G,Trayecto,[](double){return .064;},[&](double){return Color;},4,4);
            }
            TramoRecto(G,V(2.*I,5.614,2.91*J),V(2.*I,5.614,3.84*J),.108,Color,6);
        }
    }
    // Invaginación continua a lo largo de Y. Una boca hueca, un aro de
    // sarcolema y una cisterna longitudinal a su lado citosólico.
    for(int32 I=0;I<2;++I){
        const double R=I?.19:.207;
        const int32 Base=G.V.Num();
        for(int32 K=0;K<2;++K){
            for(int32 J=0;J<20;++J){
                const double F=2.*Pi*J/20;
                const V N(Cos(F),0.,Sen(F));
                G.Vertice(V(0.,K?9.:-5.,0.)+N*R,I?-N:N,Tinta(I?0x122D43:0x779FB3));
            }
        }
        Une(G,Base,Base+20,20);
    }
    Rama(G,[](double T){return V(.214*Cos(2.*Pi*T),9.,.214*Sen(2.*Pi*T));},
        [](double){return .042;},[](double){return Tinta(0xA1D3D7);},22,6);
    for(int32 J=-1;J<=1;J+=2){
        Rama(G,[&](double T){return V(.33*J,7.96-7.*T,.082*Sen(3.2*T));},
             [](double T){return .093+.015*Cos(9.*T);},[](double){return Tinta(0xEF976E);},9,6,true);
    }
    for(int32 I=0;I<3;++I){
        const double X=I==0?0.:I==1?-14.:16.;
        for(int32 D=-1;D<=1;D+=2){
            const int32 L=I?6:8;
            Rama(G,[&](double T){return V(X+.12*Sen(8.*T),I?6.44:5.22,(I?.11:.137)*D+D*5.45*T);},
                [=](double){return I?.083:.126;},[=](double){return Tinta(I?0xAD514B:0xDF8764);},15,L);
        }
    }
}

// Vista puente. Una sección abierta del túbulo cerca del sitio seleccionado.
// La misma pared inferior y las mismas bocas reaparecen a escala molecular.
static V Arco(double R,double A,double Y)
{
    return V(R*Sen(A),Y,-R*Cos(A));
}
template<class TPos, class TMat>
static void Pano(M& G,TPos Superficie,TMat Color,int32 AltoN,int32 AnchoN,double Signo)
{
    const int32 Base=G.V.Num();
    for(int32 J=0;J<=AltoN;++J){
        const double U=double(J)/AltoN;
        for(int32 I=0;I<=AnchoN;++I){
            const double T=double(I)/AnchoN;
            const V P=Superficie(T,U);
            const V Dt=Superficie(T+.00016,U)-Superficie(T-.00016,U);
            const V Du=Superficie(T,U+.00016)-Superficie(T,U-.00016);
            const V N=Unitario(Dt^Du)*Signo;
            G.Vertice(P,N,Tono(Color(T,U),.85+.22*N.Z+.11*N.Y));
            if(I&&J){
                const int32 K=Base+I+J*(AnchoN+1);
                Cara(G,K-1,K,K-AnchoN-1);Cara(G,K-1,K-AnchoN-1,K-AnchoN-2);
            }
        }
    }
}
static void VentanaT(M& G)
{
    const C Pared=Tinta(0x779FB3),Luz=Tinta(0x122D43),Frente=Tinta(0xA1D3D7);
    const C RS=Tinta(0xCE735C),Filamento=Tinta(0xE69979);
    const auto Sombra=[&](double T,double U){
        const double F=2.*Pi*T;
        return Mezcla(Luz,Pared,(.79+.136*Sen(F*13.+U*11.)+.082*Cos(F*23.-U*18.)+.117*Sen(F*5.+U*52.))*Paso(.075,1.,U));
    };
    // Segmento abierto en Y=0. El centro de la porción seleccionada es
    // (0,0,-200) nm. Las dos caras expuestas delimitan 4 nm de membrana.
    for(int32 K=0;K<2;++K){
        Pano(G,[K](double T,double U){const double A=2.*Pi*T;
                const double W=(1.-U)*(1.-U);
                const double R=(K?202.:198.)+W*(18.*Sen(7.*A+4.*U)+8.*Cos(12.*A-U*6.));
                return Arco(R,A,-1160.*(1.-U))+V(72.*W,0.,64.*W);},
             Sombra,30,72,K?-1.:1.);
    }
    Pano(G,[](double T,double U){return Arco(198.+4.*U,2.*Pi*T,0.);},
         [&](double,double){return Frente;},1,72,1.);
    // El parche local de la cisterna se continúa con el retículo. El resto
    // del túbulo se pierde en profundidad tras este tramo de pared expuesta.
    // Ramas del retículo que rodean el tubo. Parte abierta hacia cámara.
    auto Lado=[&](double T,double U,double Radio){
        const double A=(T-.5)*2.79;
        return Arco(Radio,A,-585.*(1.-U)+20.*Sen(5.2*A));
    };
    for(int32 D=0;D<2;++D){
        Pano(G,[&](double T,double U){return Lado(T,U,D?282.+5.*Sen(7.*T+11.*U):219.);},
             [&](double T,double U){return Tono(RS,(D?.94:.71)+.05*Sen(36.*T+U*4.));},10,48,D?-1.:1.);
        Rama(G,[&](double T){return Lado(T,1.,D?282.+5.*Sen(7.*T+11.):219.);},
             [](double){return 3.55;},[&](double){return Filamento;},56,6);
    }
    Pano(G,[&](double T,double U){return Lado(T,.986,219.+U*(63.+5.*Sen(7.*T+11.)));},
         [&](double T,double U){return Tono(RS,.45+.12*Sen(T*31.+U*5.));},3,50,1.);
    for(int32 K=-8;K<=8;++K){
        const double A=.151*K;
        if(K!=0&&FMath::Abs(K)!=1){
            const V P=Arco(211.,A,20.*Sen(5.2*A));
            Esfera(G,P,V(11.6,12.,6.3),Tinta(0xE7A455),8,4,A,.144);
        }
    }
    // Posición de los tres complejos seleccionados. Contorno simplificado.
    for(int32 D=-1;D<=1;D+=2){
        const FPostura Postura(D*DespRyR);
        for(int32 I=-1;I<=1;I+=2)for(int32 J=-1;J<=1;J+=2){
            Esfera(G,Postura.Pos(V(I*6.8,J*6.8,9.4))+V(0.,0.,-200.),
                V(7.5,7.5,5.4),Tinta(0xFFC27B),9,5);
        }
        Esfera(G,Postura.Pos(V(0.,0.,2.))+V(0.,0.,-200.),V(6.3,6.3,5.4),RS,8,4);
    }
    Esfera(G,V(0.,0.,-200.),V(5.1,5.1,4.7),Tinta(0x62DFCF),10,5);
    Esfera(G,V(-.9,1.,-192.9),V(4.1,3.7,4.2),Tinta(0x7AD5B6),9,5);
    for(int32 D=-1;D<=1;D+=2){
        Pano(G,[&](double T,double U){return Lado(D>0?1.:0.,U,219.+63.*T);},
             [&](double,double U){return Tono(RS,.7+.31*U);},8,4,-D);
        auto Eje=[&](int32 J,double T){
            const double A=D*(1.004+.064*J);
            const double F=J*1.53+.61*D;
            const double X=D*(252.*FMath::Abs(Sen(A))+1960.*T);
            const double Altura=-252.*Cos(A)+T*(-534.+258.*J);
            const double Vuelta=Paso(0.,.145,T);
            return V(X,-113.-J*134.+Vuelta*(72.*Sen(9.*T+F)+46.*Cos(13.*T+J)),
                     Altura+Vuelta*((J-1.5)*88.+37.*Sen(13.*T+F)+24.*Sen(21.*T+J)));
        };
        for(int32 J=0;J<4;++J){
            auto RamaRS=[&](double T){return Eje(J,T);};
            Rama(G,RamaRS,[&](double T){return 15.+12.*Cuadrado(Cos(8.*T+J)) +11.*(1.-Paso(0.,.25,T));},
                 [&](double T){return Tono(Mezcla(RS,Filamento,.28+.21*Cos(8.*T)),.97-.11*J);},40,8,true);
            if(J<3){
                for(int32 Q=0;Q<5;++Q){
                    const double U=.047+.128*Q+.026*Sen(18.*Q+J);
                    const V A=RamaRS(U),B=Eje(J+1,U+.036*Cos(1.8*Q+J));
                    Rama(G,[=](double T){
                        return Interp(A,B,T)+V(25.*Cos(1.7*Q),31.*Sen(J),28.*Cos(Q))*Sen(Pi*T);
                    },[](double T){return 8.5+6.2*Cuadrado(Cos(Pi*T));},
                    [&](double){return Tono(RS,.81-.053*J);},7,5);
                }
            }
        }
    }
    Pano(G,[](double T,double U){return V(-4500.+8100.*T,-1890.+44.*Sen(T*17.+U*14.),-3410.+5870.*U);},
        [](double T,double U){return Tono(Tinta(0x592D36),.46+.23*Cos(77.*U+T*3.));},37,40,-1.);
    // Fibras de fondo con un disco Z de la misma sección. Convergen a ambos
    // lados del túbulo y quedan ocultas bajo el volumen del retículo.
    for(int32 J=-1;J<=1;++J){
        for(int32 K=-13;K<=13;++K){
            const double F=J*1.1+K*3.72;
            auto Fibra=[=](double T){
                return V(-3690.+6720.*T,-1630.+123.*Cos(.091*K)+23.*Sen(4.*T+F),
                         J*744.+K*27.2+64.*Sen(5.*T+F*.021)+23.*Cos(T*32.+F*.031));
            };
            Rama(G,Fibra,[=](double T){return 15.4+2.6*Cos(18.*T+F);},
                [=](double T){
                    const double X=FMath::Abs(6720.*T-3690.);
                    const C A=Mezcla(Tinta(0xD58769),Tinta(0x973D3D),Paso(197.,243.,X));
                    return Tono(Mezcla(Tinta(0x662833),A,Paso(40.,69.,X)),.39+.087*Cos(F*.91));
                },60,5);
        }
    }
}

// Los volúmenes y las cintas proceden siempre de las mismas coordenadas.
// Una sola caché por detalle evita reconstruir las superficies cada fotograma.
struct FPieza
{
    M G;
    int32 FinEnvoltura=0,FinFibras=0,InicioT=0,InicioRS=0,InicioCaV=0,InicioRyR=0;
};
template<int Vista>
static const FPieza& Modelo()
{
    static const FPieza Resultado=[](){
        FPieza P;
        M& G=P.G;
        G.V.Reserve(50000);G.N.Reserve(50000);G.C.Reserve(50000);G.I.Reserve(270000);
        if constexpr(Vista==0){
            Miofibrillas(G);P.FinFibras=G.V.Num();
            Envoltura(G);P.FinEnvoltura=G.V.Num();Entorno(G);
        }else if constexpr(Vista==3){
            VentanaT(G);
        }else if constexpr(Vista==4){
            Poro(G,true);
            P.InicioRyR=G.V.Num();
        }else{
            P.InicioT=G.V.Num();Bicapa(G,false,Vista==2);
            P.InicioRS=G.V.Num();
            if constexpr(Vista==1)Bicapa(G,true,false);
            P.InicioCaV=G.V.Num();
            if constexpr(Vista==1)Volumen(G,Grupos[0]);
            Volumen(G,Grupos[1]);Volumen(G,Grupos[2]);
            if constexpr(Vista==2)Poro(G,false);
            P.InicioRyR=G.V.Num();
            if constexpr(Vista==1)ParRyR(G);
        }
        return P;
    }();
    return Resultado;
}
static V CentroLocal(int Vista)
{
    if(Vista==0)return V(0.,0.,0.);
    if(Vista==4)return DeNm(V(0.,0.,.061));
    if(Vista==3)return V(0.,7.8,-.037);
    return DeNm(V(0.,0.,Vista==1?-7.9:2.05));
}
static void Rotula(FAstraDibujo& E,int Vista,const FCiclo& Cicl)
{
    if(Vista==0){
        E.Rotulo(Cicl.Mueve(V(0.,9.,0.),false),TEXT("Túbulo T"),-1,3.35,0xFFD698);
        E.Rotulo(Cicl.Mueve(V(6.,5.61,3.35),false),TEXT("Retículo sarcoplásmico"),1,2.85,0xE79579);
        E.Rotulo(Cicl.Mueve(V(11.,6.3,-1.73),true),TEXT("Sarcómero"),1,-3.3,0xF7B588);
        E.Rotulo(Cicl.Mueve(V(-7.4,5.55,.85),false),TEXT("Núcleo"),-1,.2,0xD597BE);
        E.Rotulo(Cicl.Mueve(V(-39.92,6.42,-5.39),false),TEXT("Disco intercalar"),-1,-3.1,0xDF838B);
    }else if(Vista==3){
        const auto Dest=[](V P){return V(0.,7.8,0.)+P*.001;};
        E.Rotulo(Dest(Arco(200.,-1.981,0.)),TEXT("Membrana del túbulo"),-1,2.65,0x9FD1ED);
        E.Rotulo(Dest(V(46.,-95.,36.)),TEXT("Luz extracelular"),1,3.3,0xA0E5F1);
        E.Rotulo(Dest(Arco(249.,-.804,0.)),TEXT("Cisterna de unión"),-1,-2.4,0xFFB58B);
        E.Rotulo(Dest(V(0.,0.,-208.)),TEXT("Díada"),1,-1.67,0x9CE5C0);
        E.Rotulo(Dest(V(316.,-1540.,-829.)),TEXT("Miofibrilla"),1,-3.84,0xFF9874);
    }else if(Vista==1){
        E.Rotulo(DeNm(V(-19.,0.,10.7)),TEXT("Luz del túbulo T"),-1,3.3,0xB2D7F2);
        E.Rotulo(DeNm(V(2.,3.7,1.25)),TEXT("CaV1.2"),1,3.1,0x7DE7CE);
        E.Rotulo(DeNm(V(-5.1,0.,-9.8)),TEXT("Hendidura diádica"),-1,.12,0xBDDBEF);
        E.Rotulo(DeNm(FPostura(DespRyR).Pos(V(0.,12.,9.3))),TEXT("RyR2"),1,-.2,0xFFBA76);
        E.Rotulo(DeNm(V(-8.7,0.,ZPared(-8.7,true))),TEXT("Retículo de unión"),-1,-3.34,0xF69986);
    }else if(Vista==4){
        V E363(0.,0.,0.),E1135(0.,0.,0.),S6(0.,0.,0.);
        for(const auto& R:Nodos){
            if(R.Residuo==363)E363=EnNm(R);
            if(R.Residuo==1135)E1135=EnNm(R);
            if(R.Residuo==399)S6=EnNm(R);
        }
        E.Rotulo(DeNm(E363),TEXT("Glu363"),-1,3.12,0xFF947A);
        E.Rotulo(DeNm(EnNm(CalcioDepositado[0])),TEXT("Ca²⁺ modelado"),1,.45,0xE4FEA7);
        E.Rotulo(DeNm(E1135),TEXT("Glu1135"),1,3.38,0xFF947A);
        E.Rotulo(DeNm(S6),TEXT("Hélice S6"),-1,-2.39,0x8FD9EF);
        E.Rotulo(DeNm(V(0.,0.,-1.137)),TEXT("Cierre intracelular"),1,-3.25,0xFFCB87);
    }else{
        V Sensor(-2.,2.,0.);
        for(const auto& R:Nodos)if(R.Residuo==240){Sensor=EnNm(R);break;}
        E.Rotulo(DeNm(Sensor),TEXT("Sensor de voltaje"),-1,.21,0x6CDDD0);
        E.Rotulo(DeNm(V(0.,0.,1.137)),TEXT("Filtro EEEE"),1,2.73,0xFF8974);
        E.Rotulo(DeNm(V(0.,0.,-1.137)),TEXT("Compuerta cerrada"),-1,-2.03,0xFFCB87);
        E.Rotulo(DeNm(V(-2.,1.6,8.15)),TEXT("α2δ1"),-1,3.4,0x98D7A7);
        E.Rotulo(DeNm(V(2.,4.67,-4.89)),TEXT("β2b"),1,-3.06,0xE394C4);
    }
}
// Dos indicadores de concentración libre en sitios de referencia separados.
// La saturación visual es local a cada control. No estima el número de iones
// en la hendidura ni calcula corriente, fuerza o gradiente electroquímico.
static double Intensidad(double X,double Ref)
{
    if(!FMath::IsFinite(X)||X<=0.)return 0.;
    return 1./(1.+Ref/X);
}
static void Copia(M& G,int Vista,const FCiclo& Ciclo,double Exterior,double Interior)
{
    const FPieza& P=Vista==0?Modelo<0>():Vista==1?Modelo<1>():Vista==2?Modelo<2>():Vista==3?Modelo<3>():Modelo<4>();
    const M& Q=P.G;
    const int32 Base=G.V.Num();
    G.V.Reserve(Base+Q.V.Num());G.N.Reserve(Base+Q.N.Num());G.C.Reserve(Base+Q.C.Num());
    const double A=Intensidad(Exterior,1.2),B=Intensidad(Interior,.0001);
    double AnteriorX=1.e8;
    FCiclo::FSeccion Seccion{0.,1.,1.,0.};
    for(int32 I=0;I<Q.V.Num();++I){
        const V X=Q.V[I];
        C Mat=Q.C[I];
        V Y,N=Q.N[I];
        if(Vista==0){
            const bool Mio=I<P.FinFibras;
            if(Ciclo.Base==0.)Y=X;
            else{
                if(X.X!=AnteriorX||I==P.FinFibras){
                    Seccion=Ciclo.Deforma(X.X,Mio);AnteriorX=X.X;
                }
                Y=Seccion.Punto(X);N=Seccion.Normal(X,N);
            }
            if(Ciclo.Qrs>0.&&X.Y>4.6&&FMath::Abs(X.X)<.38)
                Mat=Tono(Mat,1.+.53*Ciclo.Qrs);
        }else if(Vista==3){
            Y=V(0.,7.8,0.)+X*.001;
            if(FMath::Abs(X.X)<200.&&X.Y>-.01&&X.Z<-186.&&X.Z>-233.)
                Mat=Tono(Mat,1.+(X.Z< -203.?Ciclo.Ry:Ciclo.Qrs)*.43);
        }else{
            Y=DeNm(X);
            if(I<P.InicioRS){
                // Indicadores sobre las dos caras del túbulo. Se colorea la
                // cara extracelular con A y la citosólica con B.
                const bool Luz=X.Z>ZPared(X.X,false);
                const double J=Luz?A:B;
                Mat=Mezcla(Mat,Tinta(Luz?0x6CE3EC:0xE9BA73),.465*J);
                Mat=Tono(Mat,.82+.38*J);
            }else if(I>=P.InicioCaV){
                const double Realce=I<P.InicioRyR?Ciclo.Qrs:Ciclo.Ry;
                Mat=Tono(Mat,1.+.24*Realce);
            }
        }
        G.Vertice(Y,N,Mat);
    }
    if(!Base)G.I.Append(Q.I);
    else{
        G.I.Reserve(G.I.Num()+Q.I.Num());
        for(const int32 K:Q.I)G.I.Add(K+Base);
    }
}
}
FVector Centro(int Vista){return DetalleCanal::CentroLocal(FMath::Clamp(Vista,0,4));}
double Alto(int Vista){return Vista<=0?68.5:Vista==1?.069:Vista==2?.0252:Vista==3?1.33:.005;}
double Giro(int Vista){return Vista<=0?-108.:Vista==1?-96.:Vista==2?-92.5:Vista==3?-112.:-92.;}
double Elevacion(int Vista){return Vista<=0?13.5:Vista==1?7.:Vista==2?5.1:Vista==3?13.:2.;}
double Escala(double Segundos,int Estado,double X){return DetalleCanal::FCiclo(Segundos,Estado).K(X);}
FVector Deformar(FVector P,double Segundos,int Estado,bool mio){return DetalleCanal::FCiclo(Segundos,Estado).Mueve(P,mio);}
void Construir(FAstraDibujo& E,double Segundos,int Vista,double Exterior,double Interior,int Estado,TArray<FVector>* reposo)
{
    using namespace DetalleCanal;
    Vista=FMath::Clamp(Vista,0,4);
    const FCiclo Ciclo(Segundos,Estado);
    auto& m=E.Piel[E.Capa];
    const int base=m.V.Num();
    Copia(m,Vista,Ciclo,Exterior,Interior);
    if(Vista==0&&reposo&&reposo->Num()==base){
        const auto& pieza=Modelo<0>();
        reposo->Append(pieza.G.V);
        for(int i=0;i<pieza.G.V.Num();i++)m.C[base+i].A=i<pieza.FinFibras?228:i<pieza.FinEnvoltura?229:230;
    }
    Rotula(E,Vista,Ciclo);
}
}

