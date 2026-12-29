// Anatomy Astra · El ovillo que filtra
// Reconstrucción geométrica explicativa, no segmentación de una biopsia.
// Un asa identificable y el mismo marco cilíndrico desde la cápsula hasta la hendidura.
// Las dos familias de color de los podocitos son convenciones didácticas.
// Las referencias, los calibres y las simplificaciones figuran en Microanatomia.md.
#include "AstraOvilloFocal.h"

namespace AstraOvilloFocal
{
namespace DetalleRenal
{
#include "AstraOvillo5ZYS.inl"
using V=FVector;
using C=FColor;
static constexpr double Pi=3.14159265358979323846;
static constexpr double DosPi=2.*Pi;
static constexpr double Luz=4.570, Endo=4.660, Basal=5.000;
static constexpr double AnchoPaso=.248, Ranura=.038;
static constexpr double Ri=.073, Rj=.070, Filo=.302;
static constexpr uint32 Agua=0x86EEE1, Hem=0xFF9686, Ocre=0xFFCB91, Mar=0x8EDED5, Marfil=0xF3DEC1;
static double Sen(double A){return FMath::Sin(A);}
static double Cos(double A){return FMath::Cos(A);}
static double Satura(double X){return FMath::Clamp(X,0.,1.);}
static double Paso(double A,double B,double X){const double U=Satura((X-A)/(B-A));return U*U*(3.-2.*U);}
static double Ciclo(double T){return T-double(FMath::FloorToInt(T));}
static V Unitaria(const V& P){return P.GetSafeNormal();}
static uint8 Canal(double X){return uint8(FMath::Clamp(X+.5,0.,255.));}
static C Tinta(uint32 X){return AstraColor(X).ToFColor(false);}
static C LuzLocal(C A,double G){return C(Canal(A.R*G),Canal(A.G*G),Canal(A.B*G),255);}
static C Funde(C A,C B,double T)
{
    T=Satura(T);
    return C(Canal(A.R+(B.R-A.R)*T),Canal(A.G+(B.G-A.G)*T),Canal(A.B+(B.B-A.B)*T),255);
}
static V Interp(const V& A,const V& B,double K){return A+(B-A)*K;}
static V Curva(const V& A,const V& B,const V& D,const V& F,double U)
{
    const double T=1.-U;
    return A*(T*T*T)+B*(3.*U*T*T)+D*(3.*U*U*T)+F*(U*U*U);
}

// El borde superior del corte conserva una lámina entera en X y una escalera
// de exposición en U. Esta coordenada es el arco dibujado sobre la cara urinaria.
static V Eje(double X){return V(X,77.-.012*X*X,4.+.15*Sen(.21*X)-.002*X*X);}
static V Radial(double U){return V(0.,Sen(U/Basal),Cos(U/Basal));}
static V Tangente(double U){return V(0.,Cos(U/Basal),-Sen(U/Basal));}
static V Pared(double X,double U,double R){return Eje(X)+Radial(U)*R;}
static double Ondula(double X,double U)
{
    return .032*Sen(4.73*X+1.4*U)+.015*Sen(8.1*X-1.25*U)+.034*Cos(2.88*X+1.07*U)
        +.039*Sen(2.3*X-1.36*U)+.012*Cos(6.7*X+.12+3.4*U);
}
static double Linea(double X,double U){return U+Ondula(X,U);}
static double Surco(double X,int I){return Linea(X,-.014-I*AnchoPaso);}
static double Nudo(int I,double U)
{
    return (double(I)+.5)*.869+.039*Cos(3.27*U+.93*I)+.032*Sen(.75*U+I)
          +.085*Sen(1.18*I-.89*U)+.033*Sen(4.17*I+1.17*U);
}
static V CanalAscendente(double T)
{
    return Curva(V(-145.,0.,25.),V(-117.,0.,25.),V(-102.,3.,14.),V(-74.,0.,14.),T);
}
static V CanalDescendente(double T)
{
    return Curva(V(-74.,0.,-14.),V(-102.,-2.,-14.),V(-117.,0.,-25.),V(-145.,0.,-25.),T);
}

struct FConstructor
{
    FAstraDibujo& Vista;
    FAstraPiel& G;
    double Nivel,Tiempo,Lesion;
    int32 Base()const{return G.V.Num();}
    void Punto(V P,V N,C T){G.Vertice(P,N,T);}
    // En curvas cerradas se respeta la cara externa del parche aun donde
    // una sección pasa de elíptica a plana en el borde de un corte.
    void CaraOrientada(int32 A,int32 B,int32 D)
    {
        const V Normal=(G.V[B]-G.V[A])^(G.V[D]-G.V[A]);
        if(V::DotProduct(Normal,G.N[A]+G.N[B]+G.N[D])<0.)G.Cara(A,D,B);
        else G.Cara(A,B,D);
    }
    void Quad(int32 A,int32 B,int32 D,int32 F,bool Inv=false)
    {
        if(Inv){CaraOrientada(A,D,B);CaraOrientada(A,F,D);}
        else{CaraOrientada(A,B,D);CaraOrientada(A,D,F);}
    }
    void Une(int32 A,int32 B,int32 N,bool Inv=false,bool Cierra=true)
    {
        for(int32 J=0;J<(Cierra?N:N-1);++J){
            const int32 K=J+1==N?0:J+1;
            Quad(A+J,A+K,B+K,B+J,Inv);
        }
    }
    // Perfil celular orientado. Polos únicos para que los extremos no tengan
    // triángulos degenerados. El término axial altera tanto relieve como normales.
    void Elipsoide(V Centro,V Radios,V X,V Z,C Pig,int32 L,int32 H,double Relieve=0.,bool Disco=false)
    {
        if(Radios.GetMin()<.00000001)return;
        Z=Unitaria(Z);
        const V Y=Unitaria(Z^X);
        X=Y^Z;
        const double Q=Disco?.68*.207:1.;
        const int32 Ini=Base();
        Punto(Centro-Z*(Radios.Z*Q),-Z,LuzLocal(Pig,.86));
        for(int32 I=1;I<H;++I){
            const double A=Pi*(double(I)/H-.5),S=Sen(A),R=Cos(A),R2=R*R;
            double F=S,Der=R;
            if(Disco){
                const double V0=.207+2.003*R2-1.123*R2*R2;
                F=.68*S*V0;Der=.68*(R*V0-S*S*2.*R*(2.003-2.246*R2));
            }
            const int32 B=Base();
            for(int32 J=0;J<L;++J){
                const double Ang=DosPi*double(J)/L,K=Cos(Ang),M=Sen(Ang);
                const double Grano=Relieve*R*(.68*Sen(3.*Ang+S)+.32*Cos(5.*Ang-2.*S));
                const V Lateral=X*(K*Radios.X)+Y*(M*Radios.Y);
                V Normal=X*(Der*K/Radios.X)+Y*(Der*M/Radios.Y)+Z*(S/Radios.Z);
                if(Disco)Normal+=Z*(Grano*.11);
                const V P=Centro+Lateral*(R*(1.+Grano))+Z*(Radios.Z*(F+Grano*.26));
                const double Rubor=Disco?.66+.37*R+.13*S:.87+.15*S+Grano*.95;
                Punto(P,Unitaria(Normal),LuzLocal(Pig,Rubor));
            }
            if(I==1){for(int32 J=0;J<L;++J)G.Cara(Ini,B+(J+1)%L,B+J);}
            else Une(B-L,B,L);
        }
        const int32 Fin=Base();
        Punto(Centro+Z*(Radios.Z*Q),Z,LuzLocal(Pig,Disco?.91:1.10));
        for(int32 J=0;J<L;++J)G.Cara(Fin,Fin-L+J,Fin-L+(J+1)%L);
    }
    void Gota(V P,double R,C T,int32 N=6)
    {
        R=FMath::Max(.000003,R);
        Elipsoide(P,V(R,R,.94*R),V(1.,0.,0.),V(0.,0.,1.),T,N,FMath::Max(3,N/2));
    }
    // Un tubo de radio variable con transporte paralelo del marco transversal.
    // Los pulsos viajan a lo largo de la curva. No son un cálculo hemodinámico.
    template<class Ruta>
    void Rama(Ruta Pos,int32 Alto,int32 L,double Inicio,double Fin,C Pig,
              double Semilla,double Amplitud=0.,double Pulso=0.,double Achatado=1.)
    {
        if(Inicio<=.0001||Fin<=.0001)return;
        V U(0.,0.,1.),Eanterior(1.,0.,0.);
        V Pre=Pos(0.),P=Pre;
        for(int32 I=0;I<=Alto;++I){
            const double T=double(I)/Alto;
            const V Sig=I<Alto?Pos(double(I+1)/Alto):P;
            V EjeLocal=Sig-Pre;
            if(!EjeLocal.Normalize())EjeLocal=Eanterior;
            U-=EjeLocal*V::DotProduct(EjeLocal,U);
            if(!U.Normalize()){
                const V Aux=FMath::Abs(EjeLocal.Z)<.85?V(0.,0.,1.):V(0.,1.,0.);
                U=Unitaria(Aux-EjeLocal*V::DotProduct(EjeLocal,Aux));
            }
            const V W=EjeLocal^U;
            const int32 B=Base();
            const double Onda=.5+.5*Cos(DosPi*(T*1.7-Tiempo*.58+Semilla));
            const double R=(Inicio+(Fin-Inicio)*T)*(1.+Amplitud*Sen(Pi*T)*(.65*Sen(14.*T+Semilla)
                          +.28*Cos(27.*T*1.17+Semilla))+.016*(Pulso>.9?Pulso:0.)*Onda*Sen(Pi*T));
            const double Matiz=.91+.10*Sen(9.8*T+Semilla)+Pulso*.23*Onda*Onda*Onda;
            const V D1=P-Pre,D2=Sig-P;
            const V Curvatura=I==0||I==Alto?V(0.,0.,0.):
                (D2-D1)*(2./FMath::Max(.000000000001,D1.SizeSquared()+D2.SizeSquared()));
            for(int32 J=0;J<L;++J){
                const double A=DosPi*J/L,Ac=Cos(A),As=Sen(A);
                const double Rel=Amplitud*.19*Sen(3.*A+5.2*T+Semilla);
                V Normal=U*Ac+W*(As/Achatado);
                if(Achatado!=1.)Normal=Unitaria(Normal);
                const double Fondo=.90+.11*Normal.Z+.06*Normal.Y+Rel;
                V Radio=(U*Ac+W*(As*Achatado))*(R*(1.+Rel));
                const double Interno=V::DotProduct(Curvatura,Radio);
                if(Interno>.74)Radio=Radio*(.74/Interno);
                Punto(P+Radio,Normal,LuzLocal(Pig,Matiz*Fondo));
            }
            if(I>0)Une(B-L,B,L);
            Pre=P;P=Sig;Eanterior=EjeLocal;
        }
    }
    void Lazo(V A,V B,V D,V F,double R,double S,C Pig,int32 H=8,int32 L=7,
              double Semilla=.2,double Pulso=0.,double Relieve=.08)
    {
        Rama([&](double T){return Curva(A,B,D,F,T);},H,L,R,S,Pig,Semilla,Relieve,Pulso);
    }
    void Hematie(V P,double Tam,double Semilla,int32 Resolucion)
    {
        V Z(.69*Sen(1.78*Semilla+.12*Tiempo),1.,1.17*Cos(Semilla+.44*Tiempo));
        const C Pig=Funde(Tinta(0xD52E2F),Tinta(0xF95042),.5+.4*Cos(Semilla));
        Elipsoide(P,V(3.25,3.48,3.52)*Tam,V(1.,0.,.16*Sen(Semilla)),Z,Pig,Resolucion,
                  FMath::Max(6,Resolucion*5/8),.016,true);
    }

