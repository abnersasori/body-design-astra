#pragma once
#include "AstraEnParalelo.h"
namespace AstraLienzoParalelo {
using P=FAstraPintor;
using D=FAstraParalelo;
constexpr uint32 Celeste=0x91C2FF,Menta=0x6DE2CA,Ambar=0xFFCD7E,Coral=0xFF9785,Lila=0xCFB9FF,
    Blanco=0xEFF7FA,Texto2=0xB4C9D7,Suave=0x8EA8BC,Base=0x08141F,Hoja1=0x0E202E,Hoja2=0x122836,Trazo=0x294253;
constexpr uint32 Tintas[]={Menta,Ambar,Celeste};
inline FString Dos(int i){return FString::Printf(TEXT("%02d"),i);}
inline FString Num(double v,int dec=0){
    if(FMath::Abs(v)<.00000001)v=0.;
    return FString::Printf(TEXT("%.*f"),dec,v).Replace(TEXT("."),TEXT(","));
}
inline void Punto(P& p,double x,double y,double r,uint32 c){
    const int h=FMath::CeilToInt(r);
    for(int i=-h;i<=h;i++){
        double l=FMath::Sqrt(FMath::Max(.0,r*r-i*i));
        if(l>.15)p.Caja(x-l,y+i,l*2.,1.28,c);
    }
}
inline void Enlace(P& p,double x,double y,double b,double c,uint32 color,double ancho=1.5){
    p.Linea2(x,y,b,c,color,ancho);
    double dir=FMath::Atan2(c-y,b-x);
    for(int sg:{1,-1})p.Linea2(b,c,b-9.*FMath::Cos(dir+sg*.62),c-9.*FMath::Sin(dir+sg*.62),color,ancho);
}
inline void Titulo(P& p,double x,double y,double a,const FString& nombre,const FString& valor,uint32 color=Menta){
    double campo=FMath::Min(.40*a,p.Mide(valor,12.7,true)+6.);
    p.Txt(x,y,nombre,16.,Blanco,true,a-campo-16.);
    p.Txt(x+a-campo,y+4.,valor,12.7,color,true,campo,2);
    p.Caja(x,y+41.,a,1.,Trazo);
}
inline bool Encima(P& p,double x,double y,double w,double h){return p.Cursor.X>=x&&p.Cursor.X<x+w&&p.Cursor.Y>=y&&p.Cursor.Y<y+h;}
inline void Sello(P& p,double x,double y,double w,const FString& tx,uint32 col){
    p.Caja(x,y+3.,3.,18.,col);
    p.Txt(x+15.,y,tx,13.2,col,true,w-16.);
}
inline double Desde(P& p,double x,double y,double w,const FString& et,const FString& valor,uint32 color){
    p.Txt(x,y,et,11.8,color,true,w);
    return p.Parrafo(x,y+26.,w,valor,15.5,Blanco,4);
}
inline void Cap(P& p,double x,double y,int n,const FString& texto,double w,uint32 color){
    p.Txt(x,y,Dos(n),14.,color,true,32.);
    p.Txt(x+39.,y,texto,14.,Blanco,true,w-39.);
}
}
