#pragma once
#include "AstraDibujo.h"

namespace AstraCapaCelular {
using V=FVector;
using E=FAstraDibujo;
constexpr double Tau=2.*UE_DOUBLE_PI;
inline double AnimarEntre(double a,double b,double t){return FMath::SmoothStep(a,b,t);}
inline double Mezcla(double a,double b,double k){return FMath::Lerp(a,b,k);}
inline double S(double x){return FMath::Sin(x);}
inline double C(double x){return FMath::Cos(x);}
inline double Fr(double x){return x-FMath::FloorToDouble(x);}
inline double Variar(double k){return Fr(S(k*12.9898+17.9)*43758.5453);}
inline V Bezier(V a,V b,V c,V d,double t){
    const double s=1.-t;
    return a*(s*s*s)+b*(3.*s*s*t)+c*(3.*s*t*t)+d*(t*t*t);
}
inline void Curva(E& e,V a,V b,V c,V d,double radio,uint32 col,int n=17,int lados=8){
    TArray<V> r;r.Reserve(n+1);
    for(int i=0;i<=n;i++)r.Add(Bezier(a,b,c,d,double(i)/n));
    e.Tubo(r,radio,col,lados);
}
inline void Gas(E& e,V p,double r,bool oxigeno,double tiempo){
    const V v=V(C(tiempo),S(tiempo)*.67,S(tiempo*.79)).GetSafeNormal()*r;
    if(oxigeno){
        e.Bola(p-v*.56,V(r*.86),0x72EDF3,FRotator::ZeroRotator,9);
        e.Bola(p+v*.56,V(r*.86),0x3EC4E6,FRotator::ZeroRotator,9);
    }else{
        e.Bola(p-v,V(r*.81),0xFE9B54,FRotator::ZeroRotator,8);
        e.Bola(p+v,V(r*.81),0xFFC165,FRotator::ZeroRotator,8);
        e.Bola(p,V(r),0xB65D36,FRotator::ZeroRotator,8);
    }
}
inline uint32 Color(uint32 a,uint32 b,double t){
    auto c=FMath::Lerp(AstraColor(a),AstraColor(b),float(FMath::Clamp(t,0.,1.))).ToFColor(true);
    return (uint32(c.R)<<16)|(uint32(c.G)<<8)|c.B;
}
template<typename M,typename K> void Parche(E& e,int nx,int ny,const M& pos,const K& tinte,bool inverso=false){
    auto& piel=e.Piel[e.Capa];const int base=piel.V.Num(),cuenta=(nx+1)*(ny+1);
    piel.V.Reserve(base+cuenta);piel.N.Reserve(base+cuenta);piel.C.Reserve(base+cuenta);piel.I.Reserve(piel.I.Num()+6*nx*ny);
    for(int j=0;j<=ny;++j){
        for(int i=0;i<=nx;++i){
            const double u=double(i)/nx,v=double(j)/ny;
            const auto p=pos(u,v);int k=base+j*(nx+1)+i;
            piel.Vertice(p,V::ZeroVector,AstraColor(tinte(u,v)).ToFColor(false));
            if(i==nx||j==ny)continue;
            if(inverso){piel.Cara(k,k+nx+1,k+1);piel.Cara(k+1,k+nx+1,k+nx+2);}
            else {piel.Cara(k,k+1,k+nx+1);piel.Cara(k+1,k+nx+2,k+nx+1);}
        }
    }
    for(int j=0;j<=ny;++j)for(int i=0;i<=nx;++i){
        int k=base+j*(nx+1)+i;
        auto x=piel.V[i==nx?k:k+1]-piel.V[i?k-1:k];
        auto y=piel.V[j==ny?k:k+nx+1]-piel.V[j?k-nx-1:k];
        V n=x^y;
        if(!n.Normalize())n=V(0.,1.,0.);
        piel.N[k]=inverso?-n:n;
    }
}
inline void Lipido(E& e,V p,V dir,double r,uint32 color){
    const V t=V(1.,0.,0.)*r*.38;
    e.Bola(p,V(r,r,.85*r),color,FRotator::ZeroRotator,7);
    e.Tubo({p+t*.28,p+t+dir*(r*1.23),p+t*1.22+dir*(r*2.45)},r*.22,0xC97054,5);
    e.Tubo({p-t*.28,p-t+dir*(r*1.43),p-t*2.26+dir*(r*2.44)},r*.21,0xC37054,5);
}
}