    // Las células completas se mantienen dentro del vaso. Se resuelven en
    // coordenadas locales de la luz, con margen en cada unión de segmentos.
    void HematieVascular(bool Entrada,int32 J,double Detalle)
    {
        const double T=Ciclo((Entrada?1.:-1.)*Tiempo*.181+J/7.);
        const double K=.067+.866*T;
        const V P=Entrada?CanalAscendente(K):CanalDescendente(1.-K);
        const double Tam=FMath::Max(.000012,.89*Detalle*Paso(0.,.05,T)*Paso(1.,.95,T));
        Hematie(P+V(0.,.49*Cos(4.2*J),.39*Sen(J*2.37)),Tam,J+1.4,10);
    }
    void HematieEnAsa(int32 J)
    {
        const double T=Ciclo(.138*Tiempo+.25*J+.016+.013*Cos(1.86*J));
        const double X=-15.42+30.84*T,Sem=J*1.63+T*1.74;
        const double Tam=FMath::Max(.000012,.97*Paso(0.,.09,T)*Paso(1.,.91,T));
        const V O=Eje(X);
        const V P=O+V(0.,.43*Cos(Sem),.39*Sen(Sem));
        const int32 Inicio=Base();
        Hematie(P,Tam,Sem,Nivel>=5.74?24:12);
        // La curva del eje se aplica también a las normales por la inversa
        // transpuesta del desplazamiento transversal, sin inflar el hematíe.
        for(int32 I=Inicio;I<Base();++I){
            const double U=G.V[I].X;
            G.V[I]+=Eje(U)-O-V(U-X,0.,0.);
            V& N=G.N[I];
            N.X+=.024*U*N.Y-(.0315*Cos(.21*U)-.004*U)*N.Z;
            N.Normalize();
        }
    }

    // Cápsula parietal en corte. La cara posterior y ambos bordes tienen
    // espesor. La boca derecha se prolonga en la luz del túbulo contorneado.
    static double PoloDer(){return FMath::Asin(24./105.);}
    static double PoloIzq(){return Pi-.414;}
    static double Limbo(double F,int32 Signo)
    {
        return double(Signo)*(1.71+Sen(Pi*(F-PoloDer())/(PoloIzq()-PoloDer()))*
               (.054*Sen(F*4.18+Signo)+.06*Cos(F*7.1-Signo)));
    }
    static V Casco(double F,double A){return V(Cos(F),-Sen(F)*Cos(A),Sen(F)*Sen(A));}
    static double RelieveCasco(double F,double A)
    {
        return Sen(Pi*(F-PoloDer())/(PoloIzq()-PoloDer()))*
               (.52*Sen(12.*F+3.*A)+.58*Cos(9.*A-4.*F)+.39*Sen(6.*F-8.*A)-1.72);
    }
    void Capsula(bool Mini,double Detalle)
    {
        const int32 H=Mini?10:34,L=Mini?10:24;
        const C Exterior=Tinta(0xE9B997),Perfil=Tinta(0xF1CDA2),Interior=Tinta(0x8D6156);
        const double F0=PoloDer(),F1=PoloIzq();
        for(int32 Cara=0;Cara<2;++Cara){
            for(int32 I=0;I<=H;++I){
                const double F=F0+(F1-F0)*I/H,MinA=Limbo(F,-1),MaxA=Limbo(F,1);
                const int32 B=Base();
                for(int32 J=0;J<=L;++J){
                    const double A=MinA+(MaxA-MinA)*J/L;
                    const V N=Casco(F,A);
                    const double R=(Cara?101.:105.)+RelieveCasco(F,A);
                    const double Mancha=Sen(15.*A+F*4.)*Cos(3.6*A-17.*F);
                    const double LuzP=.92+.18*N.Z+.075*Mancha+.09*Cos(19.1*F-4.4*A);
                    const double Prof=1.-.33*Cos(A)*Cos(A);
                    Punto(N*R,Cara?-N:N,LuzLocal(Cara?Interior:Exterior,LuzP*(Cara?Prof:1.)));
                }
                if(I)Une(B-L-1,B,L+1,Cara!=0,false);
            }
        }
        for(int32 Signo:{-1,1}){
            for(int32 I=0;I<=H;++I){
                const double F=F0+(F1-F0)*I/H,A=Limbo(F,Signo);
                const V N=Casco(F,A),Dir=V(0.,Sen(A),Cos(A))*double(Signo);
                const double R=RelieveCasco(F,A);
                const int32 B=Base();
                for(int32 J=0;J<4;++J){
                    const double K=double(J)/3.;
                    const V Normal=Unitaria(Dir+N*((K-.5)*.83));
                    const double M=.87+.10*Sen(F*29.+J*.73)+.14*K;
                    Punto(N*(101.+R+4.*K)+Dir*(.48*Sen(Pi*K)),Normal,LuzLocal(Perfil,M));
                }
                if(I)Une(B-4,B,4,Signo>0,false);
            }
            if(Detalle>.04){
                for(int32 I=0;I<16;++I){
                    const double F=F0+.05+(F1-F0-.13)*(I+.3+.17*Sen(I*7.))/16.;
                    const double A=Limbo(F,Signo)-.018*Signo;
                    const V N=Casco(F,A),Dir=V(0.,Sen(A),Cos(A))*double(Signo);
                    const V P=N*(102.3+RelieveCasco(F,A))+Dir*2.36;
                    Elipsoide(P,V(2.25,.71,.39)*Detalle,N^Dir,Dir,Tinta(0x995D56),7,3,.08);
                }
            }
        }
        // Los dos labios convergen en el polo vascular. La abertura es común
        // a la aferente y la eferente, sin cerrar ficticiamente sus luces.
        if(!Mini){
            const V Normal=V(-1.,0.,0.);
            for(int32 J=0;J<=L;++J){
                const double A=-1.71+3.42*J/L;
                const int32 B=Base();
                const V U=Casco(F1,A);
                Punto(U*101.,Normal,Interior);Punto(U*105.,Normal,Perfil);
                if(J)Quad(B-2,B-1,B+1,B);
            }
        }
    }

    void Proximal(bool Mini,double Detalle)
    {
        const int32 H=Mini?3:13,L=Mini?9:22;
        for(int32 Cara=0;Cara<2;++Cara){
            for(int32 I=0;I<=H;++I){
                const double F=double(I)/H,RF=Cara?101.:105.;
                const double X=RF*Cos(PoloDer())+(145.-RF*Cos(PoloDer()))*F;
                const double R0=RF*Sen(PoloDer());
                const double R=R0+((Cara?11.:24.)-R0)*Paso(0.,.43,F);
                const int32 B=Base();
                for(int32 J=0;J<=L;++J){
                    const double A=-1.71+3.42*J/L;
                    const V N(0.,-Cos(A),Sen(A));
                    const double S=Sen(Pi*F),Rel=S*(.55*Sen(A*9.+F)+.48*Cos(F*20.2));
                    const C K=Cara?Tinta(0x7B4840):Funde(Tinta(0xD4865C),Tinta(0xE9B997),1.-Paso(.0,.23,F));
                    Punto(V(X,0.,0.)+N*(R+Rel),Cara?-N:N,LuzLocal(K,.96+.10*Rel));
                }
                if(I)Une(B-L-1,B,L+1,Cara==0,false);
            }
        }
        for(int32 Signo:{-1,1}){
            const double A=1.71*Signo;
            const V N(0.,-Cos(A),Sen(A)),Normal=V(0.,Sen(A),Cos(A))*double(Signo);
            for(int32 I=0;I<=H;++I){
                const double F=double(I)/H;
                const int32 B=Base();
                for(int32 J=0;J<=5;++J){
                    const double K=double(J)/5.,RF=101.+4.*K;
                    const double X=RF*Cos(PoloDer())+(145.-RF*Cos(PoloDer()))*F;
                    const double R0=RF*Sen(PoloDer());
                    const double R=R0+(11.+13.*K-R0)*Paso(0.,.43,F);
                    const double RelieveBorde=Sen(Pi*F)*(.55*Sen(A*9.+F)+.48*Cos(F*20.2));
                    const C Mat=Funde(Tinta(0xC57E59),Tinta(0xECC290),K);
                    Punto(V(X,0.,0.)+N*(R+RelieveBorde)+.95*Sen(Pi*K)*Normal,Normal,LuzLocal(Mat,.92+.11*Cos(K+20.*F)));
                }
                if(I)Une(B-6,B,6,Signo<0,false);
            }
            if(Detalle>.02){
                for(int32 J=0;J<4;++J){
                    const double X=114.2+8.4*J;
                    Elipsoide(V(X,0.,0.)+N*(17.1+1.2*Cos(J*.7))+Normal*.36,
                       V(2.0,2.55,1.18)*Detalle,V(1.,0.,0.),Normal,Tinta(0x874751),8,5,.07);
                    if(J>0)Lazo(V(X-4.,0.,0.)+N*11.7,V(X-5.,0.,0.)+N*14.6+Normal*.79,
                       V(X-3.4,0.,0.)+N*19.84+Normal*1.4,V(X-4.16,0.,0.)+N*24.,
                       .32*Detalle,.23*Detalle,Tinta(0xB47258),5,5);
                }
                for(int32 J=0;J<27;++J){
                    const double X=116.+1.06*J;
                    const V P=V(X,0.,0.)+N*(11.1+.54*Cos(X*.49));
                    const V D=N*(-1.43-.37*Sen(J*4.5))+V(.26*Cos(J*1.76),0.,0.);
                    Lazo(P,P+D*.35,P+D*.77,P+D,.42*Detalle,.18*Detalle,Tinta(0xF3C692),2,4);
                }
            }
        }
        if(Detalle>.05){
            for(int32 J=0;J<6;++J){
                const double T=Ciclo(Tiempo*.25+J/6.);
                Gota(V(98.+47.*T,3.*Sen(6.*T+J),4.7*Cos(3.7*J+T)),1.36*Detalle,Tinta(Agua),7);
            }
        }
    }

