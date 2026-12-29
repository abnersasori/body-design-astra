#pragma once
#include <algorithm>
#include <cmath>

// Un estado por instante. El visor y las comprobaciones usan este mismo contrato.
// Sümer et al. doi:10.1007/s11695-020-04551-y. Tablas 2 y 3, grupo C, n = 30.
// Una medida es media y desviación estándar. El reloj visual, la excursión y la
// curva a lo largo de una respiración son esquemas y no registros de pacientes.
namespace AstraPresionAbdominal {
inline constexpr int Total=32;
struct Medida { double Media, Dispersion; };
struct Toma { Medida Pico, Meseta, CO2; };
inline constexpr Toma Datos[4]={
    {{26.2,4.5},{22.5,4.7},{40.8,5.9}},
    {{30.3,3.8},{26.1,5.6},{44.6,4.8}},
    {{24.5,3.3},{21.3,3.0},{42.7,4.9}},
    {{25.0,3.3},{21.8,3.2},{40.4,5.7}}
};
inline constexpr double Cambio=Datos[1].Pico.Media-Datos[0].Pico.Media;
inline constexpr double Parte=(Datos[1].Meseta.Media-Datos[0].Meseta.Media)/Cambio;
inline constexpr double Inicial=8.; // base gráfica según la PEEP fijada en el estudio
inline double Uno(double x){return std::isfinite(x)?std::clamp(x,0.,1.):0.;}
inline double Rampa(double x,double a,double b){const double f=Uno((x-a)/(b-a));return f*f*(3.-2.*f);}
struct Punto{
    double Pico=26.2,Meseta=22.5;
    double Salto()const{return Pico-Meseta;}
};
inline Punto Registro(int grupo) {
    const auto& z=Datos[std::clamp(grupo,0,3)];
    return {z.Pico.Media,z.Meseta.Media};
}
// Dos extremos de un reparto de presión. A volumen y flujo de entrada fijos,
// con respiración pasiva y PEEP total constante. Sin ajustar una resistencia
// clínica. El pico no depende de cómo se reparta el cambio.
inline Punto Hipotesis(double parteElastica,double aumento=1.) {
    const double d=Cambio*Uno(aumento);
    return {Datos[0].Pico.Media+d,Datos[0].Meseta.Media+d*Uno(parteElastica)};
}
struct Pulmon{
    double Fase=0.,Expansion=0.;
};
inline Pulmon Respirar(double t){
    const double f=t/4.5-std::floor(t/4.5);
    return {f,f<.42?Uno(f/.42):f<.59?1.:1.-Rampa(f,.59,.986)};
}
// Forma esquemática de presión frente al tiempo. El cociente de los tiempos
// se eligió para leer las fases. El estudio no publicó la traza del ventilador.
inline double Curva(Punto p,double t) {
    const double f=Uno(t);
    if(f<.42)return Inicial+p.Salto()*Rampa(f,0.,.018)+(p.Meseta-Inicial)*(f/.42);
    if(f<.59)return p.Pico-p.Salto()*Rampa(f,.42,.452);
    return Inicial+(p.Meseta-Inicial)*(1.-Rampa(f,.59,.681));
}
struct Estado {
    int Frase=0,Plano=0,TomaReal=0;
    double Vista=0.,Carga=0.,Tiempo=0.,Progreso=0.,Mezcla=0.,Aumento=0.;
    bool Modelo=false,Regreso=false;
    Punto Valores()const{return Modelo?Hipotesis(Mezcla,Aumento):Registro(TomaReal);}
    Pulmon Fase()const{return Respirar(Tiempo);}
};
inline Estado Clase(double t,const double* marcas,const int* vistas,double duracion) {
    Estado z;
    int i=0;
    while(i<Total-1&&t>=marcas[i+1])++i;
    z.Frase=i;z.Plano=vistas[i];
    const double u=Uno((t-marcas[i])/((i<Total-1?marcas[i+1]:duracion)-marcas[i]));
    z.Progreso=u;
    int a=i,d=i+1;
    while(a>0&&vistas[a-1]==vistas[i])--a;
    while(d<Total&&vistas[d]==vistas[i])++d;
    z.Vista=Uno((t-marcas[a])/((d<Total?marcas[d]:duracion)-marcas[a]));
    z.Tiempo=i>=20?t-marcas[20]:t;
    z.TomaReal=(i<10||i==15)?0:(i<27||i==31)?1:i<29?2:3;
    z.Carga=z.TomaReal==1?1.:0.;
    if(i<8){
        z.Carga=i<4?0.:i==4?.52*Rampa(u,.025,.665):i==5?.52+.48*Rampa(u,.08,.75):i==7?1.-Rampa(u,.64,.98):1.;
        z.TomaReal=0;
    }
    if(i==15)z.Carga=1.-Rampa(u,0.,.24);
    if(i==10){z.Carga=Rampa(u,.03,.58);z.TomaReal=u<.6?0:1;}
    if(i==27){z.Carga=1.-Rampa(u,.03,.475);z.TomaReal=u<.5?1:2;}
    if(i>=16&&i<=21){
        z.Modelo=true;z.Mezcla=i>=20?1.:0.;
        z.Aumento=i==16?0.:i==17||i==20?Rampa(u,.075,.72):i==19?1.-Rampa(u,.05,.74):1.;
        z.Regreso=i==19&&z.Aumento>0.&&z.Aumento<1.;
        // Aquí se cambia el reparto de presiones. La deformación de la
        // cúpula ilustra una posible carga externa y no se estima de la curva.
        z.Carga=z.Mezcla*z.Aumento;
        z.Tiempo=t-marcas[i<20?16:20];
        if(i==19){
            const double fin=std::fmod(marcas[19]-marcas[16],4.5);
            z.Tiempo=(fin<1.?fin+4.5:fin)*z.Aumento;
        }
    }
    if(i==31)z.Carga=Rampa(u,.05,.62);
    return z;
}
struct Mesa{
    Estado Vista{};
    double CargaAnterior=0.,TiempoPaso=1.,Vuelta=-1.,Amplitud=1.,Desde=0.;
    bool Libre=false,Pausa=false,Fuentes=false,VozPrevia=false,Copiado=false,Anatomia=false;
    void Elegir(int toma){
        Anatomia=false;CargaAnterior=Vista.Carga;TiempoPaso=0.;Vuelta=-1.;
        Vista.TomaReal=std::clamp(toma,0,3);Vista.Modelo=false;
        Vista.Plano=4;Vista.Vista=.54;Vista.Regreso=false;
    }
    void Repartir(double parte){
        Anatomia=false;Vuelta=-1.;Vista.Regreso=false;
        Vista.Modelo=true;Vista.Plano=3;Vista.Vista=.61;
        Vista.Mezcla=Uno(parte);Vista.Aumento=1.;Vista.Carga=Vista.Mezcla;
    }
    void Rebobinar(){
        Desde=Vista.Tiempo;Amplitud=Vista.Aumento;CargaAnterior=Vista.Carga;
        Vuelta=0.;Vista.Regreso=true;
    }
    void Avanzar(double dt){
        if(!Libre||Fuentes)return;
        if(Vuelta>=0.){
            Vuelta=Uno(Vuelta+dt/2.);
            const double k=1.-Rampa(Vuelta,0.,1.);
            Vista.Carga=CargaAnterior*k;Vista.Aumento=Amplitud*k;
            Vista.Tiempo=std::fmod(Desde,4.5)*k;
            if(Vuelta>=1.){
                Vista.Regreso=false;Vuelta=-1.;TiempoPaso=1.;Pausa=true;
                Vista.Tiempo=Vista.Carga=Vista.Aumento=0.;
                if(!Vista.Modelo)Vista.TomaReal=0;
            }
        }else{
            if(!Pausa)Vista.Tiempo+=dt;
            if(!Vista.Modelo&&TiempoPaso<1.){
                TiempoPaso=Uno(TiempoPaso+dt/.72);
                Vista.Carga=CargaAnterior+((Vista.TomaReal==1?1.:0.)-CargaAnterior)*Rampa(TiempoPaso,0.,1.);
            }
        }
    }
};
}
