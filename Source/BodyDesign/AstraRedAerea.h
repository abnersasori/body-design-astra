#pragma once
// Mecánica pulmonar reducida, sin dependencia de Unreal. Las dos unidades son
// regiones ideales, no lóbulos específicos. cmH2O, L, s. Volumen sobre el reposo.
#include <algorithm>
#include <cmath>
#include <array>
namespace AstraRed {
constexpr double Circulo=6.283185307179586476925286766559;
constexpr int Puntos=300;
struct FEntrada {
    double radioB=1., cedenciaB=1., frecuencia=12.;
    double periodo() const{return 60./frecuencia;}
    static constexpr double Rc=.8, Ra=2.4, Ca=.05;
    double Rb() const{return Ra/std::pow(radioB,4.);}
    double Cb() const{return Ca*cedenciaB;}
    static double motor(double fase){
        return fase<.7?5.17*.5*(1.-std::cos(Circulo*fase/.7)):0.;
    }
};
struct FSalida {
    double presion=0.,nodo=0.,qa=0.,qb=0.,va=0.,vb=0.;
    double caudal()const{return qa+qb;}
    double volumen()const{return va+vb;}
};
struct FSolver {
    double previoA=0,previoB=0;
    // Punto medio implícito. La resistencia común acopla ambas ecuaciones.
    FSalida paso(const FEntrada& par,double P,double dt){
        const double Ca=FEntrada::Ca,Cb=par.Cb(),R=FEntrada::Rc;
        const double aa=R+FEntrada::Ra+.5*dt/Ca, bb=R+par.Rb()+.5*dt/Cb;
        const double da=P-previoA/Ca,db=P-previoB/Cb,det=aa*bb-R*R;
        const double a=(da*bb-db*R)/det,b=(db*aa-da*R)/det;
        const FSalida y{P,P-R*(a+b),a,b,previoA+dt*.5*a,previoB+dt*.5*b};
        previoA+=dt*a;previoB+=dt*b;
        return y;
    }
};
struct FCiclo {
    FEntrada par;
    std::array<FSalida,Puntos+1> datos{};
    double volumenCorriente=0.,excursionA=0.,excursionB=0.,trabajoRes=0.,errorCierre=0.;
    int ciclos=0;
    // Cada cambio de deslizador calcula otro ciclo periódico. La película y
    // el grafo siguen teniendo su propio estado con su propio reloj.
    void resolver(){
        constexpr int subdiv=9;
        const double dt=par.periodo()/(Puntos*subdiv);
        FSolver s;
        for(int k=0;k<80;k++){
            const double a=s.previoA,b=s.previoB;
            for(int j=0;j<Puntos*subdiv;++j){
                s.paso(par,FEntrada::motor((j+.5)/(Puntos*subdiv)),dt);
            }
            errorCierre=std::abs(a-s.previoA)+std::abs(b-s.previoB);
            ciclos=k+1;if(errorCierre<1.e-11)break;
        }
        double minA=10.,maxA=-10.,minB=10.,maxB=-10.,mn=10.,mx=-10.;
        trabajoRes=0.;
        for(int j=0;j<Puntos*subdiv;++j){
            FSalida y=s.paso(par,FEntrada::motor((j+.5)/(Puntos*subdiv)),dt);
            if(j%subdiv==0)datos[j/subdiv]=y;
            minA=std::min(minA,y.va);maxA=std::max(maxA,y.va);
            minB=std::min(minB,y.vb);maxB=std::max(maxB,y.vb);
            mn=std::min(mn,y.volumen());mx=std::max(mx,y.volumen());
            trabajoRes+=dt*(FEntrada::Rc*y.caudal()*y.caudal()+FEntrada::Ra*y.qa*y.qa+par.Rb()*y.qb*y.qb);
        }
        datos[Puntos]=datos[0];
        volumenCorriente=mx-mn;excursionA=maxA-minA;excursionB=maxB-minB;
        // 1 cm de agua convencional * 1 litro = 0,0980665 J
        trabajoRes*=.0980665;
    }
    static FSalida mezcla(const FSalida& a,const FSalida& b,double u){
        const double v=1.-u;
        return {v*a.presion+u*b.presion,v*a.nodo+u*b.nodo,v*a.qa+u*b.qa,v*a.qb+u*b.qb,
            v*a.va+u*b.va,v*a.vb+u*b.vb};
    }
    FSalida leer(double fase) const{
        const double f=std::clamp(fase,0.,1.)*Puntos;
        const int j=std::min(Puntos-1,int(f));
        return mezcla(datos[j],datos[j+1],f-j);
    }
};
}