    void Arteriola(bool Entrada,bool Mini,double Detalle)
    {
        const double Ext=Entrada?11.:8.5,Int=Entrada?7.5:5.5;
        const C Pig=Tinta(Entrada?0xC54F40:0xA34447),Perfil=Tinta(Entrada?0xE88B71:0xD4756A);
        const auto CentroV=[&](double T){return Entrada?CanalAscendente(T):CanalDescendente(1.-T);};
        if(Mini){Rama(CentroV,6,6,Ext,Ext,Pig,.31,.046,1.);return;}
        const int32 H=23,L=16;
        for(int32 Cara=0;Cara<2;++Cara){
            for(int32 I=0;I<=H;++I){
                const double T=double(I)/H;
                const V P=CentroV(T);
                const double Ventana=Detalle*1.13*Paso(.04,.22,T)*Paso(.84,.66,T);
                const double R=(Cara?Int:Ext)*(1.+.045*Sen(Pi*T)*Cos(T*12.));
                const int32 B=Base();
                for(int32 J=0;J<=L;++J){
                    const double A=Ventana+(DosPi-2.*Ventana)*J/L;
                    const V N(0.,Cos(A),Sen(A));
                    const double Ganancia=.93+.065*Sen(3.44*A+T*21.)+.14*N.Z+.098*Cos(T*65.+2.*A);
                    Punto(P+N*R,Cara?-N:N,LuzLocal(Cara?Tinta(0x591E2C):Pig,Ganancia));
                }
                if(I)Une(B-L-1,B,L+1,Cara!=0,false);
            }
        }
        for(int32 Signo:{-1,1}){
            for(int32 I=0;I<=H;++I){
                const double T=double(I)/H;
                const V P=CentroV(T);
                const double A=Signo*Detalle*1.13*Paso(.04,.22,T)*Paso(.84,.66,T);
                const V N(0.,Cos(A),Sen(A)),F=V(0.,Sen(A),-Cos(A))*double(Signo);
                const int32 B=Base();
                for(int32 J=0;J<3;++J){
                    const double K=.5*J,R=(Int+(Ext-Int)*K)*(1.+.045*Sen(Pi*T)*Cos(T*12.));
                    Punto(P+N*R,Unitaria(F+.38*(K-.5)*N),LuzLocal(Perfil,(.74+.26*K)*(.95+.10*Cos(39.*T))));
                }
                if(I)Une(B-3,B,3,Signo<0,false);
            }
        }
        if(Detalle<.01)return;
        for(int32 J=0;J<7;++J)HematieVascular(Entrada,J,Detalle);
        for(int32 J=0;J<12;++J){
            const double T=.07+.076*J,K=J%2?1.:-1.;
            const double A=K*(.55+Detalle*1.13*Paso(.04,.22,T)*Paso(.84,.66,T));
            const V N(0.,Cos(A),Sen(A));
            const V P=CentroV(T)+N*(Ext*(1.+.045*Sen(Pi*T)*Cos(T*12.)));
            Elipsoide(P,V(2.76,1.01,.49)*Detalle,V(.22,-N.Z,N.Y),N,Tinta(0x822F43),7,3,.05);
        }
    }

    void Cubierta(V P,V Afuera,V Direccion,double Tam,double K,int32 Familia)
    {
        if(Tam<.08)return;
        const V Z=Unitaria(Afuera),Y=Unitaria(Z^Direccion),X=Y^Z;
        const C Piel=Funde(Tinta(0xAA7772),Tinta(0xE6B47F),.5+.46*Sen(1.81*Familia));
        const V Centro=P+Z*(5.02+Tam*1.01);
        Elipsoide(Centro,V(5.84,4.41,2.38)*Tam,X,Z,Piel,10,6,.17);
        const V Nucleo=Centro+Z*(1.83*Tam)-X*(1.05*Tam)+Y*(.56*Tam);
        Elipsoide(Nucleo,V(2.71,1.93,.92)*Tam,X,Z,Tinta(0xA15D61),7,3,.09);
        for(int32 J=0;J<4;++J){
            const double Signo=J%2?1.:-1.,Mano=J<2?1.:-1.;
            const V A=Centro+X*(Signo*2.45*Tam)+Y*(Mano*1.4*Tam);
            const V D=P+X*(Signo*(5.13+1.28*Cos(K+J)))+Z*2.94+Y*(Mano*3.72);
            Lazo(A,A+X*(2.38*Signo*Tam)+Y*Mano,D+Z*2.18-Y*Mano,D,1.89*Tam,.66*Tam,
                 Piel,5,6,K+.7*J);
            Gota(D,.67*Tam,Piel,6);
        }
    }
    void Lobulo(int32 I,bool Mini,double Detalle,double Ambiente)
    {
        // Una vía de entrada y otra de salida para cada sector. Entre ambas
        // hay trayectos paralelos y uniones compartidas. Cada extremo vuelve
        // a tocar el primer o el último punto de otro segmento del mismo árbol.
        const double T=I*Pi/3.+.075*Sen(I*2.9),Z=Cos(T),Y=Sen(T);
        const V F(0.,Z,Y),H(0.,-Y,Z);
        const double Fase=1.783*I,U=I==0?.63:1.;
        const auto Q=[&](double X,double R,double A){
            const double Ruido=Fase+.07*X+.041*R+.09*A;
            // Los lóbulos se pliegan en distintas direcciones manteniendo
            // las bifurcaciones comunes y los dos extremos del asa de estudio.
            const double DX=U*(5.17*Cos(Ruido)+3.74*Sen(.093*R+Fase*1.18-.05*X));
            const double DR=U*(3.62*Sen(Ruido)+3.91*Cos(.118*X-.17*A+Fase));
            const double DA=U*(5.83*Cos(.83*Ruido)+5.26*Sen(.091*X+.082*R+2.7*Fase));
            const double W=U*(.19*Sen(.054*X+Fase)+.147*Cos(.067*R-1.8*Fase));
            return V(X+DX,0.,0.)+F*((R+DR)*Cos(W)-(A+DA)*Sen(W))
                +H*((R+DR)*Sen(W)+(A+DA)*Cos(W));
        };
        const V A=CanalAscendente(1.),B=CanalDescendente(0.);
        const V S=Q(-39.,35.,12.),R=Q(-39.,34.,-12.);
        const V D=Q(23.,39.,14.),E=Q(22.,39.,-14.);
        const V A1=Q(-35.,57.,22.),A2=Q(-2.,67.,25.),A3=Q(41.,53.,24.);
        const V B1=Q(-38.,57.,-18.),B2=Q(7.,69.,-22.),B3=Q(41.,54.,-23.);
        const V P1=I?Q(-19.,68.,6.):Eje(-17.4),P2=I?Q(19.,71.,-1.):Eje(17.4);
        const C Sombra=Tinta(0x130F1A);
        const double Cerca=.71+.29*Z;
        const C Ar=Funde(Sombra,Tinta(0xCA5847),Ambiente*Cerca);
        const C Re=Funde(Sombra,Tinta(0x9E3545),Ambiente*Cerca);
        const C Sang=Funde(Sombra,Tinta(I%2?0xB33C41:0xBF4341),Ambiente*Cerca);
        const C Rico=Funde(Sombra,Tinta(0xDC6953),Ambiente*Cerca);
        const int32 L=Mini?5:9,N=Mini?3:8;
        auto Vaso=[&](V Desde,V Gui1,V Gui2,V Hasta,double R1,double R2,C Color,double Semilla){
            Lazo(Desde,Gui1,Gui2,Hasta,R1,R2,Color,N,L,Fase+Semilla,.66,.19);
        };
        Vaso(A,V(-60.,0.,18.)+F*16.,S-F*11.-V(8.,0.,0.),S,7.6,6.3,Ar,.1);
        Vaso(R,R-F*17.-V(8.,0.,0.),B+F*13.+V(9.,0.,0.),B,5.7,6.4,Re,.68);
        Vaso(S,Q(-25.,28.,18.),Q(4.,43.,10.),D,6.4,5.8,Ar,.31);
        Vaso(E,Q(-1.,49.,-9.),Q(-17.,24.,-16.),R,5.4,5.9,Re,.45);
        Vaso(D,Q(44.,28.,17.),Q(73.,24.,9.),Q(71.,29.,0.),5.65,5.11,Ar,.29);
        Vaso(Q(71.,29.,0.),Q(69.,31.,-15.),Q(42.,27.,-17.),E,5.11,5.4,Re,.66);
        const V Tan1=I?V(12.,0.,0.):V(10.,4.2,.41),Tan2=I?V(13.,0.,0.):V(10.,-4.2,-.70);
        Vaso(S,Q(-28.,47.,6.),P1-Tan1,P1,5.3,5.,Rico,.21);
        Vaso(P2,P2+Tan2,Q(41.,49.,-6.),E,5.,5.28,Sang,.65);
        if(I)Vaso(P1,P1+V(11.,0.,0.)+H*9.,P2-V(14.,0.,0.)-H*11.,P2,5.,5.,Rico,.42);
        if(Mini){
            Vaso(S,Q(-32.,66.,32.),Q(32.,64.,34.),D,5.45,5.45,Sang,.64);
            Vaso(E,Q(35.,64.,-35.),Q(-32.,68.,-26.),R,5.4,5.35,Re,.85);
            return;
        }
        Vaso(S,Q(-57.,43.,19.),Q(-55.,52.,25.),A1,5.4,5.1,Ar,.01);
        Vaso(A1,Q(-28.,73.,13.),Q(-11.,51.,39.),A2,5.1,4.88,Sang,.27);
        Vaso(A2,Q(13.,79.,10.),Q(24.,55.,37.),A3,4.88,4.91,Rico,.54);
        Vaso(A3,Q(65.,48.,12.),Q(41.,39.,19.),D,4.91,5.25,Ar,.78);
        Vaso(E,Q(38.,37.,-23.),Q(62.,43.,-20.),B3,5.34,5.2,Re,.11);
        Vaso(B3,Q(21.,76.,-10.),Q(29.,51.,-41.),B2,5.2,5.15,Sang,.35);
        Vaso(B2,Q(-6.,77.,-10.),Q(-18.,47.,-39.),B1,5.15,5.3,Re,.63);
        Vaso(B1,Q(-61.,53.,-16.),Q(-49.,40.,-10.),R,5.3,5.6,Re,.95);
        // Anastomosis adicionales entre los dos haces de cada lóbulo.
        Vaso(A1,Q(-59.,56.,10.),Q(-67.,41.,-5.),B1,4.6,4.9,Sang,.4);
        Vaso(A3,Q(66.,34.,11.),Q(54.,61.,-6.),B3,4.74,5.04,Sang,.74);
        Vaso(D,Q(30.,26.,5.),Q(26.,16.,-11.),E,5.16,4.94,Re,.15);
        // Cerrar cada unión en el lado convexo de la bifurcación. En el asa
        // de estudio el cuello se solapa con el cilindro, sin taponar su luz.
        auto Junta=[&](V P,double Radio,C Pig){
            Elipsoide(P,V(Radio,Radio,.99*Radio),V(1.,0.,0.),V(0.,0.,1.),LuzLocal(Pig,.95),9,6,.024);
        };
        Junta(S,6.58,Ar);Junta(R,6.08,Re);Junta(D,5.87,Ar);Junta(E,5.6,Re);
        Junta(A1,5.32,Sang);Junta(A2,5.18,Sang);Junta(A3,5.24,Ar);
        Junta(B1,5.62,Re);Junta(B2,5.41,Re);Junta(B3,5.45,Sang);
        Junta(Q(71.,29.,0.),5.28,Ar);
        if(I){Junta(P1,5.18,Rico);Junta(P2,5.18,Rico);}
        if(Detalle>.035){
            const V X(1.,0.,0.);
            const double S0=Detalle*(.97+.13*Sen(I));
            Cubierta(A1,F+H*.3,X+F*.31,S0,Fase,I+1);
            Cubierta(A2,F+H*.47,X-F*.2,S0*1.09,Fase+1.,I+2);
            Cubierta(A3,F+X*.54,X-F*.52,S0,Fase+2.,I+3);
            Cubierta(B1,F-H*.31,X,S0*1.06,Fase+3.,I+4);
            Cubierta(B2,F-H*.39,X-F*.21,S0*1.09,Fase+4.,I+5);
            Cubierta(B3,F+X*.71,X-F*.51,S0*.95,Fase+5.,I+6);
            const V C1=Curva(A1,Q(-59.,56.,10.),Q(-67.,41.,-5.),B1,.53);
            const V C2=Curva(A3,Q(66.,34.,11.),Q(54.,61.,-6.),B3,.45);
            Cubierta(C1,F-X*.44,H,S0,Fase+6.,I+7);
            Cubierta(C2,F+X*.47,H+F*.37,S0*1.08,Fase+7.,I+8);
            if(I)Cubierta(P2,F,X,S0*1.03,Fase+8.,I+9);
            const V Fija=Q(-7.,33.,0.);
            Elipsoide(Fija,V(23.,13.,15.)*Detalle,X,F,Funde(Sombra,Tinta(0x794041),Ambiente),10,5,.12);
        }
    }

