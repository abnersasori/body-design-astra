// Anatomy Astra · Desde la rama intrapulmonar a la aurícula izquierda.
// Mallas originales de la aplicación en cm. El recorte y las referencias
// cromáticas son ayudas de lectura. Los marcadores no calculan velocidades.
#include "AstraVenasPulmonares.h"

namespace AstraVenasPulmonares
{
namespace RetornoVP
{
#include "AstraVenasDatos.inl"
using namespace AtlasVP;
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
static double Sq(double S){return S*S;}
static double Dot(V A,V B){return V::DotProduct(A,B);}
static double Norma(V A){return FMath::Sqrt(A.SizeSquared());}
template<class T>static V Vec(const T& Q){return V(Q.X,Q.Y,Q.Z);}
static V Ostio(int S){return Vec(Cuellos[S]);}
static V Eje(int S){const auto& Q=Cuellos[S];return V(Q.Nx,Q.Ny,Q.Nz);}
static int Familia(int S){return FMath::Clamp(S,0,3);}
static int Nivel(int S){return FMath::Clamp(S,0,3);}
static bool Izquierda(int S){return S<2;}
static bool Superior(int S){return (S&1)==0;}
static const FMuestra& Muestra(int S,int I){return Muestras[Rutas[S].Primero+I];}
static double Largo(int S){return Muestra(S,Rutas[S].Numero-1).S;}
static double Entrada(int S){return Muestra(S,Rutas[S].Entrada).S;}
static V Trayecto(int S,double Avance)
{
    int32 I=0,J=Rutas[S].Numero-1;
    while(J-I>1){
        const int32 K=(I+J)/2;
        if(Muestra(S,K).S<Avance)I=K;else J=K;
    }
    const auto& A=Muestra(S,I);const auto& B=Muestra(S,J);
    return Interp(Vec(A),Vec(B),Limita((Avance-A.S)/(B.S-A.S)));
}
static V PuntoVena(int S)
{
    const double D=Entrada(S)-Muestra(S,Rutas[S].Union).S;
    return Trayecto(S,Entrada(S)-D*.55);
}
static V Blanco(int N,int S)
{
    if(N==0)return V(.52,-.62,46.09);
    if(N==1)return V(.89,-1.34,45.49);
    if(N==2)return Izquierda(S)?V(5.24,-1.86,46.60):V(-3.32,-1.22,46.08);
    const V P=Ostio(S);
    return Interp(P,V(1.87,-.70,44.96),.46);
}
static double AltoPlano(int N,int S)
{
    if(N==0)return 32.9;
    if(N==1)return 13.8;
    if(N==2)return Izquierda(S)?15.25:14.95;
    return Superior(S)?8.85:7.77;
}
static double Orientacion(int N,int S)
{
    if(N==0)return 90.;
    if(N==1)return 91.;
    if(N==2)return Izquierda(S)?-27.:207.;
    return Izquierda(S)?104.:69.;
}
static double Inclinacion(int N,int S)
{
    if(N==0)return 3.5;
    if(N==1)return .7;
    if(N==2)return 7.;
    return Superior(S)?8.5:3.;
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
// Coordenadas de pantalla expresadas en cm del plano focal. Sólo se usan
// para definir el recorte de contexto y comprobar qué hay frente a las venas.
struct FMarco
{
    V Ojo,Mirada,U,W;
    double Foco;
    FMarco(int N,int S)
    {
        const double B=Orientacion(N,S)*Pi/180.,A=Inclinacion(N,S)*Pi/180.;
        Mirada=V(Cos(A)*Cos(B),Cos(A)*Sen(B),-Sen(A));
        U=V(-Sen(B),Cos(B),0.);W=Mirada^U;
        Foco=AltoPlano(N,S)*2.3156;
        Ojo=Blanco(N,S)-Mirada*Foco;
    }
    V Proy(V P)const{
        const V D=P-Ojo;
        const double R=Dot(D,Mirada);
        return V(Dot(D,U)*Foco/FMath::Max(.1,R),Dot(D,W)*Foco/FMath::Max(.1,R),R);
    }
};
static bool Protagonista(int Id,int S)
{
    static constexpr int32 Vena[][2]={{1549,1560},{1579,1580},{1590,1601},{1610,1629}};
    return Id==Vena[S][0]||Id==Vena[S][1];
}
static bool Pulmon(int Id){return Id>=2242&&Id<=2246;}
static bool Bronquio(int Id){return Id>=1954&&Id<=2054;}
static bool Arteria(int Id){return Id==1183||Id==1236||Id==2140;}
static int Lo(int S){return S==0?2245:S==1?2246:S==2?2242:2244;}
static bool Dibujar(int Id,int F,int N,int S)
{
    const bool L=Izquierda(S);
    if(Pulmon(Id)){
        if(N==3||N==1)return false;
        if(N==2)return L==(Id>=2245);
        return true;
    }
    if(F>=0){
        if(Protagonista(Id,F))return false;
        if(N==3||N==1||N==2)return false;
        return Id==1557||Id==1574||Id==1568||Id==1611||Id==1639;
    }
    if(Id==1952)return N!=2;
    // En la vista posterior el libro añade el conjunto mitral móvil del mismo
    // atlas. No superponer el segundo par de valvas en reposo.
    if(Id==1937||Id==1947||N==3)return false;
    if(N==1)return Id==1945||Id==1953;
    if(Id==1257||Id==1258||Id==1745)return false;
    if(Id==1953)return false;
    if(Id==1945||Id==2054||Id==2140)return N<2;
    if(Bronquio(Id)){
        if(Id!=1963&&Id!=2052)return false;
        const bool Izq=Id==1963;
        return N!=2||L==Izq;
    }
    if(Id==1183||Id==1236)return N!=2||L==(Id==1183);
    return false;
}
static V PuntoAtlas(const FVertice& D){return V(.001*D.X,.001*D.Y,46.+.001*D.Z);}
static V NormalAtlas(const FVertice& D){return Unitario(V(D.Nx,D.Ny,D.Nz));}
static C Pigmento(int Id,int F,int S,int N)
{
    if(F>=0){
        if(F==S&&Protagonista(Id,S))return Tinta(0xF45C45);
        if(Protagonista(Id,F))return Tinta(0xCE453D);
        return Tinta(F==S?0xC95444:0x91433D);
    }
    if(Pulmon(Id)){
        const uint32 Paleta[]={0xBB6B62,0xAE6253,0xA65F63,0xBD7566,0xAD5C5F};
        C A=Tinta(Paleta[Id-2242]);
        if(Lo(S)==Id)A=Mezcla(A,Tinta(0xF49776),.24);
        return Tono(A,N==0?.98:N==2?.78:.49);
    }
    if(Arteria(Id))return Tinta(0x427B9F);
    if(Bronquio(Id))return Tinta(Id==1963||Id==2052||Id==2054?0xC7B49B:0x877661);
    if(Id==1952)return Tinta(0xC76559);
    if(Id==1937||Id==1947)return Tinta(Id==1937?0xEBD4A7:0xE2BE97);
    if(Id==1745)return Tinta(0x536686);
    if(Id==1257||Id==1258)return Tinta(0x904843);
    return Tinta(Id==1945?0x993F39:0x874541);
}
static C Textura(V P,V Normal,C Base,int Id,int F,int N)
{
    const double A=Sen(4.27*P.X+2.33*P.Y-1.36*P.Z),B=Cos(6.24*P.Z-.68*P.X+2.2*P.Y);
    const double Ondas=Sen(P.Z*18.8+P.X*11.12+P.Y*6.81+A);
    double Luz=.88+.13*Normal.Z-.09*Normal.Y+.046*A+.043*B+.034*Ondas;
    if(Pulmon(Id)){
        const double Veta=Sen(P.X*8.71+P.Y*7.74+P.Z*4.03+1.8*A);
        const double Modulo=Sen(P.Z*12.21+P.Y*6.72+P.X*2.3-2.2*B);
        Luz+=.091*Veta+.085*Modulo-.18*Paso(.7,1.,Veta*Modulo);
    }else if(Bronquio(Id)){
        Luz+=.16*Sen(10.8*P.Z+6.1*FMath::Abs(P.X)+.3*B);
    }else if(Id==1952||Id==1945){
        Luz+=.084*Cos(5.4*P.Z-2.3*P.X+1.47*P.Y+.81*B);
        if(N==3&&Id==1952)Luz+=.12;
    }else if(F>=0)Luz+=.08;
    return Tono(Base,Luz);
}

struct FRecorte
{
    int NivelActual,Seleccion;
    int Acceso=0; // 1 vía aérea izquierda, 2 tributarias de la vena basal.
    FMarco Cam;
    V Pared,Valva,CentroAur;
    TArray<V> Traza[4];
    FRecorte(int N,int S):NivelActual(N),Seleccion(S),Cam(N,S)
    {
        Pared=Cam.Proy(Ostio(S));Valva=Cam.Proy(V(2.15,-.69,44.2));
        CentroAur=Cam.Proy(V(1.,-1.,46.));
        for(int K=0;K<4;++K){
            const int32 Partes=17;
            for(int32 J=0;J<=Partes;++J)
                Traza[K].Add(Cam.Proy(Trayecto(K,Entrada(K)*J/Partes)));
        }
    }
    static double Distancia2D(V P,V A,V B)
    {
        const V W=B-A,Q=P-A;
        const double T=Limita((W.X*Q.X+W.Y*Q.Y)/FMath::Max(1.e-12,W.X*W.X+W.Y*W.Y));
        return Sq(Q.X-W.X*T)+Sq(Q.Y-W.Y*T);
    }
    double Ventana(V Q,int K,double R)const
    {
        const auto& T=Traza[K];
        double D=1.e6;
        for(int32 J=1;J<T.Num();++J){
            const V A=T[J-1],B=T[J];
            if(Q.Z>FMath::Max(A.Z,B.Z)+.19)continue;
            D=FMath::Min(D,Distancia2D(Q,A,B));
        }
        return FMath::Sqrt(D)-R;
    }
    double Evalua(const FObjeto& Pieza,V P)const
    {
        const int N=NivelActual,S=Seleccion,F=Pieza.Familia,Id=Pieza.Id;
        const V Q=Cam.Proy(P);
        const double X=P.X,Z=P.Z;
        double Corte=10.;
        if(Acceso&&X>0.){
            if(Pulmon(Id)){
                // Abertura sobre la cara posterior del propio lóbulo. Preservar
                // el tejido anterior para que siga leyéndose el margen del órgano.
                const double Mediastino=FMath::Max(Sq((X-.43)/7.45)+Sq((Z-46.23)/8.57)-1.,(P.Y-1.38)*.47);
                if(Acceso==2)return FMath::Min(Mediastino,Ventana(Q,1,1.13));
                const V A=Cam.Proy(V(4.13,-2.48,48.21)),B=Cam.Proy(V(7.02,-2.93,44.29)),D=Cam.Proy(V(10.34,-.38,41.58));
                const double Puerta=FMath::Sqrt(FMath::Min(Distancia2D(Q,A,B),Distancia2D(Q,B,D)))-1.91;
                const double Tapa=P.Y-FMath::Clamp(1.6+(X-8.4)*.59,-.61,3.48);
                return FMath::Min(Mediastino,FMath::Max(Puerta,Tapa));
            }
            if(Acceso==1&&Bronquio(Id))return 10.;
            if(Acceso==2&&F>=0)return FMath::Min(Norma(P-Ostio(F))-.83,Ventana(Q,S,.11));
        }
        if(Pulmon(Id)){
            if(N==0){
                const double E=Sq((X-.43)/7.45)+Sq((Z-46.23)/8.57);
                Corte=FMath::Max(E-1.,(P.Y-1.38)*.47);
                Corte=FMath::Min(Corte,Ventana(Q,S,.86));
            }else if(N==1){
                const double E=Sq((X-.19)/8.1)+Sq((Z-45.78)/10.35);
                Corte=FMath::Max(E-1.,(P.Y-1.42)*.52);
                Corte=FMath::Min(Corte,8.87-FMath::Abs(Z-46.));
                Corte=FMath::Min(Corte,Ventana(Q,S,.69));
            }else{
                const double X0=Izquierda(S)?6.36:4.89;
                Corte=FMath::Abs(X)-X0-.063*(Z-46.);
                Corte=FMath::Min(Corte,Ventana(Q,S,.72));
                Corte=FMath::Min(Corte,Ventana(Q,S^1,.56));
            }
            return Corte;
        }
        if(F>=0){
            if(N==3){
                Corte=3.12-Norma(P-Ostio(S));
            }else if(N>0){
                Corte=FMath::Min(7.98-FMath::Abs(Z-46.),9.76-FMath::Abs(X-.5));
            }
            Corte=FMath::Min(Corte,Norma(P-Ostio(F))-.83);
            Corte=FMath::Min(Corte,Ventana(Q,S,.47));
            return Corte;
        }
        if(N==3){
            if(Id==1937||Id==1947)return FMath::Min(4.85-X,P.Z-42.5);
            if(Id==1945)return FMath::Min(44.38-P.Z,P.Y-.37);
            // Conservar un collar de pared alrededor del ostio elegido y
            // abrir la cara posterior frente a la cavidad y la mitral.
            const double U=FMath::Sqrt(Distancia2D(Q,CentroAur,Valva))-1.74;
            const double T=FMath::Sqrt(Distancia2D(Q,Pared,CentroAur))-1.19;
            const double Profundidad=Q.Z-CentroAur.Z-.7;
            return FMath::Max(Profundidad,FMath::Min(U,T));
        }
        if(Id==1952)return 10.;
        if(Id==1945||Id==1953){
            if(N==1)Corte=Z-39.68;
        }
        if(N>0&&Bronquio(Id))Corte=FMath::Min(Corte,54.87-Z);
        if(N==0&&Bronquio(Id)&&Id!=2054){
            const double H=Id==1963?48.19:47.40;
            Corte=FMath::Min(Corte,Z-H+.29*FMath::Abs(X-1.35));
        }
        if(N==2&&Arteria(Id)){
            Corte=FMath::Min(Corte,Izquierda(S)?1.23-P.Y+.22*(X-3.26)-.06*(Z-50.1):-X-.64-.25*(Z-47.));
        }
        if(N==2&&Bronquio(Id))Corte=FMath::Min(Corte,Izquierda(S)?X-1.96-.64*(Z-49.57)-.15*(P.Y+2.17):-X-.92);
        if(N==0&&(Arteria(Id)||Bronquio(Id))){
            for(int A=0;A<4;++A){
                if(N==2&&Izquierda(A)!=Izquierda(S))continue;
                if(N==0&&S!=A)continue;
                Corte=FMath::Min(Corte,Ventana(Q,A,N==2?.514:.52));
            }
        }
        return Corte;
    }
};
struct FCortePunto
{
    V P,N;
    C Mat;
    double D;
    int32 Frontal=-1,Interno=-1;
};
static FCortePunto Borde(const FCortePunto& A,const FCortePunto& B)
{
    const double T=Limita(A.D/(A.D-B.D));
    V N=Interp(A.N,B.N,T);
    if(!N.Normalize())N=A.N;
    return {Interp(A.P,B.P,T),N,Mezcla(A.Mat,B.Mat,T),0.};
}
static int32 Referencia(M& G,FCortePunto& P,bool Interior)
{
    int32& Index=Interior?P.Interno:P.Frontal;
    if(Index<0){
        Index=G.V.Num();
        G.Vertice(P.P,Interior?-P.N:P.N,Interior?Tono(P.Mat,.41):P.Mat);
    }
    return Index;
}
static void Superficie(M& G,FCortePunto& A,FCortePunto& B,FCortePunto& D,bool Interior)
{
    if(((B.P-A.P)^(D.P-A.P)).SizeSquared()<1.e-22)return;
    const int32 a=Referencia(G,A,Interior),b=Referencia(G,B,Interior),c=Referencia(G,D,Interior);
    Cara(G,a,b,c);
}
static void Reborde(M& G,FCortePunto& A,FCortePunto& B,C Mat,double Espesor)
{
    if((B.P-A.P).SizeSquared()<1.e-9)return;
    V W=(A.N+B.N)^(B.P-A.P);
    if(!W.Normalize())return;
    if(W.Y>0.)W=-W;
    const int32 Base=G.V.Num();
    G.Vertice(A.P,W,Mat);G.Vertice(B.P,W,Mat);
    G.Vertice(A.P-A.N*Espesor,W,Tono(Mat,.42));G.Vertice(B.P-B.N*Espesor,W,Tono(Mat,.42));
    Cara(G,Base,Base+1,Base+2);Cara(G,Base+2,Base+1,Base+3);
}
static void Malla(M& G,const FRecorte& Plano,const FObjeto& Objeto)
{
    const int N=Plano.NivelActual,S=Plano.Seleccion,Id=Objeto.Id,F=Objeto.Familia;
    const bool Extra=Plano.Acceso==2&&(Id==1581||Id==1583||Id==1584);
    if(!Dibujar(Id,F,N,S)&&!Extra)return;
    C Base=Pigmento(Id,F,S,N);
    if(Plano.Acceso){
        if(Plano.Acceso==1&&Bronquio(Id))Base=Tinta(Id==2052?0xC3A789:0xF6C990);
        else if(Plano.Acceso==2&&Extra)Base=Tinta(0xE67561);
        else Base=Tono(Base,Pulmon(Id)?.94:.82);
    }
    const bool Doble=(Plano.Acceso&&Pulmon(Id))||(N==2&&(Pulmon(Id)||Bronquio(Id)||Arteria(Id)))||(N==3&&Id==1952);
    const bool Ribete=Id==1952||(Pulmon(Id)&&N==0)||(N==2&&(Bronquio(Id)||Arteria(Id)));
    const C Canto=Tinta(Arteria(Id)?0x9CC1C9:Bronquio(Id)?0xDBB77E:Id==1952?0xF5A27F:0xE7997B);
    TArray<FCortePunto> Filas;
    Filas.Reserve(Objeto.Numero);
    for(int32 I=0;I<Objeto.Numero;++I){
        const auto& D=Vertices[Objeto.Primero+I];
        const V P=PuntoAtlas(D),Normal=NormalAtlas(D);
        const double Visible=Plano.Evalua(Objeto,P);
        Filas.Add(FCortePunto{P,Normal,Textura(P,Normal,Base,Id,F,N),Visible});
    }
    for(int32 J=0;J<Objeto.Triangulos;++J){
        const FCara& Tri=Caras[Objeto.CaraInicial+J];
        FCortePunto* Esquina[3]={&Filas[Tri.A],&Filas[Tri.B],&Filas[Tri.D]};
        FCortePunto Nuevos[2];FCortePunto* Poly[4];
        int32 Cuenta=0,Cambia=0;
        for(int32 K=0;K<3;++K){
            FCortePunto& A=*Esquina[K];FCortePunto& B=*Esquina[(K+1)%3];
            if(A.D>=0.)Poly[Cuenta++]=&A;
            if((A.D>=0.)!=(B.D>=0.)){
                Nuevos[Cambia]=Borde(A,B);
                Poly[Cuenta++]=&Nuevos[Cambia++];
            }
        }
        for(int32 K=2;K<Cuenta;++K){
            Superficie(G,*Poly[0],*Poly[K-1],*Poly[K],false);
            if(Doble||(N==0&&Pulmon(Id)&&FMath::Abs(Poly[0]->P.X)<8.3&&
                FMath::Abs(Poly[0]->P.Z-46.)<7.2&&Poly[0]->P.Y>.73)){
                Superficie(G,*Poly[0],*Poly[K-1],*Poly[K],true);
            }
        }
        if(Cambia==2&&Ribete)Reborde(G,Nuevos[0],Nuevos[1],Canto,Id==1952?.064:N==2&&Bronquio(Id)?.082:N==2&&Arteria(Id)?.072:Doble?.035:.077);
    }
}

// Reflexión pleural bajo la vena inferior. La ubicación es orientativa y
// se distingue de las mallas GLB que sí tienen pieza en el inventario.
static V PuntoLigamento(int S,double A,double T)
{
    const bool L=Izquierda(S);
    const V O=Ostio(L?1:3);
    const double K=L?1.:-1.;
    return O+V(K*(.16+.48*T+(A-.5)*(.45+1.42*T)),
               .05+.45*T+.18*Sen(Pi*T)+.061*Cos(3.*Pi*A)*Sen(Pi*T)+(A-.5)*(.27+1.01*T),
               -.55-4.17*T+.32*(A-.5)*T);
}
static void Ligamento(M& G,int S)
{
    for(int32 CaraL=0;CaraL<2;++CaraL){
        const int32 Base=G.V.Num();
        for(int32 J=0;J<=21;++J){
            const double T=J/21.;
            for(int32 I=0;I<=10;++I){
                const double A=I/10.;
                const V P=PuntoLigamento(S,A,T);
                const V U=PuntoLigamento(S,A+.005,T)-PuntoLigamento(S,A-.005,T);
                const V W=PuntoLigamento(S,A,T+.004)-PuntoLigamento(S,A,T-.004);
                V N=Unitario((U^W)*1000.);
                if(N.Y>0.)N=-N;
                if(CaraL)N=-N;
                const double F=.354+.21*Cos(2.*Pi*A)+.097*Sen(16.*A+T*6.);
                const C Tinte=Mezcla(Tinta(0xAB8268),Tinta(0xE7CDA9),F);
                G.Vertice(P+N*.019,N,Tono(Tinte,.9+.11*Cos(5.*Pi*A)+.12*Sen(2.*Pi*T)));
                if(I&&J){
                    const int32 D=Base+11*J+I;
                    Cara(G,D-12,D-11,D);Cara(G,D-12,D,D-1);
                }
            }
        }
    }
}
static void Anillo(M& G,int S,bool Elegida,int N)
{
    const auto& R=Rutas[S];
    const int32 L=N==3?9:6;
    const double Radio=(N==3?.034:N==0?.044:.035)*(Elegida?1.:.8);
    const int32 Inicial=G.V.Num();
    auto Punto=[&](int32 I){return Vec(Anillos[R.Anillo+(I+R.Cantidad)%R.Cantidad]);};
    for(int32 J=0;J<R.Cantidad;++J){
        const V P=Punto(J),T=Unitario(Punto(J+1)-Punto(J-1));
        const V U=Unitario(T^Eje(S)),W=T^U;
        for(int32 K=0;K<L;++K){
            const double A=2.*Pi*K/L;
            const V Nrm=Cos(A)*U+Sen(A)*W;
            G.Vertice(P+Nrm*Radio,Nrm,Tono(Tinta(Elegida?0xFFE28E:0xF8A88C),.92+.13*Nrm.Z));
        }
        if(J>0)Une(G,Inicial+(J-1)*L,Inicial+J*L,L);
    }
    Une(G,Inicial+(R.Cantidad-1)*L,Inicial,L);
}
static bool EnRuta(int N,int S,int K)
{
    return K==S||N==1||(N==2&&Izquierda(K)==Izquierda(S));
}
static void Senal(M& G,const FMarco& Marco,int S)
{
    // Cuatro arcos discontinuos de localización. No son un alvéolo a escala.
    const V P=Vec(Muestra(S,0));
    for(int32 I=0;I<4;++I)for(int32 K=0;K<6;++K){
        auto Q=[&](double J){
            const double F=I*Pi*.5+.19+1.19*J/6.;
            return P+(Marco.U*Cos(F)+Marco.W*Sen(F))*.516;
        };
        TramoRecto(G,Q(K),Q(K+1),.033,Tinta(0xFEDD8A),5);
    }
}
// El GLB divide las venas en sólidos tapados. Las secciones de corte
// proceden de intersecciones con sus triángulos, 24 radios por estación.
// El primer contorno sobre la pared 1952 utiliza el ciclo medido del ostio.
static V Contorno(const FRuta& R,int I,int J)
{
    const auto& Q=Perfiles[R.Seccion+I*24+((J%24)+24)%24];
    return V(.001*Q.X,.001*Q.Y,46.+.001*Q.Z);
}
static void ConductoMedido(M& G,const FMarco& Marco,int N,int K,int S)
{
    const auto& R=Rutas[K];
    const bool Activo=K==S;
    const int Inicial=G.V.Num();
    const int L=16,Fila=2*(L+1);
    const C Fuera=Tinta(Activo?0xFA6045:0xDB5146);
    const C Dentro=Tinta(Activo?0xBE483A:0x993938);
    const C BordeCorte=Tinta(Activo?0xFFC085:0xED9580);
    int Previo=-1,Anterior=-1;
    for(int I=0;I<=R.Entrada;++I){
        const auto& Punto=Muestra(K,I);
        if(N==3&&Punto.S<Entrada(K)-3.14)continue;
        if(N==1&&Punto.S<Entrada(K)-4.26)continue;
        if(N==2&&Punto.S<Entrada(K)-6.74)continue;
        const V P=Vec(Punto);
        const V F=Unitario(Marco.Ojo-P);
        int Centro=0;
        double Mejor=-2.;
        for(int J=0;J<24;++J){
            const V Q=Contorno(R,I,J)-P;
            const double Calidad=Dot(Unitario(Q),F);
            if(Calidad>Mejor){Mejor=Calidad;Centro=J;}
        }
        if(Previo>=0){
            int Delta=Centro-Previo;
            if(Delta>12)Delta-=24;
            if(Delta< -12)Delta+=24;
            Centro=(Previo+FMath::Clamp(Delta,-1,1)+24)%24;
        }
        Previo=Centro;
        const int32 Base=G.V.Num();
        for(int J=0;J<=L;++J){
            const int MuestraJ=Centro+4+J;
            const V Exterior=Contorno(R,I,MuestraJ);
            const V Nrm=Unitario(Exterior-P);
            const V Interior=Interp(P,Exterior,.86);
            const double Luz=.91+.17*Nrm.Z-.074*Nrm.Y+.063*Sen(2.61*Punto.S+.74*J);
            const C ColorExt=Tono(J==0||J==L?BordeCorte:Fuera,Luz);
            const C ColorInt=Tono(J==0||J==L?BordeCorte:Dentro,1.13-.14*Nrm.Z);
            G.Vertice(Exterior,Nrm,ColorExt);G.Vertice(Interior,-Nrm,ColorInt);
            if(J&&Anterior>=0)for(int Capa=0;Capa<2;++Capa){
                const int A=Anterior+(J-1)*2+Capa,B=Base+(J-1)*2+Capa;
                Cara(G,A,B,B+2);Cara(G,A,B+2,A+2);
            }
        }
        if(Anterior>=0){
            for(int Canto=0;Canto<2;++Canto){
                const int A=Anterior+Canto*L*2,B=Base+Canto*L*2;
                Cara(G,A,A+1,B);Cara(G,B,A+1,B+1);
            }
        }
        Anterior=Base;
    }
    if(Anterior<0)return;
    for(int J=0;J<L;++J){
        const int A=Inicial+2*J,B=G.V.Num()-Fila+2*J;
        Cara(G,A,A+1,A+2);Cara(G,A+2,A+1,A+3);
        Cara(G,B,B+1,B+2);Cara(G,B+2,B+1,B+3);
    }
}

static M Prepara(int N,int S)
{
    const FRecorte Recorte(N,S);
    M G;
    const int32 Reserva=N<=1?51000:N==2?29000:13000;
    G.V.Reserve(Reserva);G.N.Reserve(Reserva);G.C.Reserve(Reserva);G.I.Reserve(Reserva*6);
    for(const FObjeto& Q:Objetos)Malla(G,Recorte,Q);
    if(N==2)Ligamento(G,S);
    if(N==0)Senal(G,Recorte.Cam,S);
    for(int K=0;K<4;++K){
        if(N==0||EnRuta(N,S,K))ConductoMedido(G,Recorte.Cam,N,K,S);
        if(!EnRuta(N,S,K))continue;
        Anillo(G,K,K==S,N);
        const FRuta& R=Rutas[K];
        const double Radio=K==S?(N==3?.025:N==0?.063:.049):.038;
        const C Color=Tinta(K==S?0xFDE5A3:0xF3B688);
        for(int32 J=0;J<R.Numero-1;++J){
            const auto& A=Muestra(K,J);const auto& B=Muestra(K,J+1);
            if(N<3&&J>=R.Entrada)break;
            if(N==3&&A.S<Entrada(K)-3.14)continue;
            if(N==1&&A.S<Entrada(K)-4.26)continue;
            if(N==2&&A.S<Entrada(K)-6.74)continue;
            TramoRecto(G,Vec(A),Vec(B),Radio,Color,6);
        }
    }
    return G;
}
template<int N,int S>static const M& Datos()
{
    static const M G=Prepara(N,S);
    return G;
}
template<int N>static const M& Enfoque(int S)
{
    if(S==0)return Datos<N,0>();
    if(S==1)return Datos<N,1>();
    if(S==2)return Datos<N,2>();
    return Datos<N,3>();
}
static void Copia(M& G,const M& Fuente)
{
    const int32 Base=G.V.Num();
    G.V.Reserve(Base+Fuente.V.Num()+1800);G.N.Reserve(Base+Fuente.N.Num()+1800);
    G.C.Reserve(Base+Fuente.C.Num()+1800);G.I.Reserve(G.I.Num()+Fuente.I.Num()+7600);
    G.V.Append(Fuente.V);G.N.Append(Fuente.N);G.C.Append(Fuente.C);
    if(Base==0)G.I.Append(Fuente.I);
    else for(int32 K:Fuente.I)G.I.Add(K+Base);
}
static void Flecha(M& G,int S,double S0,double R,C TonoBase)
{
    const V Centro=Trayecto(S,S0);
    const V Dir=Unitario(Trayecto(S,S0+.063)-Trayecto(S,S0-.063));
    const V U=Unitario(Dir^(FMath::Abs(Dir.Z)<.87?V(0.,0.,1.):V(0.,1.,0.))),W=Dir^U;
    constexpr int32 L=7;
    const int32 Inicio=G.V.Num();
    const double Perfil[]={.23,.39,.42,.98,.42};
    const double LargoPerfil[]={-1.15,-1.,-.11,-.095,.93};
    for(int32 J=0;J<5;++J){
        const int32 B=G.V.Num();
        for(int32 I=0;I<L;++I){
            const double A=2.*Pi*I/L;
            const V N=U*Cos(A)+W*Sen(A);
            G.Vertice(Centro+Dir*(R*LargoPerfil[J])+N*(R*Perfil[J]),Unitario(N+Dir*(J<3?0.:.39)),Tono(TonoBase,.78+.081*J));
        }
        if(J)Une(G,B-L,B,L);
    }
    const int32 Fin=G.V.Num();
    G.Vertice(Centro+Dir*(1.62*R),Dir,TonoBase);
    G.Vertice(Centro-Dir*(1.15*R),-Dir,TonoBase);
    for(int32 I=0;I<L;++I){
        Cara(G,Fin,Fin-L+I,Fin-L+(I+1)%L);
        Cara(G,Fin+1,Inicio+I,Inicio+(I+1)%L);
    }
}
static void Flujo(M& G,int N,int S,double Tiempo)
{
    if(!FMath::IsFinite(Tiempo)||FMath::Abs(Tiempo)>1.e7)Tiempo=0.;
    // Señales sucesivas en los dos tramos. Cada 0,8 s reaparece
    // la misma pauta. La escala temporal es de lectura, no una velocimetría.
    const double Ciclo=Tiempo/.8;
    const double Fraccion=Ciclo-FMath::FloorToInt(Ciclo);
    for(int K=0;K<4;++K){
        if(!EnRuta(N,S,K))continue;
        const double A=N==3?FMath::Max(.1,Entrada(K)-2.93):N==1?FMath::Max(.1,Entrada(K)-4.04):
                       N==2?FMath::Max(.1,Entrada(K)-6.52):.118;
        const double B=N==3?Largo(K)-.12:Entrada(K)-.11;
        const int32 Cantidad=N==3?7:N==1?4:6;
        for(int32 I=0;I<Cantidad;++I){
            const double Avance=A+(B-A)*(I+Fraccion)/Cantidad;
            const double R=(K==S?1.:.84)*(N==0?.208:N==1?.163:N==2?.132:.094);
            Flecha(G,K,Avance,R,Tinta(K==S?0xC2FFF0:0xFFEEC5));
        }
    }
}
static void Vena(FAstraDibujo& E,int S,int Seleccion,int Lado,double Fila)
{
    const V P=PuntoVena(S);
    const uint32 Color=S==Seleccion?0xFFE19A:0xFCAC98;
    if(S==0)E.Rotulo(P,TEXT("Vena superior izquierda"),Lado,Fila,Color);
    if(S==1)E.Rotulo(P,TEXT("Vena inferior izquierda"),Lado,Fila,Color);
    if(S==2)E.Rotulo(P,TEXT("Vena superior derecha"),Lado,Fila,Color);
    if(S==3)E.Rotulo(P,TEXT("Vena inferior derecha"),Lado,Fila,Color);
}
static void Rotulos(FAstraDibujo& E,int N,int S)
{
    const bool L=Izquierda(S),Sup=Superior(S);
    const V Pared=N==3?V(.5741,-2.4199,47.0179):V(1.161,-2.741,46.392);
    if(N==0){
        E.Rotulo(V(8.6351,-4.8999,52.0998),TEXT("Pulmón izquierdo"),-1,3.43,0xE7A594);
        E.Rotulo(V(-8.9266,-4.7,51.7003),TEXT("Pulmón derecho"),1,3.43,0xE7A594);
        E.Rotulo(V(.7208,-1.4553,55.1196),TEXT("Tráquea"),L?1:-1,1.26,0xE6CDA5);
        E.Rotulo(Pared,TEXT("Aurícula izquierda"),L?1:-1,-1.7,0xFFAC97);
        Vena(E,S,S,L?-1:1,Sup?.65:-2.64);
    }else if(N==1){
        Vena(E,0,S,-1,2.79);Vena(E,1,S,-1,-1.58);
        Vena(E,2,S,1,2.92);Vena(E,3,S,1,-1.27);
        E.Rotulo(Pared,TEXT("Aurícula izquierda"),1,-3.5,0xFFBA9E);
    }else if(N==2){
        const int32 Lado=L?1:-1;
        Vena(E,L?0:2,S,Lado,1.1);Vena(E,L?1:3,S,Lado,-1.32);
        const V PA=L?V(3.9916,-.9542,49.1437):V(-3.1466,-.8962,47.537);
        const V BR=L?V(4.1795,-2.9047,48.2003):V(-2.9593,-2.7763,48.0531);
        E.Rotulo(PA,TEXT("Arteria pulmonar"),-Lado,3.37,0x94D3F1);
        E.Rotulo(BR,TEXT("Bronquio principal"),-Lado,.92,0xE7D9BB);
        E.Rotulo(PuntoLigamento(S,.5,.49),TEXT("Ligamento pulmonar"),-Lado,-3.37,0xF3C39B);
        if(Sup)E.Rotulo(L?V(8.5002,1.2262,51.4999):V(-7.6998,2.5166,50.9),TEXT("Lóbulo superior"),Lado,3.48,0xEFAD97);
        else E.Rotulo(L?V(7.5,.1798,42.9):V(-5.6999,-.3459,42.3001),TEXT("Lóbulo inferior"),Lado,-3.57,0xEFAD97);
    }else{
        Vena(E,S,S,L?-1:1,Sup?3.22:-.26);
        E.Rotulo(Ostio(S),TEXT("Ostio venoso"),L?-1:1,Sup?.26:-2.36,0xFFE19A);
        E.Rotulo(Pared,TEXT("Pared posterior"),L?1:-1,3.42,0xF49D91);
        E.Rotulo(Trayecto(S,Entrada(S)+.63*(Largo(S)-Entrada(S))),TEXT("Cavidad auricular"),L?1:-1,.87,0xEF9995);
        E.Rotulo(V(2.169,-.200,44.556),TEXT("Válvula mitral"),L?1:-1,-2.88,0xF2CB96);
    }
}
}
FVector Centro(int Vista,int Seleccion){return RetornoVP::Blanco(RetornoVP::Nivel(Vista),RetornoVP::Familia(Seleccion));}
double Alto(int Vista,int Seleccion){return RetornoVP::AltoPlano(RetornoVP::Nivel(Vista),RetornoVP::Familia(Seleccion));}
double Giro(int Vista,int Seleccion){return RetornoVP::Orientacion(RetornoVP::Nivel(Vista),RetornoVP::Familia(Seleccion));}
double Elevacion(int Vista,int Seleccion){return RetornoVP::Inclinacion(RetornoVP::Nivel(Vista),RetornoVP::Familia(Seleccion));}
void Construir(FAstraDibujo& E,double Vista,double Segundos,int Seleccion)
{
    using namespace RetornoVP;
    const int N=Nivel(FMath::FloorToInt(FMath::Clamp(Vista,0.,3.)+.5)),S=Familia(Seleccion);
    auto& G=E.Piel[E.Capa];
    const M& Cuerpo=N==0?Enfoque<0>(S):N==1?Enfoque<1>(S):N==2?Enfoque<2>(S):Enfoque<3>(S);
    Copia(G,Cuerpo);
    Flujo(G,N,S,Segundos);
    Rotulos(E,N,S);
}
#include "AstraEntradaVenas.inl"
}

