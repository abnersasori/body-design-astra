#pragma once
#include <cmath>
// El video clínico y el corazón del atlas proceden de personas distintas.
// Nunca inferir frecuencia, velocidad, tiempo valvular o fracción de eyección del caso a partir de la maqueta.
namespace AstraEcoDocente {
constexpr int N=136;
constexpr double Hz=25., Duracion=N/Hz, Ciclo=.8;
inline double Limitar(double x){return !std::isfinite(x)||x<0.?0.:x>1.?1.:x;}
inline double Vuelta(double t,double duracion){
    if(!std::isfinite(t))return 0.;
    const double f=t-std::floor(t/duracion)*duracion;return f<0.||f>=duracion-1.e-10?0.:f;
}
struct Posicion {
    int Plano=0,Parte=0,Par=-1;
    bool Pausa=false,Detalle=false;
    double Atlas=0.,Estudio=0.,Recorrido=0.;
    // Vistas de contexto del atlas. Se conservan al pasar de la voz a la exploración libre.
    double Encuadre=-1.,SalidaVI=-1.;
    int Cuadro()const{
        int n=int(std::floor(Estudio*Hz+.0000001));
        return n<0?0:n>=N?N-1:n;
    }
    void Ubicar(int n){
        Estudio=(n<0?0:n>=N?N-1:n)/Hz;
        Par=-1;Pausa=true;
    }
    void Avanzar(double dt,double velocidad){
        if(Pausa||dt<=0.||!std::isfinite(dt))return;
        const double d=dt*Limitar(velocidad);
        Encuadre=-1.;
        Atlas=Vuelta(Atlas+d,Ciclo);
        if(Plano==2)Estudio=Vuelta(Estudio+d,Duracion);
        else{
            const double dur=Plano==0?6.:3.;
            Recorrido=Limitar(Recorrido+dt/dur);
            if(Recorrido>=1.)Pausa=true;
        }
    }
};
struct Mesa {
    Posicion Vista,Origen,Salida;
    double Restante=0.,Lupa=0.,Velocidad=.25;
    void Entrar(int plano,int parte,double reloj,double u){
        Restante=Lupa=0.;Velocidad=.25;
        Vista=Posicion{};
        Vista.Plano=plano==0||plano==1?plano:2;
        Vista.Parte=parte<0||parte>3?0:parte;
        Vista.Atlas=Vuelta(reloj,Ciclo);
        Vista.Estudio=Vuelta(reloj,Duracion);
        if(Vista.Plano==2)Vista.Parte=2;
        Vista.Recorrido=Limitar(u);Vista.Pausa=Vista.Plano!=2&&Vista.Recorrido>=.999;
        Origen=Vista;
    }
    void Elegir(int plano){
        if(plano<0||plano>2)return;
        const int p=plano==2?2:0;
        Entrar(plano,p,0.,0.);
    }
    void Detener(){Restante=0.;Vista.Pausa=true;}
    void Invertir(){
        if(Restante>0.){Detener();return;}
        if(Vista.Pausa&&Vista.Plano!=2&&Vista.Recorrido>=.999)Vista.Recorrido=0.;
        Vista.Pausa=!Vista.Pausa;
        Vista.Par=-1;
    }
    void RelojVideo(double u){Detener();Vista.Ubicar(int(Limitar(u)*(N-1)+.5));}
    void RelojModelo(double u){Detener();Vista.Atlas=Limitar(u)*(Ciclo-1e-8);Vista.Par=-1;}
    void Via(double u){Detener();Vista.Encuadre=-1.;Vista.Recorrido=Limitar(u);}
    // Solo dos instantes de orientación visual del video de Jan (índices con base cero).
    // .13 y .40 s son estados elegidos del modelo independiente de 75 lpm.
    void Comparar(int par){
        if(Vista.Plano!=2||par<0||par>1)return;
        Detener();Vista.SalidaVI=-1.;Vista.Ubicar(par==0?14:24);
        Vista.Atlas=par==0?.13:.40;
        Vista.Par=par;Vista.Parte=2;
    }
    void Pasar(int delta){Detener();Vista.Ubicar((Vista.Cuadro()+N+(delta<0?-1:1))%N);}
    void Restaurar(){
        if(Restante>0.)return;
        Salida=Vista;Restante=.84;Vista.Pausa=true;Vista.Par=-1;
        Vista.Detalle=Origen.Detalle;Vista.Parte=Origen.Parte;
    }
    void Tick(double dt){
        if(!std::isfinite(dt)||dt<=0.)return;
        const double e=Vista.Detalle?1.:0.;
        Lupa=e+(Lupa-e)*std::exp(-dt*10.);
        if(Restante>0.){
            Restante=Restante>dt?Restante-dt:0.;
            const double a=Limitar(Restante/.84),u=a*a*(3.-2.*a);
            Vista.Estudio=Origen.Estudio+(Salida.Estudio-Origen.Estudio)*u;
            Vista.Atlas=Origen.Atlas+(Salida.Atlas-Origen.Atlas)*u;
            Vista.Recorrido=Origen.Recorrido+(Salida.Recorrido-Origen.Recorrido)*u;
            if(Restante==0.){Vista=Origen;Vista.Pausa=true;}
        }else Vista.Avanzar(dt,Velocidad);
    }
};
}