    void Ovillo(bool Mini,double Detalle,double Ambiente)
    {
        if(Nivel<5.72){
            Capsula(Mini,Detalle);
            Proximal(Mini,Detalle);
            Arteriola(true,Mini,Detalle);
            Arteriola(false,Mini,Detalle);
            for(int32 I=0;I<2;++I){
                const V P=I?CanalDescendente(0.):CanalAscendente(1.);
                Elipsoide(P,V(15.,14.,11.2),V(1.,0.,0.),V(0.,0.,1.),
                    Tinta(I?0x8B3442:0xB74742),Mini?7:12,Mini?4:7,.06);
            }
        }
        const double D=Detalle*Paso(5.73,5.24,Nivel);
        if(Nivel<5.782)for(int32 I=0;I<6;++I)Lobulo(I,Mini,D,Ambiente);
        if(Detalle>.03&&Nivel<5.65){
            // Señal de dirección en el espacio de Bowman hasta el polo urinario.
            for(int32 J=0;J<17;++J){
                const double Q=Ciclo(.134*Tiempo+.618034*J);
                const double Signo=J%2?1.:-1.;
                const double A=Signo*(1.-Q)*(2.21+.24*Sen(1.74*J));
                const double H=10.1+5.4*Cos(2.35*J+Q);
                const double R=92.6+1.47*Cos(J+Q*.27)+5.4*Paso(.74,1.,Q);
                const V P(R*Cos(A),H*.57,R*Sen(A));
                Gota(P,Detalle*(1.21+.25*Sen(1.7*J))*Paso(0.,.09,Q),Tinta(Agua),6);
            }
        }
    }

    static constexpr int32 FilasPoros=8;
    static constexpr int32 MitadPoros=26;
    static constexpr double Borde=Filo+FilasPoros*2.*Rj;
    static constexpr double Medio=MitadPoros*2.*Ri;

    void Banda(double Desde,double Hasta,double Ua,double Ub,double R,C Pig,int32 H,int32 L,bool Dentro)
    {
        for(int32 I=0;I<=H;++I){
            const double X=Desde+(Hasta-Desde)*I/H;
            const V Dir(1.,-.024*X,.0315*Cos(.21*X)-.004*X);
            const int32 B=Base();
            for(int32 J=0;J<=L;++J){
                const double U=Ua+(Ub-Ua)*J/L;
                const V N=Unitaria(Dir^Tangente(U));
                const double Relieve=.95+.07*Sen(2.2*U+.42*X)*Cos(.74*X-U*.18)+.06*Sen(5.13*X+U*.9);
                const double T=Dentro?.80+.17*Cos(U*.46):.95+.105*N.Z;
                Punto(Pared(X,U,R),Dentro?-N:N,LuzLocal(Pig,Relieve*T));
            }
            if(I)Une(B-L-1,B,L+1,Dentro!=(Ub>Ua),false);
        }
    }
    void Labio(double U,double R0,double R1,C Pig,int32 H,int32 L,bool Superior,double Ancho=19.)
    {
        for(int32 I=0;I<=H;++I){
            const double X=Ancho*(2.*I/H-1.);
            const int32 B=Base();
            for(int32 J=0;J<=L;++J){
                const double K=double(J)/L;
                const double Ond=.018*Sen(22.1*X-K*9.3)+.015*Cos(45.*K+X*7.);
                const double Rug=Sen(K*Pi)*(.014+.21*Ond);
                const V N=Unitaria(Tangente(U)*(Superior?1.:-1.)+Radial(U)*(.26*(K-.5)+Ond));
                const V P=Pared(X,U+(Superior?Rug:-Rug),R0+(R1-R0)*K);
                const double Ganancia=.91+.147*Sen(9.40*K+.47*Cos(4.1*X))+.066*Sen(7.42*X+2.*K)+1.9*Ond;
                Punto(P,N,LuzLocal(Pig,Ganancia));
            }
            if(I)Une(B-L-1,B,L+1,!Superior,false);
        }
    }
    // La retícula se curva conservando el perímetro exterior. Los centroides
    // del recorrido del filtrado se toman de la misma transformación.
    static double DesfaseX(double X,double U)
    {
        return Paso(Medio,Medio-.48,FMath::Abs(X))*
               (.033*Sen(3.8*U+1.6*X)+.014*Cos(7.1*U-2.02*X));
    }
    static double DesfaseU(double X,double U)
    {
        return Sen(Pi*(U-Filo)/(Borde-Filo))*(.032*Sen(3.28*X+1.8*U)+.012*Cos(6.2*X-1.84*U));
    }
    static double CentroX(int32 I,int32 J)
    {
        const double X=(2.*I+1.)*Ri,U=Filo+(2.*J+1.)*Rj;
        return X+DesfaseX(X,U)+.011*Sen(I*3.1+J*2.7)+.006*Cos(2.4*J);
    }
    static double CentroU(int32 I,int32 J)
    {
        const double X=(2.*I+1.)*Ri,U=Filo+(2.*J+1.)*Rj;
        return U+DesfaseU(X,U)+.013*Cos(4.13*I+.82*J);
    }
    void Fenestras(int32 Cantidad)
    {
        // Contornos exteriores cuadrados compartidos y canal interior abierto
        // por ambas caras de la célula. No se pinta el poro sobre una superficie.
        struct FPuntoPoro{double X,U,MX,MU;};
        FPuntoPoro Circulo[12];
        const int32 L=Nivel<6.34?8:12;
        for(int32 K=0;K<L;++K){
            const double A=DosPi*K/L+(L==8?0.:Pi/12.);
            const double X=Cos(A),U=Sen(A),S=FMath::Max(FMath::Abs(X),FMath::Abs(U));
            Circulo[K]={X,U,X/S,U/S};
        }
        const C Pig=Tinta(0xE18F75),LuzBorde=Tinta(0xFFB38C),Int=Tinta(0x743143),BasePoro=Tinta(0x361A2C);
        for(int32 I=-Cantidad;I<Cantidad;++I){
            for(int32 J=0;J<FilasPoros;++J){
                const double OX=(2.*I+1.)*Ri,OU=Filo+(2.*J+1.)*Rj;
                const double X0=CentroX(I,J),U0=CentroU(I,J);
                const double R=.0378+.0021*Cos(2.18*I-4.39*J);
                const double T=.91+.065*Sen(5.94*I+1.3*J)+.053*Cos(2.07*I+.65*J);
                const V EX(1.,0.,0.);
                double XExt[12],UExt[12];
                for(int32 K=0;K<L;++K){
                    const double X=OX+Ri*Circulo[K].MX,U=OU+Rj*Circulo[K].MU;
                    XExt[K]=X+DesfaseX(X,U);UExt[K]=U+DesfaseU(X,U);
                }
                for(int32 Ronda=0;Ronda<5;++Ronda){
                    const int32 B=Base();
                    for(int32 K=0;K<L;++K){
                        const FPuntoPoro& A=Circulo[K];
                        const bool Cuadro=Ronda==0||Ronda==4;
                        const double F=Ronda==1?R+.009:R;
                        const double X=Cuadro?XExt[K]:X0+F*A.X;
                        const double U=Cuadro?UExt[K]:U0+F*A.U;
                        const double H=Ronda==0?Endo:Ronda==1?Endo+.006:Ronda==2?Endo-.009:Luz;
                        const V N=Radial(U),Tg=Tangente(U);
                        const V Hacia=-(EX*A.X+Tg*A.U);
                        const V Normal=Ronda==0?N:Ronda==1?Unitaria(N+.36*Hacia):
                            Ronda==2?Unitaria(.12*N+Hacia):Ronda==3?Unitaria(Hacia-.27*N):-N;
                        const C Mat=Ronda==0?Pig:Ronda==1?LuzBorde:Ronda==2?Int:Ronda==3?BasePoro:Int;
                        Punto(Eje(X)+N*H,Normal,LuzLocal(Mat,T));
                    }
                    if(Ronda)Une(B-L,B,L);
                }
            }
        }
    }
    void CopiaEstatica(const FAstraPiel& Datos)
    {
        const int32 Desplazamiento=Base();
        G.V.Append(Datos.V);G.N.Append(Datos.N);G.C.Append(Datos.C);
        G.I.Reserve(G.I.Num()+Datos.I.Num());
        for(int32 Indice:Datos.I)G.I.Add(Indice+Desplazamiento);
    }
    void PorosDeDetalle()
    {
        // El paño perforado no cambia de un cuadro al siguiente. Se almacena
        // una geometría inmutable por módulo, sin conservar ninguna vista externa.
        static const FAstraPiel Datos=[&](){
            FAstraPiel Piso;
            FConstructor Generador{Vista,Piso,7.,0.,0.};
            Generador.Fenestras(MitadPoros);
            return Piso;
        }();
        CopiaEstatica(Datos);
    }
    void Glucocaliz(double Detalle)
    {
        if(Detalle<=.01)return;
        const C Pig=Tinta(0xB76772);
        for(int32 J=-52;J<=52;++J){
            const double X=.0727*J+.016*Sen(J*19.02);
            const double A=.11+.051*Cos(J*1.222)+.09*Ciclo(J*.3845);
            const double U=Borde-.012-.01*Cos(J*2.52);
            const V P=Pared(X,U,Luz+.005);
            const V R=Pared(X+.037*Sen(4.41*J+Tiempo*.42),U+.052*Cos(.92*J),Luz-Detalle*A);
            const V D=Interp(P,R,.62)+V(.017*Cos(.59*J),.012,0.);
            Lazo(P,P+V(-.01,.01,-.035),D,R,.0092*Detalle,.004*Detalle,Pig,3,4,J,0.,0.);
            if(J%2==0){
                const V Q=R+V(.037*Sen(J*.82),.027,.023);
                Lazo(D,D,Q,Q,.0051*Detalle,.0036*Detalle,Tinta(0xDE9182),2,4,J,0.,0.);
            }
        }
    }
    void MatrizBasal(double Detalle)
    {
        if(Detalle<=.01)return;
        const C A=Tinta(0xE6BF88),B=Tinta(0xF9D8A1),D=Tinta(0x98734F);
        // Sección de la matriz continua. Tramas irregulares, sin túneles
        // ficticios que prolonguen cada fenestra hasta una hendidura.
        for(int32 J=0;J<8;++J){
            const double Med=Endo+.056+.228*J/7.;
            const C Mat=J%4==0?B:J%4==1?D:A;
            Rama([&](double T){
                const double X=-4.35+8.70*T;
                return Pared(X,Filo+.018+.011*Sen((9.2+J)*X+2.3*J),Med+.028*Sen((7.2+.76*J)*X+2.1*J)+.021*Cos((5.1+.41*J)*X+1.3*J));
            },108,4,.0068*Detalle,.0087*Detalle,Mat,.38*J,.02);
        }
        for(int32 J=-17;J<=17;++J){
            const double X=.205*J+.043*Cos(3.5*J);
            const double D1=.081+.058*Sen(J*1.82);
            const V P=Pared(X,Filo+.021,Endo+.02+D1),Q=Pared(X+.164*Sen(.63+J*4.2),Filo+.025,Endo+.22+.083*Cos(J*.76));
            Lazo(P,P+V(.073,-.009,.017),Q-V(.082,-.009,.013),Q,
                 .0066*Detalle,.0056*Detalle,J%2?A:D,5,4,J);
        }
    }

