#pragma once
#include "AstraAtlas.h"
namespace AstraBio {
using V=FVector;
using Ruta=TArray<V>;
constexpr double Pi=UE_DOUBLE_PI;
constexpr uint32 Rojo=0xD4473A,Vena=0x5B64AA,Crema=0xEDB98A,Tejido=0xBF655D,Agua=0x79DCE6,Verde=0x78D2AC,
    Mucosa=0xDB877C,Nucleo=0x754660,Suero=0xEEB453,BaseOscura=0x344756,Marfil=0xDCD5C3;
inline FString Num(double V0,const TCHAR* U,int32 D=1){return FString::Printf(TEXT("%.*f %s"),D,V0,U).Replace(TEXT("."),TEXT(","));}
inline double Suave(double U,double K=0.,double J=1.){return FMath::SmoothStep(K,J,U);}
inline double Fase(double X){return X-FMath::FloorToDouble(X);}
inline Ruta Arco(V O,double X,double Z,double Ini=0.,double Fin=2.*Pi,int32 N=54,double Y=0.){
    Ruta R;R.Reserve(N+1);
    for(int32 j=0;j<=N;++j){
        double a=Ini+(Fin-Ini)*j/N;
        R.Add(O+V(X*FMath::Cos(a),Y*FMath::Sin(a),Z*FMath::Sin(a)));
    }
    return R;
}
inline Ruta Curva(V A,V B,V C,int32 N=24){
    Ruta R;R.Reserve(N+1);
    for(int32 j=0;j<=N;++j){double u=double(j)/N;R.Add(A*(1-u)*(1-u)+2.*B*(1-u)*u+C*u*u);}
    return R;
}
inline V En(const Ruta& R,double T){
    double U=FMath::Clamp(T,0.,1.)*(R.Num()-1);int32 I=FMath::Min(R.Num()-2,int32(U));return FMath::Lerp(R[I],R[I+1],U-I);
}
inline void Gotas(FAstraDibujo& E,const Ruta& R,double T,uint32 C,double An=.12,int32 N=8,double Y=.1,bool Disco=false,double Saturacion=.95){
    for(int32 j=0;j<N;++j){
        double U=Fase(T+double(j)/N);V P=En(R,U)+V(.0,Y,.0);
        if(Disco)E.Hematie(P,An,Saturacion,FRotator(3.,15.,50.+20.*FMath::Sin(T+j)));
        else E.Bola(P,V(An),C,FRotator::ZeroRotator,9);
    }
}
inline void Canal(FAstraDibujo& E,const Ruta& R,double Radio,double T,uint32 C,uint32 Liquido,int32 N=8,bool Transparentar=false){
    E.Capa=Transparentar?1:0;E.Tubo(R,Radio,C,16);E.Capa=0;
    Gotas(E,R,T,Liquido,Radio*.37,N,Transparentar?.06:Radio);
}
inline void Flecha(FAstraDibujo& E,V A,V B,double R,uint32 C){
    V T=(B-A).GetSafeNormal(),L=T^V(0.,1.,0.);
    E.Tubo({A,B},R,C);E.Tubo({B-(T+.5*L)*(R*7),B,B-(T-.5*L)*(R*7)},R,C);
}
inline void Oscilo(FAstraDibujo& E,V O,double W,double H,const TArray<double>& D,double T0,uint32 C,FString Leyenda=TEXT("")){
    E.Caja(O+V(.5*W,-.12,0),V(.5*W,.12,.5*H),0x112737);
    for(int32 j=1;j<10;j++)E.Caja(O+V(W*j/10.,.04,0),V(.009,.01,.49*H),0x294657);
    for(int32 j=-3;j<=3;j++)E.Caja(O+V(.5*W,.04,j*H/7),V(.499*W,.008,.008),0x294657);
    Ruta P;
    if(D.Num()>1){
        for(int32 j=0;j<D.Num();j++)P.Add(O+V(W*j/(D.Num()-1),.16,D[j]*H*.44));
        E.Tubo(P,.045,C,6);
    }
    if(T0>=0)E.Caja(O+V(W*Fase(T0),.21,0),V(.022,.025,H*.47),0xFFDA8A);
    if(Leyenda.Len())E.Rotulo(O+V(W*.4,.1,H*.22),Leyenda,1,4.,C);
}
inline void Cubeta(FAstraDibujo& E,V O,double W,double H,double Nivel,uint32 Color){
    E.Capa=1;E.Bola(O,V(W*.84,W*.84,.13),0x9EBFCA);E.Tubo({O,O+V(0.,0.,H)},W,0x8DAAB4,36);E.Capa=0;
    E.Tubo(Arco(O+V(0,0,H),W,0.,0.,2*Pi,42,W),.055,Marfil,7);
    E.Tubo(Arco(O,W,0.,0.,2*Pi,42,W),.06,Marfil,7);
    if(Nivel>.005){E.Capa=1;E.Tubo({O+V(0,0,.13),O+V(0,0,Nivel*H)},W*.94,Color,32);E.Capa=0;E.Bola(O+V(0,0,Nivel*H),V(W*.93,W*.93,.075),Color);}
    for(int32 j=1;j<9;j++)E.Caja(O+V(.47*W,.9*W,H*j/9.),V((j%2)?.10:.19,.021,.015),Marfil);
}
}
