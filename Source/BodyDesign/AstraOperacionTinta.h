#pragma once
#include "AstraOperacion.h"
#include "AstraPantalla.h"
namespace TintaPuente {
using Pintor=FAstraPintor;
using V2=FVector2D;
static constexpr uint32 tinta=0x08131D,papel=0xEFF6F9,pizarra=0x102433,panel=0x0B1926,surco=0x243F50,
    agua=0x76E3CF,azul=0x9ACBFF,gris=0xAFBFCD,tenue=0x8EA9BA,ambar=0xFFCA86,sangre=0xFF8A81;
inline bool Cine(Pintor& p){return p.A.Grabador&&p.A.VistaLimpia;}
inline bool Dentro(Pintor& p,double x,double y,double w,double h){
    return p.Cursor.X>=x&&p.Cursor.Y>=y&&p.Cursor.X<=x+w&&p.Cursor.Y<=y+h;
}
inline FString Dig(int32 n){return FString::Printf(TEXT("%02d"),n);}
inline FString Num(double n,int32 prec=1){
    if(FMath::Abs(n)<(prec==0?.5:prec==1?.05:.005))n=0.;
    return FString::Printf(TEXT("%.*f"),prec,n).Replace(TEXT("."),TEXT(","));
}
inline FString Tiempo(double t){
    const int32 s=FMath::Max(0,int32(t));
    return Dig(s/60)+TEXT(":")+Dig(s%60);
}
inline void Aro(Pintor& p,double x,double y,double r,uint32 col,double grosor=2.,float opacidad=1.){
    const int n=r<10.?16:r<24.?26:52;
    TArray<FVector2D> v;v.Reserve(n+1);
    for(int j=0;j<=n;j++){const double v0=2.*UE_DOUBLE_PI*j/n;v.Add(FVector2D(x+r*FMath::Cos(v0),y+r*FMath::Sin(v0)));}
    for(int j=1;j<=n;j++)p.Linea2(v[j-1].X,v[j-1].Y,v[j].X,v[j].Y,col,grosor,opacidad);
}
inline void Punto(Pintor& p,double x,double y,uint32 col,double r=4.){
    p.Caja(x-r,y-r,2.*r,2.*r,col);p.Caja(x-1.1,y-1.1,2.2,2.2,tinta);
}
inline void Diana(Pintor& p,double x,double y,uint32 col,double r=13.){
    Aro(p,x,y,r,0x020A13,4.,.7f);Aro(p,x,y,r,col,1.75);
    p.Linea2(x-r-6.,y,x-r+3.,y,col,1.5);
    p.Linea2(x+r-3.,y,x+r+6.,y,col,1.5);
}
inline void Flecha(Pintor& p,V2 a,V2 b,uint32 col,double t=1.8,double r=8.){
    const V2 e=(b-a).GetSafeNormal(),i=V2(-e.Y,e.X)*.54*r;
    const V2 d=b-e*r;
    p.Linea2(a.X,a.Y,b.X,b.Y,col,t);
    p.Linea2(d.X+i.X,d.Y+i.Y,b.X,b.Y,col,t);
    p.Linea2(d.X-i.X,d.Y-i.Y,b.X,b.Y,col,t);
}
inline void Barra(Pintor& p,double x,double y,double w,const FString& cmd,double f,uint32 col=agua){
    const double ancho=w*FMath::Clamp(f,0.,1.);
    p.Caja(x,y-2.,w,4.,surco);p.Caja(x,y-2.,ancho,4.,col);p.Caja(x+ancho-4.,y-9.,8.,18.,col);
    if(!cmd.IsEmpty()&&!Cine(p))p.Hit(x,y-14.,w,28.,cmd);
}
inline void Dato(Pintor& p,double x,double y,double w,const FString& etiqueta,const FString& valor,uint32 col=agua,double size=20.){
    p.Txt(x,y,etiqueta,11.,gris,true,w-6.);
    p.Txt(x,y+20.,valor,size,col,true,w-6.);
}
inline void Ficha(Pintor& p,double x,double y,double w,double h,const FString& titulo,const FString& linea,uint32 col=agua,double size=14.){
    p.Caja(x,y,w,h,pizarra);
    p.Caja(x,y,3.,h,col);
    p.Txt(x+16.,y+9.,titulo,11.8,col,true,w-30.);
    p.Parrafo(x+16.,y+33.,w-32.,linea,size,papel,4);
}
inline void Franja(Pintor& p,double x,double y,double w,const FString& izq,const FString& der,uint32 col=agua){
    p.Txt(x,y,izq,12.,col,true,w*.64);
    p.Txt(x+w*.65,y,der,11.,gris,true,w*.35,2);
    p.Caja(x,y+28.,w,1.,surco);
}
inline void Cabecera(Pintor& p,double x,double y,double w,const FString& sub,const FString& titulo,uint32 col=agua){
    p.Txt(x,y,sub,11.5,col,true,w);
    p.Txt(x,y+22.,titulo,19.5,papel,true,w);
}
inline void CajaActiva(Pintor& p,double x,double y,double w,double h,const FString& cmd,uint32 color,bool elegida=false){
    const bool sobre=Dentro(p,x,y,w,h);
    p.Caja(x,y,w,h,sobre?0x1C3C4D:(elegida?0x162F3E:pizarra));
    p.Caja(x,y,elegida||sobre?4.:2.,h,color);
    p.Hit(x,y,w,h,cmd);
}
}