    void Asa(bool Mini,double Corte,double Detalle)
    {
        if(Mini){
            Rama([&](double T){return Eje(-19.+38.*T);},5,7,5.,5.,Tinta(0xD06652),.75,.01,.8);
            return;
        }
        const double Inferior=-Basal*(Pi+.305);
        // La ventana revela la pared interna en vez de dejar dos bocas ciegas.
        const double Ancho=19.+32.*Paso(5.78,5.94,Nivel)*Paso(6.31,6.06,Nivel);
        const int32 H=Nivel>5.45?(Ancho>20.?92:40):18,L=Nivel>5.45?24:10;
        const C Sangre=Tinta(0x822E39),Piel=Tinta(0xC56A54),Matriz=Tinta(0xC8A569);
        Banda(-Ancho,Ancho,Filo,Inferior,Basal,Funde(Piel,Tinta(0xA57A50),Paso(5.78,6.43,Nivel)),H,L,false);
        Banda(-Ancho,Ancho,Filo,Inferior,Luz,Sangre,H,L,true);
        // Encima, el borde de la membrana deja ver la cara del endotelio.
        Labio(Filo,Endo,Basal,Matriz,Nivel>=6.25?156:H,Nivel>=6.25?8:3,true,Ancho);
        Labio(Inferior,Luz,Endo,Tinta(0xE08D74),H,1,false,Ancho);
        Labio(Inferior,Endo,Basal,Matriz,H,3,false,Ancho);
        Labio(Borde,Luz,Endo,Tinta(0xBD6F60),H,2,true,Ancho);
        const int32 Cantidad=Nivel<5.9||Nivel>7.24?0:Nivel<6.34?9:MitadPoros;
        const double Largo=Cantidad*2.*Ri;
        for(int32 Signo:{-1,1}){
            const double X0=Signo<0?-Ancho:Largo,X1=Signo<0?-Largo:Ancho;
            Banda(X0,X1,Filo,Borde,Endo,Tinta(0xE38D75),H/2,4,false);
            Banda(X0,X1,Filo,Borde,Luz,Sangre,H/2,4,true);
        }
        if(Cantidad==MitadPoros)PorosDeDetalle();
        else if(Cantidad)Fenestras(Cantidad);
        if(Nivel<7.21){Glucocaliz(Detalle);MatrizBasal(Detalle);}
        // Se retira la pared anterior del asa de manera reversible.
        if(Corte<.999){
            const double Abierto=Filo+(DosPi*Basal+Inferior-Filo)*Corte;
            Banda(-Ancho,Ancho,Abierto,DosPi*Basal+Inferior,Basal+.009,Piel,H,14,false);
        }
        for(int32 J=0;J<4;++J)HematieEnAsa(J);
    }

    static C Celula(int32 I)
    {
        // Los colores permiten seguir qué pedicelo pertenece a cada célula.
        return Tinta((I&1)?0xEEAF67:0x69BEB1);
    }
    // En el borramiento se retraen algunos dedos y se alargan lateralmente
    // sus vecinos. El límite de cada par se calcula una vez en el mismo arco.
    // La primera hendidura conserva su eje entre las dos condiciones.
    double CambioDePar(int32 CentroFila,int32 Par)const
    {
        if(Par==0)return 0.;
        const double Signo=(Par+CentroFila)%2?1.:-1.;
        return Signo*Paso(.05+.17*Ciclo(Par*.277+CentroFila*.18),.89,Lesion);
    }
    double LimitePie(double X,int32 CentroFila,int32 J)const
    {
        const double U=Surco(X,J);
        if(J<3||J%2==0)return U;
        const double T=CambioDePar(CentroFila,J/2);
        return U+(Surco(X,J+(T>0.?1:-1))-U)*FMath::Abs(T);
    }
    void Pedicelo(int32 CentroFila,int32 J,int32 M,int32 L,double Tam)
    {
        const bool VieneDeIzq=J%2==0;
        const int32 Progenitor=VieneDeIzq?CentroFila-1:CentroFila;
        const C Mat=Celula(Progenitor);
        const double Fusion=CambioDePar(CentroFila,J/2);
        const double Retirada=FMath::Max(0.,(VieneDeIzq?-1.:1.)*Fusion);
        if(Retirada>.992)return;
        const double U0=-.014-(J+.5+.5*Fusion)*AnchoPaso,Izq=Nudo(CentroFila-1,U0),Der=Nudo(CentroFila,U0);
        const double Varia=Sen(J*1.37+CentroFila*2.02);
        const double Borramiento=Lesion*(.83+.15*Cos(.63*J+CentroFila));
        const double H=(.228+.046*Varia)*(1.-.59*Borramiento);
        const double Apertura=CentroFila==0&&J<=1?Paso(7.07,7.34,Nivel):0.;
        const double Ext=VieneDeIzq?Izq:Der,Otro=VieneDeIzq?Der:Izq;
        const double Sentido=VieneDeIzq?1.:-1.;
        const double Largo=(FMath::Abs(Otro-Ext)-.156-.021*Cos(.82*J+CentroFila))*(1.-.65*Retirada);
        for(int32 K=0;K<=M;++K){
            const double A=double(K)/M,T=1.-(1.-A)*(1.-A);
            const double X=Ext+Sentido*Largo*T;
            // Se ensanchan y aplanan bases adyacentes. La ranura seleccionada
            // conserva su eje para comparar las dos condiciones en el mismo sitio.
            const double Extra=1.-Retirada;
            const double UMax=LimitePie(X,CentroFila,J)-Ranura*.5*(1.-(J==1?0.:Borramiento))*Extra;
            const double UMin=LimitePie(X,CentroFila,J+1)+Ranura*.5*(1.-(J==0?0.:Borramiento))*Extra;
            const double E=(UMax+UMin)*.5;
            const double Z=Satura((T-.891)/.109),Cierre=FMath::Sqrt(FMath::Max(.008,1.-Z*Z));
            const double R=.5*(UMax-UMin)*Cierre*Tam;
            const double Alto=H*(.83+.102*Cos(7.7*T+J*.76)+.39*Paso(.28,.0,T))*(.23+.77*Cierre)*Tam*(1.-.93*Retirada);
            const int32 B=Base();
            for(int32 I=0;I<L;++I){
                const double F=DosPi*I/L,Cf=Cos(F),Sf=Sen(F);
                const double U=E+Cf*R;
                const double Apoyo=Sf<0.?1.-FMath::Sqrt(-Sf):1.+Sf;
                const double Corte=.34-.285*Apertura;
                const double Tapa=.001+Alto*.5*Apoyo;
                const double Rho=Basal+FMath::Min(Corte,Tapa);
                const V Normal=Tapa>Corte?Radial(U):Unitaria(Tangente(U)*Cf+Radial(U)*Sf+V(Sentido*Z*Z*2.6,0.,0.));
                const double LuzF=.62+.36*Satura(.49+.62*Sf)+.085*Sen(5.9*T+J)+.095*Varia+.042*Cos(J*5.76+7.5*F+T*19.44);
                Punto(Pared(X,U,Rho),Normal,LuzLocal(Mat,LuzF));
            }
            if(K)Une(B-L,B,L,!VieneDeIzq);
            if(K==M){
                const int32 D=Base();
                Punto(Pared(X+.003*Sentido,E,Basal+.001+Alto*.47),V(Sentido,0.,0.),LuzLocal(Mat,.78));
                for(int32 I=0;I<L;++I){
                    const int32 Siguiente=B+(I+1)%L;
                    if(VieneDeIzq)G.Cara(D,B+I,Siguiente);
                    else G.Cara(D,Siguiente,B+I);
                }
            }
        }
    }
    void Hendidura(int32 Fila,int32 CentroFila,double Tam)
    {
        if(Tam<=.01)return;
        // Refuerzo esquemático de los diafragmas entre dedos vecinos. La
        // separación de los puentes dibujados no equivale a un recuento molecular.
        const double U=-.014-Fila*AnchoPaso;
        const double Xi=Nudo(CentroFila-1,U)+.215,Xf=Nudo(CentroFila,U)-.215;
        const C Pig=Tinta(0xF8E9BF);
        for(int32 K=0;K<14;++K){
            const double X=Xi+(Xf-Xi)*(K+.5)/14.,An=K%2?.012:-.012;
            if(FMath::Abs(X-CentroX(CentroFila*6,5))<.033)continue;
            const V A=Pared(X,Surco(X,Fila)+Ranura*.65,Basal+.051);
            const V B=Pared(X+An,Surco(X+An,Fila)-Ranura*.65,Basal+.05);
            const V D=(A+B)*.5+V(0.,0.,.007);
            Lazo(A,D,D,B,.0054*Tam,.0045*Tam,Pig,2,4,K,0.,0.);
        }
    }
    void Crestas(double Tam,double Finos)
    {
        if(Tam<=.01)return;
        const bool Cerca=Nivel>=6.24;
        const int32 N=Cerca?4:Nivel>5.74?14:6;
        const int32 Renglones=Cerca?10:8;
        for(int32 I=-N-1;I<=N;++I){
            const C Mat=Celula(I);
            const auto Raiz=[&](double T){
                const double U=.021-T*(.13+AnchoPaso*Renglones);
                return Pared(Nudo(I,U),U,Basal+.105*Tam+.012*Sen(T*11.3+I));
            };
            Rama(Raiz,Cerca?17:9,Cerca?9:6,.069*Tam,.118*Tam,Mat,I,.15,0.,.89);
            Elipsoide(Raiz(0.),V(.074,.061,.073)*Tam,V(1.,0.,0.),V(0.,0.,1.),LuzLocal(Mat,.78),Cerca?9:6,5,.055);
            Gota(Raiz(1.),.117*Tam,Mat,Cerca?8:6);
            if(Cerca){
                const auto Primaria=[&](double T){
                    const double U=-.42-T*2.81;
                    return Pared(Nudo(I,U)+.063*Sen(T*3.7),U,Basal+(.16+.15*T)*Tam);
                };
                Rama(Primaria,11,8,.057*Tam,.184*Tam,Mat,I+.3,.16,0.,.8);
                Gota(Primaria(0.),.073*Tam,Mat,8);
                Elipsoide(Primaria(1.),V(.169,.228,.169)*Tam,V(1.,0.,0.),Radial(-3.23),LuzLocal(Mat,.85),8,5,.044);
            }
        }
        for(int32 I=-N;I<=N;++I){
            for(int32 J=0;J<Renglones;++J){
                const bool Frontera=Cerca&&I==0&&J<=2;
                Pedicelo(I,J,Frontera?28:Cerca?8:5,Cerca?10:6,Tam);
                if(Cerca&&J>0&&J<7&&FMath::Abs(I)<=1){
                    const double Magnitud=I==0&&J==1?Paso(7.31,7.225,Nivel):J>=3&&J%2==1?Paso(.22,.05,Lesion):1.;
                    Hendidura(J,I,Finos*(1.-Lesion)*Magnitud);
                }
            }
        }
    }

