// Anatomy Astra · El receptor de una célula beta
// Referencia experimental 7LLL. La bicapa se ilustra, no procede del mapa EMD-23425.
// La orientación de inspección conserva la geometría observada entre las cadenas.
#include "AstraReceptorGLP.h"

namespace AstraReceptorGLP
{
namespace DetalleGLP
{
#include "AstraGLP7LLL.inl"
using namespace Coordenadas7LLL;
using V=FVector;
using C=FColor;
using M=FAstraPiel;
static constexpr double Pi=3.14159265358979323846264338;
static constexpr double EscalaCm=10.;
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
static V Ca(int32 I){const auto& P=Nodos[I];return V(P.X,P.Y,P.Z);}
static V Atomo(int32 I){const auto& P=Atomos[I];return V(P.X,P.Y,P.Z);}
static V CentroPar(){return (Atomo(Oxigeno)+Atomo(Nitrogeno))*.5;}
static V PuntoCentral(int32 Vista)
{
    if(Vista==0)return V(-.38,.0,-.83);
    if(Vista==1)return V(-.06,.0,1.98);
    return CentroPar()+V(-.16,.0,.11);
}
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
// Plano de orientación de la bicapa. Los dos bordes se apartan para observar
// el receptor. El seccionamiento no representa un canal permeable al péptido.
static double Cota(double X,double Y)
{
    return .095*Sen(.52*X+.36*Y)+.064*Cos(.63*Y-.48*X)+.0031*X*X;
}
static bool InvadeProteina(V Q)
{
    if(FMath::Abs(Q.X)>5.1||FMath::Abs(Q.Y)>5.1)return false;
    for(const auto& R:Nodos){
        if(FMath::Abs(R.Z)>2.38)continue;
        const double DX=R.X-Q.X,DY=R.Y-Q.Y;
        if(DX*DX+DY*DY<.84)return true;
    }
    return false;
}
static void Lipido(M& G,V P,double Signo,double Fase,int32 Vista)
{
    const double T=.55+.37*Cos(Fase*.27),K=.78+.20*Cos(Fase+5.07);
    const C Cabeza=Mezcla(Tinta(0x497F91),Tinta(0x77B2B7),T);
    const C Cuerpo=Mezcla(Tinta(0x244157),Tinta(0x547784),K);
    const double Ambiente=Vista==0?.91:.44;
    const double R=.363+.026*Sen(Fase*8.19);
    const V N=Unitario(V(.105*Sen(.92*Fase)-.0054*P.X,.13*Cos(2.21*Fase),Signo));
    const V Cabe=P+N*(1.79+.06*Cos(Fase*2.3));
    const double Luz=Ambiente*(.79+.19*Cos(.48*Fase)+.14*Paso(-4.,1.,P.Y));
    const bool Proxima=Vista==1||P.Y>-.15;
    Esfera(G,Cabe,V(R,R*.95,.289),Tono(Cabeza,Luz),Proxima?8:6,Proxima?4:3,Fase,.075);
    for(int32 H=0;H<2;++H){
        const double Lado=H?1.:-1.;
        const V Base=Cabe-N*.175+V(.123*Lado,0.,0.);
        const V Codo=Cabe-N*(.92+.13*Cos(Fase))+V(.161*Lado+.071*Cos(1.1*Fase),.13*Sen(Fase*1.32+H),0.);
        const V Fin=P+N*.062+V(.17*Lado+.041*Sen(1.73*Fase),.067*Cos(Fase*1.87),0.);
        const int32 L=Vista?6:4;
        const V Dir=Unitario(Fin-Base),U=Unitario(Dir^V(0.,1.,0.)),W=Dir^U;
        for(int32 J=0;J<3;++J){
            const V Q=J==0?Base:J==1?Codo:Fin;
            const C Mat=Tono(Cuerpo,Luz*(J==0?1.:J==1?.76:.49));
            const int32 B=G.V.Num();
            for(int32 I=0;I<L;++I){
                const double A=2.*Pi*I/L;
                const V Rad=U*Cos(A)+W*Sen(A);
                G.Vertice(Q+Rad*(J==2?.085:.119),Rad,Mat);
            }
            if(J)Une(G,B-L,B,L);
            if(J==2){
                const int32 Ultimo=G.V.Num();
                G.Vertice(Fin+Dir*.06,Dir,Mat);
                for(int32 I=0;I<L;++I)Cara(G,Ultimo,B+I,B+(I+1)%L);
            }
        }
    }
}
static void Bicapa(M& G,int32 Vista)
{
    const int32 Izquierda=Vista?19:34,Derecha=Vista?23:30,PrimerRenglon=Vista?-3:-5;
    for(int32 I=-Izquierda;I<=Derecha;++I){
        for(int32 J=PrimerRenglon;J<=2;++J){
            const double Fase=I*1.78+J*3.41+.45*Sen(I*4.15+J);
            const double X=.842*I+.38*(J%2)+.076*Cos(Fase);
            const double Y=.768*J+.063*Sen(1.73*Fase);
            const double Recorte=Vista?2.92:2.23;
            if(FMath::Abs(X)<Recorte+1.13*Y+.22*Cos(3.8*Y))continue;
            const V P(X,Y,Cota(X,Y));
            if(InvadeProteina(P))continue;
            Lipido(G,P,1.,Fase,Vista);Lipido(G,P,-1.,Fase+2.6,Vista);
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
static C Pigmento(const FNodo& A,int32 Vista)
{
    if(A.Cadena==1)return Tinta(A.Id<=5?0xFF9551:0xFFC35E);
    if(A.Cadena==2)return Tinta(A.Id>378?0xF492AF:0xB672A3);
    if(A.Cadena==3)return Tinta(A.Forma==2?0x748BD4:0x7673AD);
    if(A.Cadena==4)return Tinta(0xE69472);
    if(Vista==2)return Tinta(A.TM==2?0x48B8BC:0x233E4C);
    if(A.Id<127)return Tinta(A.Forma==2?0x76D5C1:0x559DAD);
    if(!A.TM)return Tinta(0x6C9DA6);
    const uint32 Color[]={0,0x41ACAD,0x64D1BD,0x4EB2C7,0x55B5A3,0x4E9BC3,0x3EBCB8,0x3CA2B0};
    return Tinta(Color[A.TM]);
}
static double LadoLargo(const FNodo& A,int32 Vista)
{
    const double R=A.Forma==1?.136:A.Forma==2?.169:.061;
    if(Vista==2){
        if(A.Cadena==0&&A.TM!=2)return R*.82;
        const double Dist=FMath::Abs(double(A.Id)-(A.Cadena?3.:190.));
        return R*(.34+.66*Paso(.0,3.,Dist));
    }
    return R*(A.Cadena==1?1.27:A.Cadena==0?1.11:1.);
}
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
            const double Flecha=R.Forma==2&&Q.Forma!=2?(1.+.42*Sen(Pi*T)):1.;
            const double Ventana=Vista==1&&R.Cadena==0?Paso(.39,1.25,P.Y)*
                Paso(1.34,.22,FMath::Abs(P.X))*Paso(-.34,.55,P.Z)*Paso(5.39,4.32,P.Z):0.;
            const double Largo=(L0+(L1-L0)*K)*Flecha*(1.-.77*Ventana);
            const double Ancho=FMath::Min(Largo,.044+.013*(R.Cadena==1?1.:0.))*(1.-.28*Ventana);
            const C Color=Mezcla(Mat0,Mat1,K);
            const double Prof=.84+.16*Paso(-1.8,.85,P.Y);
            const double Matiz=Prof*(.91+.08*Sen((I+T)*.53))*(1.-.71*Ventana);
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
static void Disulfuros(M& G,int32 Vista)
{
    const C Oro=Tinta(0xD8B768);
    for(const auto& P:Azufres){
        const V A(P.X1,P.Y1,P.Z1),B(P.X2,P.Y2,P.Z2);
        TramoRecto(G,A,B,.0275,Oro,7);
        const V U(P.Bx1,P.By1,P.Bz1),W(P.Bx2,P.By2,P.Bz2);
        TramoRecto(G,Ca(P.A1),U,.021,Tono(Oro,.68),6);
        TramoRecto(G,U,A,.024,Tono(Oro,.78),6);
        TramoRecto(G,Ca(P.A2),W,.021,Tono(Oro,.68),6);
        TramoRecto(G,W,B,.024,Tono(Oro,.78),6);
        Bola(G,U,.032,Tono(Oro,.72),6);Bola(G,W,.032,Tono(Oro,.72),6);
        Bola(G,A,.056,Oro,Vista?10:6);Bola(G,B,.056,Oro,Vista?10:6);
    }
}

// Envolvente de lectura para el primer plano. Cada átomo pesado depositado
// aporta una función radial compacta. La envolvente es un recurso gráfico,
// no es el mapa de densidad del experimento ni una superficie energética.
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
    const double H=Grupo.Cadena==1?.132:Grupo.Cadena==0?.247:.278;
    constexpr double Radio=.511,Umbral=1.10;
    constexpr double R2=Radio*Radio;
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
    const uint32 Paleta[]={0x3B9FA8,0xFFB159,0xBB708E,0x657DCA,0xE99867};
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
        const C Mat=Grupo.Cadena==0?Mezcla(Base,Tinta(0x86D6BB),Paso(.59,3.44,P.Z)*.62):Base;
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
static void Complejo(M& G,int32 Vista)
{
    if(Vista==0){
        for(const auto& Grupo:Grupos)Volumen(G,Grupo);
        return;
    }
    for(const auto& T:Tramos){
        int32 A=T.I,B=T.J;
        const int32 Cad=Nodos[A].Cadena;
        if(Vista==2){
            if(Cad!=0&&Cad!=1)continue;
            auto Extrae=[&](int32 Desde,int32 Hasta,bool Principal){
                int32 Ini=A,Fin=B;
                if(Nodos[Fin].Id<Desde||Nodos[Ini].Id>Hasta)return;
                while(Ini<Fin&&Nodos[Ini].Id<Desde)++Ini;
                while(Fin>Ini&&Nodos[Fin].Id>Hasta)--Fin;
                Cinta(G,Ini,Fin,Vista,Principal?10:6,Principal?14:8);
            };
            if(Cad==1)Extrae(1,16,true);
            else{
                Extrae(179,201,true);
                Extrae(228,251,false);
                Extrae(266,290,false);
                Extrae(306,328,false);
            }
            continue;
        }
        if(Vista==1&&Cad>=2){
            // En la segunda vista se conserva solo el extremo de G alfa próximo al receptor.
            if(Cad!=2||Nodos[B].Id<371)continue;
            while(A<B&&Nodos[A].Id<371)++A;
        }
        const int32 Densidad=Cad==1?7:Cad==0?(Vista?6:3):(Vista?4:2);
        const int32 Costados=Cad==1?9:Cad==0?(Vista?9:7):6;
        Cinta(G,A,B,Vista,Densidad,Costados);
    }
    if(Vista<2)Disulfuros(G,Vista);
}
static bool Destaca(const FAtomo& A)
{
    return A.Cadena==0?A.Id==190:A.Id==3;
}
static C Especie(const FAtomo& A)
{
    const C Carbono=Tinta(A.Cadena?0xFFB65B:0x62CECA);
    return A.Elemento==1?Tinta(0xF05A49):A.Elemento==2?Tinta(0x6D90F9):
           A.Elemento==3?Tinta(0xFADE6F):Carbono;
}
static void Vecindad(M& G)
{
    for(const auto& Par:Pares){
        const auto& A=Atomos[Par.I];const auto& B=Atomos[Par.J];
        const bool Centro=Destaca(A)&&Destaca(B);
        const V P=Atomo(Par.I),Q=Atomo(Par.J),Mitad=(P+Q)*.5;
        const double R=Centro?.022:.013;
        TramoRecto(G,P,Mitad,R,Tono(Especie(A),Centro?.98:.53),8);
        TramoRecto(G,Mitad,Q,R,Tono(Especie(B),Centro?.98:.53),8);
    }
    int32 I=0;
    for(const auto& A:Atomos){
        const bool Centro=Destaca(A);
        const double R=(Centro?.062:.039)*(A.Alfa?1.07:A.Elemento==1?.96:1.);
        Bola(G,Atomo(I++),R,Tono(Especie(A),Centro?1.:.64),Centro?16:10);
    }
}

struct FPrimitivas
{
    M Datos;
    int32 FinMembrana=0;
};
template<int Vista>
static const FPrimitivas& Pieza()
{
    static const FPrimitivas Geometria=[](){
        FPrimitivas PiezaFija;
        M& G=PiezaFija.Datos;
        if(Vista<2)Bicapa(G,Vista);
        PiezaFija.FinMembrana=G.V.Num();
        Complejo(G,Vista);
        if(Vista==2)Vecindad(G);
        return PiezaFija;
    }();
    return Geometria;
}
// La oscilación es una maniobra visual de inspección. Se aplica a los
// vértices de todas las cadenas con una sola matriz de rotación.
struct FInspeccion
{
    int32 Vista;
    V Centro;
    double Cx,Sx,Cz,Sz,Guia;
    FInspeccion(int32 VActual,double Tiempo):Vista(VActual),Centro(PuntoCentral(VActual))
    {
        const double A=(Vista==2?.14:.106)*Sen(.36*Tiempo);
        const double B=(Vista==2?.094:.023)*Sen(.29*Tiempo);
        Cz=Cos(A);Sz=Sen(A);Cx=Cos(B);Sx=Sen(B);
        Guia=6.9-14.6*(.132*Tiempo-double(FMath::FloorToInt(.132*Tiempo)));
    }
    V Orienta(V P)const
    {
        const double X=P.X*Cz-P.Y*Sz,Y=P.Y*Cz+P.X*Sz;
        return V(X,Y*Cx-P.Z*Sx,Y*Sx+P.Z*Cx);
    }
    V Escena(V P)const{return (Centro+Orienta(P-Centro))*EscalaCm;}
    void Pinta(M& G)const
    {
        const FPrimitivas& Objeto=Vista==0?Pieza<0>():Vista==1?Pieza<1>():Pieza<2>();
        const M& Q=Objeto.Datos;
        const int32 Base=G.V.Num();
        G.V.Reserve(Base+Q.V.Num());G.N.Reserve(Base+Q.N.Num());G.C.Reserve(Base+Q.C.Num());
        for(int32 I=0;I<Q.V.Num();++I){
            const V P=Q.V[I];
            C Color=Q.C[I];
            if(Vista<2&&I>=Objeto.FinMembrana){
                // El resalte recorre la lectura de arriba abajo. No representa
                // una descarga, un flujo de ligando, ni una dinámica calculada.
                const double K=Guia-P.Z;
                if(K*K<1.69)Color=Tono(Color,1.+.32*Paso(1.69,.0,K*K));
            }
            G.Vertice(Escena(P),Orienta(Q.N[I]),Color);
        }
        if(Base==0)G.I.Append(Q.I);
        else{
            G.I.Reserve(G.I.Num()+Q.I.Num());
            for(int32 Idx:Q.I)G.I.Add(Base+Idx);
        }
        if(Vista==2){
            const V P=Atomo(Oxigeno),Q1=Atomo(Nitrogeno);
            for(int32 I=0;I<5;++I){
                Bola(G,Escena(Interp(P,Q1,.255+.1225*I)),.0126*EscalaCm,Tinta(0xFDE1A5),8);
            }
        }
    }
    void Rotulos(FAstraDibujo& E)const
    {
        constexpr uint32 Agua=0x8DE4DD,Oro=0xFFD096,Coral=0xF0A6BD,Marfil=0xF5E1BE;
        if(!Vista){
            E.Rotulo(Escena(V(-7.75,.06,Cota(-7.75,.06)+1.79)),TEXT("Bicapa ilustrada"),-1,.38,Agua);
            E.Rotulo(Escena(Ca(RSiete)),TEXT("GLP-1R humano"),1,1.61,Agua);
            E.Rotulo(Escena(Ca(PAmbiente)),TEXT("Exendina-4"),-1,3.25,Oro);
            E.Rotulo(Escena(Ca(GCentro)),TEXT("Proteína Gs"),1,-2.63,Coral);
        }else if(Vista==1){
            E.Rotulo(Escena(Ca(RExtracelular)),TEXT("Dominio extracelular"),-1,3.39,Agua);
            E.Rotulo(Escena(Ca(PCuerpo)),TEXT("Exendina-4"),1,2.68,Oro);
            E.Rotulo(Escena(Ca(RSegmento)),TEXT("Segmentos TM"),-1,-.97,Agua);
            E.Rotulo(Escena(Atomo(PInicio)),TEXT("Extremo N"),1,.24,Oro);
            E.Rotulo(Escena(Ca(GTransductor)),TEXT("Acoplamiento a Gs"),1,-3.12,Coral);
        }else{
            E.Rotulo(Escena(Ca(PContacto)),TEXT("Glu3 · exendina-4"),1,2.69,Oro);
            E.Rotulo(Escena(Atomo(RCarbonoDelta)),TEXT("Arg190 · receptor"),-1,.52,Agua);
            E.Rotulo(Escena(CentroPar()),TEXT("Vecindad modelada"),1,-1.64,Marfil);
            E.Rotulo(Escena(Ca(RDetalle)),TEXT("TM2"),-1,-2.88,Agua);
        }
    }
};
}

FVector Centro(int Vista){return DetalleGLP::PuntoCentral(FMath::Clamp(Vista,0,2))*DetalleGLP::EscalaCm;}
double Alto(int Vista){return Vista<=0?265.:Vista==1?172.:29.4;}
double Giro(int Vista){return Vista<=0?-103.:Vista==1?-73.5:-98.;}
double Elevacion(int Vista){return Vista<=0?14.:Vista==1?14.:-3.;}
void Construir(FAstraDibujo& E,double Segundos,int Vista)
{
    if(!FMath::IsFinite(Segundos))return;
    const DetalleGLP::FInspeccion Plano(FMath::Clamp(Vista,0,2),Segundos);
    Plano.Pinta(E.Piel[E.Capa]);
    Plano.Rotulos(E);
}
}

