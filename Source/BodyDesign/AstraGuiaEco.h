#pragma once
#include "AstraEcoDocente.h"
// Guía narrada y vista libre comparten geometría, fotogramas y los dos relojes.
// El reloj de la narración permite retroceder y saltar a una pregunta sin integrar pasos intermedios.
namespace AstraGuiaEco {
inline constexpr int Total=27;
inline constexpr int Inicios[]={0,5,10,14,17,23};
inline constexpr int Grupo(int f){return f<5?0:f<10?1:f<14?2:f<17?3:f<23?4:5;}
inline constexpr int Plano(int f){return f<5?0:f<14?1:2;}
inline constexpr bool EsCalculo(int f){return f>=6&&f<=8;}
inline constexpr bool EsModelo(int f){return f==19||f==21||f==22;}
inline constexpr double ProfundidadMM(double micros){return 1.54*micros*.5;}
inline double Frac(double t,double i,double j){return j>i?AstraEcoDocente::Limitar((t-i)/(j-i)):0.;}
inline double Suave(double t,double i,double j){const double f=Frac(t,i,j);return f*f*(3.-2.*f);}
struct Muestra {
    int Frase=0;
    double Posicion=0.,Local=0.,Pulso=0.;
    AstraEcoDocente::Mesa Mesa;
};
inline Muestra Leer(double t,const double* marcas,double final){
    using namespace AstraEcoDocente;
    Muestra z;
    const double x=!std::isfinite(t)||t<0.?0.:t>final?final:t;
    int f=0;while(f<Total-1&&x>=marcas[f+1])++f;
    const double sig=f==Total-1?final:marcas[f+1];
    const double u=Frac(x,marcas[f],sig);
    z.Posicion=u;z.Frase=f;z.Local=f+u;
    auto& e=z.Mesa;
    auto& v=e.Vista;
    v.Plano=Plano(f);v.Pausa=true;
    v.Atlas=Vuelta(x*.25,Ciclo);v.Parte=0;
    if(f<5){
        // Conservamos el perfil en la explicación y desplazamos el cabezal al nombrar los vecinos.
        if(f<2)v.Encuadre=Suave(z.Local,1.04,1.93);
        v.Recorrido=.035+.205*Suave(z.Local,1.25,1.98)+.516*Suave(z.Local,2.02,2.93)+.244*Suave(z.Local,3.02,3.74);
    }else if(f<14){
        v.Recorrido=.37+.63*Suave(z.Local,5.05,6.15);
        v.Parte=f<10?0:f<=12?f-9:u<.33?1:u<.68?2:3;
        e.Lupa=.85*Suave(z.Local,10.79,11.27)*(1.-Suave(z.Local,11.78,12.06));
        v.Detalle=e.Lupa>.49;
        // Movimiento a cámara lenta de un ejemplo de 26 µs, sin asignar una profundidad al estudio.
        if(f==6)z.Pulso=Vuelta(u*2.,1.);
        else if(f==7)z.Pulso=Suave(u,.06,.82);
        else if(f==8)z.Pulso=1.;
    }else{
        v.Parte=2;
        const double a=x-marcas[f>=25?25:14];
        v.Estudio=Vuelta(a*.25,Duracion);v.Atlas=Vuelta(a*.25,Ciclo);
        if(f>=17&&f<=24){
            const bool b=f>=20&&f<=22;
            e.Comparar(b?1:0);
            if(f==19){
                // El video se aparta durante el cálculo. En este intervalo solo se observa el modelo.
                v.Atlas=.13+.122*Suave(u,.04,.71);v.Par=-1;
            }
            if(f==21){
                // El plano de cuatro cámaras no muestra la salida aórtica.
                // Primero situar el anillo en el mismo corazón. Después se ve la apertura desde la aorta.
                v.SalidaVI=Suave(u,.032,.394);v.Atlas=.252+.148*Suave(u,.367,.916);v.Par=-1;
            }
            if(f==22){v.SalidaVI=1.-Suave(u,.005,.353);v.Par=-1;}
            if(f>=17&&f<=18)e.Lupa=.78*Suave(z.Local,17.04,17.32);
            else if(f==19)e.Lupa=.78*(1.-Suave(u,.2,.82));
            if(f==20)e.Lupa=.78*Suave(u,.03,.29)*(1.-Suave(u,.7,.96));
        }
        if(f==26)e.Comparar(u<.5?0:1);
        v.Detalle=e.Lupa>.49;
    }
    e.Origen=v;
    return z;
}
}