    void Soma(double Signo,double Tam,int32 Cuenta)
    {
        if(Tam<=.01)return;
        const bool Izq=Signo<0.;
        const C Mat=Celula(Izq?-1:0);
        const V O=Eje(Signo*10.8)+V(0.,-1.16,8.23+.39*Signo);
        const int32 H=Cuenta/2,L=Cuenta;
        const int32 Inferior=Base();
        Punto(O-V(0.,0.,2.87)*Tam,V(0.,0.,-1.),LuzLocal(Mat,.61));
        for(int32 J=1;J<H;++J){
            const int32 B=Base();
            const double F=Pi*(double(J)/H-.5),Z=Sen(F),R=Cos(F);
            for(int32 K=0;K<L;++K){
                const double A=DosPi*K/L,X=Cos(A)*R,Y=Sen(A)*R;
                const double Ramas=.19*Sen(3.*A+.46*Signo)+.089*Cos(5.*A+.32*Z)+.056*Sen(7.*A+1.72*Z);
                const double Ancho=1.+Ramas*R*(1.-Z)*.88-.091*Z;
                const double Lomo=FMath::Exp(-3.05*((X-.185)*(X-.185)+(Y+.17)*(Y+.17)));
                const V P=O+V(5.12*X*Ancho+.52*Z*Signo,3.8*Y*Ancho+.48*X,
                              2.87*Z+Lomo*.93*Satura(Z)+.35*Signo*X+.49*Ramas*R)*Tam;
                V N(X*.65-.14*Sen(3.*A)*R,Y*.83,Z-.16*X*Signo);
                const double Nub=Paso(1.0,.17,2.32*(X-.14)*(X-.14)+1.87*(Z-.123)*(Z-.123))*Satura(Y*1.8);
                const double Cuerpo=.81+.21*Z+.086*Cos(5.*A-1.4*Z)+.082*Sen(K*1.72+J*.92);
                const C Citoplasma=Funde(Mat,Izq?Tinta(0x985040):Tinta(0x385277),.84*Nub);
                Punto(P,Unitaria(N),LuzLocal(Citoplasma,Cuerpo));
            }
            if(J==1){for(int32 K=0;K<L;++K)G.Cara(Inferior,B+(K+1)%L,B+K);}
            else Une(B-L,B,L);
        }
        const int32 Superior=Base();
        Punto(O+V(.52*Signo,0.,3.59)*Tam,V(0.,0.,1.),LuzLocal(Mat,1.11));
        for(int32 K=0;K<L;++K)G.Cara(Superior,Superior-L+K,Superior-L+(K+1)%L);

        // Las ramas principales rodean el vaso antes de originar las crestas
        // basales. Las de dos células vecinas terminan en el mismo paño.
        for(int32 J=0;J<4;++J){
            const int32 I=Izq?-1-2*J:2*J;
            const double U=-2.49-.5*Cos(.93*J),X=Nudo(I,U);
            const V A=O+V((X-O.X)*.18,-.24+.55*J,-1.12);
            const V D=Pared(X,U,Basal+.24);
            const V B=Interp(A,D,.45)+V(0.,-1.62+.62*J,.58+Sen(5.*J));
            const V F=D+V((A.X-D.X)*.36,-.84,.53);
            Lazo(A,B,F,D,(1.47-.064*J)*Tam,.242*Tam,Mat,12,9,J*1.23+Signo,0.,.16);
            if(Nivel>5.38&&Nivel<6.34){
                const V P=Curva(A,B,F,D,.57);
                const V Q=Pared(X-.31*Signo,-4.93-.49*J,Basal+.13);
                const V K=Interp(P,Q,.44)+V(.38*Sen(J),-.43,.33);
                Lazo(P,K,Q+V(.55*Signo,-.61,.65),Q,.51*Tam,.092*Tam,Mat,8,8,J-.22,0.,.14);
                Gota(Q,.093*Tam,Mat,6);
            }
            if(J<2)continue;
            const double OtroX=Signo*(13.4+(J-2)*3.6);
            const V Otro=Pared(OtroX,.19,Basal+.23);
            Gota(Otro,.182*Tam,Mat,7);
            Lazo(A,A+V(Signo*2.67,3.,-1.),Otro+V(-Signo*1.72,.21,.93),Otro,
                 .95*Tam,.18*Tam,Mat,7,7,J*.67,0.,.12);
        }
        for(int32 J=0;J<3;++J){
            const double X=Signo*(11.5+.87*J),U=-5.4-J*.89;
            const V Codo=Pared(X,U,Basal+.21);
            Gota(Codo,.241*Tam,Mat,6);
            Lazo(O-V(Signo*1.67,2.,.72),O+V(Signo*2.,-5.58,-1.1),Codo+V(1.,-1.3,1.),Codo,
                 1.13*Tam,.24*Tam,Mat,9,7,Signo*J,0.,.08);
        }
    }

    V RutaAgua(int32 I,double T)const
    {
        const int32 Fila=5;
        const double X=CentroX(I*6,Fila),U=CentroU(I*6,Fila);
        const V A=Pared(X,U,Luz-.26),B=Pared(X,U,Endo+.021);
        const double S=Surco(X,1);
        const V Q=Pared(X,S,Basal+.021),Fin=Pared(X,S,Basal+.37);
        if(T<.18)return Interp(A,B,T/.18);
        if(T<.34){
            const double P=Paso(.18,.34,T);
            return Pared(X,U+(Filo-.032-U)*P,Endo+.021+.009*P);
        }
        // Tras la fenestra el marcador se oculta dentro de la matriz opaca.
        // Reaparece en la ranura entre dos pedicelos de células distintas.
        if(T<.52){
            const double U0=(T-.34)/.18,K=Paso(0.,1.,U0);
            const double DX=.017*Sen(DosPi*U0*2.);
            return Pared(X+DX,Filo-.032+(S-Filo+.032)*K,Endo+.030+(Basal-.015-Endo-.030)*U0);
        }
        if(T<.64)return Pared(X,S,Basal-.015+.036*Paso(.52,.64,T));
        if(T<.76)return Interp(Q,Fin,(T-.64)/.12);
        const double K=(T-.76)/.24;
        return Fin+V(.09*Sen(6.*K+I)*K,.38*K*K,.97*K+K*K*3.88);
    }
    void Filtracion(double Detalle)
    {
        if(Detalle<=.008)return;
        const C Tono=Tinta(0x87FFF0);
        for(int32 I=-1;I<=1;++I){
            for(int32 J=0;J<4;++J){
                const double T=Ciclo(.239*Tiempo+.25*J+.1273*I);
                const double R=(.013+.042*Paso(.75,.85,T)+.104*Paso(.84,.92,T))*Paso(1.,.935,T);
                Gota(RutaAgua(I,T),R*Detalle,Tono,8);
                Gota(RutaAgua(I,FMath::Max(0.,T-.012)),R*.48*Detalle*Paso(.01,.025,T)*Paso(.96,.94,T),Tinta(0x48CDBE),6);
            }
        }
        // En esta escala el marcador violeta se agranda al dejar la hendidura.
        // Se ve su cruce de la trama en 7,58 con la referencia nanométrica.
        if(Lesion>.37){
            for(int32 J=0;J<3;++J){
                const double T=Ciclo(.221*Tiempo+J/3.);
                const double X=Xm+.013*(J-1)+.002*Cos(T*5.1+J);
                const double H=.004+.108*T+2.14*Paso(.46,1.,T);
                const double Tam=Detalle*Paso(.37,.79,Lesion)*Paso(0.,.21,T)*Paso(1.,.85,T)*
                    (.00355+.079*Paso(.53,.72,T));
                const double Xp=X+.22*Paso(.52,.94,T)*Sen(2.7*J+T);
                const V P=Pared(Xp,Surco(Xp,1),Basal+H);
                Gota(P,Tam,Tinta(0xC784F5),10);
                Gota(P+V(.63,.23,.49)*Tam,Tam*.53,Tinta(0xF8CAFF),8);
            }
        }
    }


    // Corte en la base de los dos mismos pedicelos. Se conserva un origen
    // común para la malla extracelular y la ampliación del lado citoplasmático.
    static constexpr double Xm=.080;
    static V CentroTrama(){return Pared(Xm,Surco(Xm,1),Basal+.052);}
    static V CentroDeposito(){return Pared(Xm,Surco(Xm,1)+.031,Basal+.062);}
    static V BordeDeCelula(double X,int32 Signo,double D,double Altura)
    {
        return Pared(X,Surco(X,1)+Signo*(Ranura*.5+D),Basal+Altura);
    }
    void CorteCelular(int32 Signo,double Expansion)
    {
        // U creciente indica la cara más próxima a la cámara en la vista 7.
        const int32 H=106;
        const double A=.0555;
        const C Piel=Celula(Signo>0?-1:0);
        const C Nuc=Tinta(Signo>0?0x242535:0x102935);
        const double Interior=Paso(7.61,7.89,Nivel);
        const C Fondo=Funde(Piel,Nuc,.32+.65*Interior);
        const double B0[]={0.,0.,0.,.0007,.0024,.0046,.0054,.007,.011,.017,.024,.042,.075,.131,.182,.282,.406};
        const double Altura[]={.002,.026,A-.001,A-.0002,A,A-.0003,A-.0008,A-.0011,A-.0014,A-.00185,A-.0014,A-.0017,A-.0014,A-.0015,A-.002,A-.002,A-.002};
        const C ColBorde[]={LuzLocal(Piel,.35),LuzLocal(Piel,.67),LuzLocal(Piel,.95),
                           LuzLocal(Piel,1.32),LuzLocal(Piel,.49),LuzLocal(Piel,1.16),
                           LuzLocal(Piel,.67),Funde(Piel,Fondo,.59)};
        for(int32 I=0;I<=H;++I){
            const double X=Xm+Expansion*(2.*I/H-1.);
            const double Y=Surco(X,1)+Signo*Ranura*.5;
            const V Dir=Tangente(Y)*(-double(Signo)),Superior=Radial(Y);
            const int32 B=Base();
            for(int32 J=0;J<17;++J){
                const double U=Y+Signo*B0[J],M=.81+.085*Sen(X*182.+J*1.2)+.083*Cos(X*82.-J*1.6);
                const double Rel=J<7?0.:.00032*Sen(183.*X+2.31*J);
                const V N=J<2?Dir:J==2?Unitaria(Superior+Dir):Superior;
                const C Tint=J<8?Funde(ColBorde[J],Nuc,Interior):LuzLocal(Fondo,M);
                Punto(Pared(X,U,Basal+Altura[J]+Rel),N,Tint);
            }
            if(I)Une(B-17,B,17,Signo>0,false);
        }
        if(Nivel>7.80)return;
        // El citoplasma se ve en sección. Las hebras sirven de contexto.
        // No se asigna un enlace directo MAGI1–actina a partir de este dibujo.
        for(int32 J=0;J<4;++J){
            const double D=.029+.0187*J;
            const double X0=Xm-.417+J*.007;
            const auto Hebra=[&](double T){
                const double X=X0+.84*T,U=D+.010*Cos(13.27*T+J*2.6)+.038*(T-.5);
                return BordeDeCelula(X,Signo,U,.054+.0009*Sen(21.*T+J));
            };
            Rama(Hebra,54,6,.00145,.00202,LuzLocal(Piel,.63),J,.13,0.);
        }
    }
    static V EnTrama(double Desplazamiento,double U,double Altura)
    {
        const double X=Xm+Desplazamiento;
        return Pared(X,Surco(X,1)+U,Basal+Altura);
    }
    void RedExtracelular()
    {
        // La criotomografía humana muestra diagonales entrecruzadas. Empleamos
        // su separación visual de referencia, 9 nm, en un retículo idealizado.
        // El reparto molecular entre nefrina y NEPH1 es interpretativo.
        constexpr double Delta=.009*1.414213562373095;
        const double Pend=(Surco(Xm+.001,1)-Surco(Xm-.001,1))/.002;
        const double Factor=1.+Pend*Pend;
        const double Separacion=Delta/FMath::Sqrt(Factor);
        const int32 H=Nivel>7.70?6:16;
        for(int32 Mano:{-1,1}){
            const double K=(Mano-Pend)/Factor;
            for(int32 I=-H;I<=H;++I){
                const double X0=Separacion*(I+(Mano>0?.25:-.25));
                const double M=Luz*I+2.18*Mano;
                const bool Central=FMath::Abs(X0)<.033;
                // La pérdida local de continuidad altera el patrón sin cambiar
                // ni el punto observado ni las coordenadas del depósito 5ZYS.
                const double Falta=Central?Paso(.08,.90,Lesion):Paso(.32,1.,Lesion)*(.49+.43*Sen(3.1*M));
                const double Avance=.49*Falta*(.94+.06*Cos(2.33*I));
                const C Tono=Mano==1?Tinta(0x90D7E0):Tinta(0xF6D0A1);
                const C Color=Funde(Tono,Tinta(0x966F58),Falta*.48);
                const auto Hebra=[&](double T){
                    const double U=(2.*T-1.)*(Ranura*.5+.00074);
                    const double X=X0+U*K+.00047*Sen(6.282*T+M);
                    return EnTrama(X,U,.049+.00144*Mano+.00062*Sen(6.7*T+M));
                };
                if(Falta<.003){
                    Rama(Hebra,14,6,.00116,.00132,Color,M,.21,0.);
                }else{
                    for(int32 J=0;J<2;++J){
                        const double Largo=.5-Avance;
                        if(Largo<.043)continue;
                        Rama([&](double T){return Hebra(J?1.-T*Largo:T*Largo);},
                             7,6,.00120,.00072,Color,M,.19,0.);
                    }
                }
                for(int32 J=0;J<2;++J)Gota(Hebra(double(J)),.00183,Tono,6);
            }
        }
    }
    void ParticulasMalla()
    {
        // Trazadores de flujo neto agrandados. Los colores no codifican una
        // concentración. La proteína es un símbolo, no un cálculo de cribado.
        const double Pend=(Surco(Xm+.001,1)-Surco(Xm-.001,1))/.002;
        const double Factor=1.+Pend*Pend;
        const double Separacion=.009*1.41421356237/FMath::Sqrt(Factor);
        for(int32 J=-3;J<=3;++J){
            const double T=Ciclo(.356*Tiempo+.382*J);
            const double Suavidad=Paso(.0,.09,T)*Paso(.97,.87,T);
            // Centro geométrico de rombos alternos de la misma retícula.
            const double D=Separacion*(J+.50+.25*Pend),U=-.25*Separacion*Factor;
            const V P=EnTrama(D+.00042*Sen(8.3*T+J),U+.00051*Cos(11.4*T+J*1.7),.008+.086*T);
            Gota(P,.00087*Suavidad,Tinta(0xB5FFF4),8);
        }
        if(Lesion<.37)return;
        for(int32 J=0;J<3;++J){
            const double T=Ciclo(.221*Tiempo+J/3.);
            const double K=FMath::Max(.0012,Paso(.37,.79,Lesion)*Paso(.0,.10,T)*Paso(.95,.87,T));
            const double X=.013*(J-1)+.002*Cos(T*5.1+J),U=.0015*Sen(T*11.+J*.9);
            const V P=EnTrama(X,U,.004+.108*T);
            Elipsoide(P,V(.00356,.00264,.00327)*K,V(1.,.15,0.),Radial(U),Tinta(0xBF86ED),12,7,.13);
            Gota(P+V(.0024,0.,.0012)*K,.00168*K,Tinta(0xE9B6FF),8);
            Gota(P+V(-.0007,.0016,.00173)*K,.00137*K,Tinta(0xD399F4),8);
        }
    }
    void MallaHumana()
    {
        const double Expansion=Nivel<7.49?.94:Nivel<7.76?.264:.091;
        Banda(Xm-Expansion,Xm+Expansion,.314,-1.24,Basal,Tinta(0x654C3B),70,48,false);
        CorteCelular(-1,Expansion);
        CorteCelular(1,Expansion);
        if(Nivel<7.855){
            RedExtracelular();
            if(Nivel<7.738)ParticulasMalla();
        }
    }

    // Vista de referencia de un cristal murino, separada de la criotomografía.
    // Se conservan todas las posiciones ATOM en su base rígida, expresadas en nm.
    // El recorte muestra la cadena A por el trayecto de sus carbonos alfa y
    // revela los átomos de las zonas vecinas a la cadena B.
    static V Atomo(int32 I)
    {
        const auto& A=Deposito5ZYS::Atomos[I];
        return V(A.X,A.Y,A.Z);
    }
    static V Alfa(int32 I){return Atomo(Deposito5ZYS::Esqueleto[FMath::Clamp(I,0,99)]);}
    V Orientacion(V P)const
    {
        // Un movimiento de inspección solidario de las dos cadenas. Conserva
        // las distancias. No se simula unión, disociación ni dinámica molecular.
        const double A=.161*Sen(.31*Tiempo),B=.099*Cos(.24*Tiempo);
        const double X=P.X*Cos(A)-P.Y*Sen(A),Y=P.Y*Cos(A)+P.X*Sen(A);
        const double T=74.*Pi/180.+B;
        return V(X,Y*Cos(T)-P.Z*Sen(T),Y*Sen(T)+P.Z*Cos(T));
    }
    V EnDeposito(V P)const{return CentroDeposito()+Orientacion(P)*.001;}
    static V CurvaAlfa(int32 I,double T)
    {
        const V P=Alfa(FMath::Max(0,I-1)),Q=Alfa(I),R=Alfa(I+1),S=Alfa(FMath::Min(89,I+2));
        const double U=1.-T;
        return Q*(U*U*(1.+2.*T))+R*(T*T*(3.-2.*T))+(R-P)*(.5*T*U*U)-(S-Q)*(.5*T*T*U);
    }
    void CintaMAGI(bool Cerca)
    {
        // Hélices y láminas proceden de HELIX y SHEET del depósito.
        const C Tramo[]={Tinta(0x79A4BB),Tinta(0x478ACE),Tinta(0x48B6B8)};
        const int32 M=Cerca?6:3,L=Cerca?10:6;
        V W(0.,0.,1.);
        for(int32 I=0;I<89;++I){
            const int32 Forma=Deposito5ZYS::Forma[I];
            const int32 Despues=Deposito5ZYS::Forma[I+1];
            for(int32 J=I?1:0;J<=M;++J){
                const double T=double(J)/M;
                const V P=CurvaAlfa(I,T),Dir=Unitaria(CurvaAlfa(I,T+.004)-CurvaAlfa(I,T-.004));
                W-=Dir*V::DotProduct(W,Dir);
                if(!W.Normalize())W=Unitaria(V(0.,1.,0.)^Dir);
                V D=V(0.,1.,0.)^Dir;
                if(Forma==1){
                    D=Alfa(FMath::Min(89,I+2))-Alfa(FMath::Max(0,I-2));
                    D-=Dir*V::DotProduct(D,Dir);
                }
                if(D.Normalize()){
                    if(V::DotProduct(D,W)<0.)D=-D;
                    W=Unitaria(W+D*.27);
                }
                const V EjeCorto=Dir^W;
                const V Antes=CurvaAlfa(I,T-.062),Tras=CurvaAlfa(I,T+.062);
                const V Cuerda=Tras-Antes;
                const V Curvatura=(Tras+Antes-P*2.)*(4./Cuerda.SizeSquared());
                const double K=Paso(0.,1.,T);
                const double S1=Forma?.178:.061,S2=Despues?.178:.061;
                double R=S1+(S2-S1)*K;
                if(Forma==2&&Despues!=2)R=.058+.218*(1.-T);
                const double R2=.055-.016*Satura((R-.06)/.12);
                const C Pig=Funde(Tramo[Forma],Tramo[Despues],K);
                const int32 B=Base();
                for(int32 A=0;A<L;++A){
                    const double Phi=DosPi*A/L,Ac=Cos(Phi),As=Sen(Phi);
                    const V N=Unitaria(W*(Ac/R)+EjeCorto*(As/R2));
                    V Radio=W*(Ac*R)+EjeCorto*(As*R2);
                    const double Interno=V::DotProduct(Curvatura,Radio);
                    if(Interno>.51)Radio=Radio*(.51/Interno);
                    Punto(P+Radio,N,LuzLocal(Pig,.92+.08*As+.064*Cos(I*.54)));
                }
                if(I||J)Une(B-L,B,L);
            }
        }
    }
    static bool MostrarAtomo(int32 I)
    {
        const auto& A=Deposito5ZYS::Atomos[I];
        if(A.Residuo>=1247)return true;
        for(const int32 R:Deposito5ZYS::Interfaz)if(R==A.Residuo)return true;
        return false;
    }
    static C Pigmento(int32 I)
    {
        const auto& A=Deposito5ZYS::Atomos[I];
        if(A.Clase==1)return Tinta(0xF25740);
        if(A.Clase==2)return Tinta(0x657EE5);
        if(A.Clase==3)return Tinta(0xFFC44E);
        return Tinta(A.Residuo>=1247?0xF7AE50:0x83CBD2);
    }
    void Cristal()
    {
        using namespace Deposito5ZYS;
        const int32 Desde=Base();
        const bool Cerca=Nivel>=7.744;
        CintaMAGI(Cerca);
        if(Cerca){
            for(const auto& Par:Vecinos){
                if(!MostrarAtomo(Par.I)||!MostrarAtomo(Par.J))continue;
                const V P=Atomo(Par.I),Q=Atomo(Par.J);
                const double R=Atomos[Par.I].Residuo>=1247?.024:.018;
                const C Pig=Funde(Pigmento(Par.I),Pigmento(Par.J),.5);
                Rama([&](double U){return Interp(P,Q,U);},1,7,R,R,Pig,0.);
            }
            for(int32 I=0;I<773;++I){
                if(!MostrarAtomo(I))continue;
                const auto& A=Atomos[I];
                const double Radio=(A.Residuo>=1247?.070:.051)*(A.Alfa?1.10:A.Clase==1?.98:1.);
                Gota(Atomo(I),Radio,Pigmento(I),A.Residuo>=1247?10:8);
            }
            // Pares geométricos N–O a menos de 0,326 nm. Los puntos indican
            // proximidad, sin asignar enlaces, afinidad o energía.
            int32 K=0;
            for(const auto& Par:Proximos){
                const V P=Atomo(Par.I),Q=Atomo(Par.J);
                const double Brillo=.69+.30*Cos(Tiempo*1.13-K*.8);
                for(int32 I=0;I<4;++I)
                    Gota(Interp(P,Q,.275+.14*I),.0098,LuzLocal(Tinta(0xF8E0AC),Brillo),6);
                ++K;
            }
        }else{
            for(int32 J=90;J<=99;++J){
                Gota(Alfa(J),.128,Tinta(0xF0A351),7);
                if(J<99)Rama([&](double T){return Interp(Alfa(J),Alfa(J+1),T);},1,6,.079,.079,Tinta(0xFBBC61),0.);
            }
        }
        // La escala absoluta se aplica una sola vez. El resto de la malla
        // está ya expresado en micrómetros, sin traslación a un mundo distinto.
        for(int32 I=Desde;I<Base();++I){
            G.V[I]=EnDeposito(G.V[I]);
            G.N[I]=Orientacion(G.N[I]);
        }
    }

    void CuerposYDedos()
    {
        const double Revela=Paso(4.595,4.89,Nivel);
        const int32 Muestra=Nivel<5.65?12:Nivel<6.32?46:26;
        Soma(-1.,Revela,Muestra);
        Soma(1.,Revela,Muestra);
        Crestas(Paso(5.09,5.61,Nivel),Paso(5.63,6.37,Nivel));
    }
    template<int Estado>
    void CuerposFijos()
    {
        static const FAstraPiel Datos=[&](){
            FAstraPiel Piso;
            FConstructor Generador{Vista,Piso,7.,0.,double(Estado)};
            Generador.CuerposYDedos();
            return Piso;
        }();
        CopiaEstatica(Datos);
    }
    void Rotulos()
    {
        if(Nivel<4.65)return;
        if(Nivel<5.056){
            Vista.Rotulo(CanalAscendente(.37),TEXT("Aferente · entrada"),-1,2.37,Hem);
            Vista.Rotulo(CanalDescendente(.64),TEXT("Eferente · salida"),-1,-1.91,Hem);
            Vista.Rotulo(Casco(1.25,Limbo(1.25,1))*103.,TEXT("Cápsula de Bowman"),1,3.65,Marfil);
            Vista.Rotulo(V(122.,0.,-11.),TEXT("Túbulo proximal"),1,-1.99,Ocre);
            Vista.Rotulo(Pared(.0,2.1,Basal),TEXT("Asa capilar"),1,1.17,Agua);
        }else if(Nivel<5.74){
            Vista.Rotulo(Pared(.0,.3,Basal),TEXT("Pared del capilar"),1,2.12,Agua);
        }else if(Nivel<6.26){
            Vista.Rotulo(Eje(-10.8)+V(.4,2.,8.1),TEXT("Podocito A"),-1,3.43,Ocre);
            Vista.Rotulo(Eje(10.8)+V(.4,1.78,8.35),TEXT("Podocito B"),1,3.43,Mar);
            Vista.Rotulo(Pared(-.28,-.32,Basal+.22),TEXT("Pedicelos"),-1,1.13,Marfil);
            Vista.Rotulo(Eje(-3.)+V(0.,1.7,-.9),TEXT("Luz capilar"),-1,-2.34,Hem);
            Vista.Rotulo(Pared(2.8,Filo+.03,Endo+.158),TEXT("Barrera de filtración"),1,-.81,Agua);
        }else if(Nivel<6.69){
            Vista.Rotulo(Pared(.0,Surco(.0,2),Basal+.136),TEXT("Hendidura"),-1,2.03,Marfil);
            Vista.Rotulo(Pared(.48,Filo+.06,Endo+.14),TEXT("Membrana basal"),1,-1.41,Ocre);
        }else if(Nivel<7.070){
            const double X=-.19,U=.5*(LimitePie(X,0,2)+LimitePie(X,0,3));
            Vista.Rotulo(Pared(X,U,Basal+.174-.084*Lesion),TEXT("Pedicelo de A"),-1,3.59,Ocre);
            Vista.Rotulo(Pared(.21,.5*(Surco(.21,1)+Surco(.21,2)),Basal+.173-.082*Lesion),TEXT("Pedicelo de B"),1,3.57,Mar);
            Vista.Rotulo(Pared(.17,Surco(.17,1),Basal+.063),TEXT("Diafragma de hendidura"),1,1.14,Marfil);
            Vista.Rotulo(Pared(-1.12,Filo+.016,Endo+.16),TEXT("Membrana basal"),-1,-.91,Ocre);
            Vista.Rotulo(Pared(CentroX(6,4),CentroU(6,4),Endo),TEXT("Endotelio fenestrado"),1,-2.58,Hem);
        }else if(Nivel<7.438){
            Vista.Rotulo(CentroTrama(),TEXT("Diafragma de hendidura"),1,2.4,Marfil);
        }else if(Nivel<7.605){
            Vista.Rotulo(BordeDeCelula(Xm-.040,1,.013,.055),TEXT("Pedicelo de A"),-1,-3.31,Ocre);
            Vista.Rotulo(BordeDeCelula(Xm+.039,-1,.013,.055),TEXT("Pedicelo de B"),1,3.41,Mar);
            Vista.Rotulo(EnTrama(-.039,.0,.05),TEXT("Malla de hendidura"),-1,1.53,Marfil);
            Vista.Rotulo(EnTrama(.038,-.004,.049),TEXT("Nefrina y NEPH1"),1,.92,Agua);
            Vista.Rotulo(CentroDeposito(),TEXT("Anclaje intracelular"),1,-2.86,Ocre);
        }else if(Nivel<7.803){
            Vista.Rotulo(CentroDeposito(),TEXT("Anclaje intracelular"),1,-2.36,Ocre);
        }else{
            Vista.Rotulo(EnDeposito(Alfa(93)),TEXT("Nefrina · extremo"),-1,-2.47,Ocre);
            Vista.Rotulo(EnDeposito(Alfa(66)),TEXT("MAGI1 · dominio PDZ3"),1,3.07,Mar);
            Vista.Rotulo(EnDeposito((Atomo(169)+Atomo(750))*.5),TEXT("Superficie de contacto"),1,-1.32,Marfil);
        }
    }
    void Dibujar()
    {
        if(Nivel>=7.435){
            MallaHumana();
            if(Nivel>=7.431)Cristal();
            Rotulos();
            return;
        }
        const bool Mini=Nivel<=4.60;
        const double Revela=Paso(4.595,4.89,Nivel);
        const double Corte=Paso(5.07,5.81,Nivel),Cerca=Paso(5.63,6.37,Nivel);
        const double Ambiente=Paso(5.755,5.24,Nivel);
        Ovillo(Mini,Revela,Ambiente);
        Asa(Mini,Corte,Cerca);
        if(!Mini){
            const bool Estables=Nivel>=6.37&&Nivel<=7.07;
            if(Estables&&Lesion==0.)CuerposFijos<0>();
            else if(Estables&&Lesion==1.)CuerposFijos<1>();
            else CuerposYDedos();
            Filtracion(Paso(5.52,5.88,Nivel)*Paso(7.31,7.12,Nivel));
            if(Nivel>=7.25)RedExtracelular();
        }
        Rotulos();
    }
};
}

FVector Centro(int Nivel)
{
    if(Nivel<=5)return FVector(0.,0.,0.);
    if(Nivel==6)return FVector(0.,77.,6.25);
    if(Nivel<=7)return FVector(0.,77.11,8.92);
    return DetalleRenal::FConstructor::CentroDeposito();
}
FVector CentroMalla(){return DetalleRenal::FConstructor::CentroTrama();}
double Alto(int Nivel){return Nivel<=5?328.:Nivel==6?36.:Nivel==7?4.25:.00495;}
double Giro(int Nivel){return Nivel<=5?-90.:Nivel==6?-87.5:-90.;}
double Elevacion(int Nivel){return Nivel<=5?5.:Nivel==6?23.:Nivel==7?48.:74.;}
void Construir(FAstraDibujo& E,double Nivel,double Tiempo)
{
    Construir(E,Nivel,Tiempo,0.);
}
void Construir(FAstraDibujo& E,double Nivel,double Tiempo,double Lesion)
{
    if(!FMath::IsFinite(Nivel)||!FMath::IsFinite(Tiempo)||!FMath::IsFinite(Lesion)||Nivel<3.)return;
    DetalleRenal::FConstructor Generador{E,E.Piel[E.Capa],FMath::Min(8.,Nivel),Tiempo,FMath::Clamp(Lesion,0.,1.)};
    Generador.Dibujar();
}
}
