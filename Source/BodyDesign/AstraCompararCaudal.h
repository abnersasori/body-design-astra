#pragma once
#include "AstraPulsoCalibrado.h"

// Un ensayo acotado vinculado a dos tablas agregadas. Nunca sustituye los controles de F5.
// Cierre del ciclo y área acumulada dependen de la misma fase que usan el cursor y la sonda.
namespace AstraCompararCaudal {
namespace PC=AstraPulsoCalibrado;
namespace CP=AstraCircuitoPuente;
constexpr double Duracion=60./63.;
constexpr double Multiplicador=Duracion/CP::Periodo;
constexpr double Lectura=1./6.;
constexpr double FinLlenado=CP::CierreMitral/CP::Periodo,FinEyeccion=CP::CierreAortica/CP::Periodo;
inline double Limite(double q) { return !std::isfinite(q)||q<0.?0.:q>1.?1.:q; }
struct Desplazamiento { double Injerto,Nativa,Distal; };
struct Comparacion {
    // En la externa cambian los datos de contraste. La curva sigue siendo la de la vía abierta.
    int Grupo=1,Variante=1,Retorno=1,Medida=0;
    bool Pausa=false,Sonda=false;
    double Fraccion=0.,Vueltas=0.,Retroceso=0.,Origen=0.;
    PC::SerieEnsayo Serie,Referencia;
    static PC::SerieEnsayo Calcular(int g,int v){
        const auto& par=PC::Variantes[v>=0&&v<3?v:1];
        return PC::Simular({par.PAM,g==0?0.:par.Nativa,par.Puente},{par.PAM,par.FC,1.,par.Transmural});
    }
    void Recalcular(){
        Serie=Calcular(Grupo,Variante);
        Referencia=Variante==1?Serie:Calcular(Grupo,1);
    }
    void Empezar(bool externa){
        Grupo=Retorno=externa?2:1;
        Variante=1;Medida=0;Sonda=Pausa=false;Vueltas=Origen=Retroceso=Fraccion=0.;Recalcular();
    }
    void Elegir(int grupo,int variante){
        if(grupo<0||grupo>2||variante<0||variante>2)return;
        if(grupo==Grupo&&variante==Variante)return;
        Grupo=grupo;Variante=variante;Retroceso=0.;Recalcular();
    }
    void Posicion(double u){Fraccion=Limite(u);Pausa=true;Retroceso=0.;}
    void Alternar(){if(!Retroceso)Pausa=!Pausa;}
    void Reiniciar(){Empezar(Retorno==2);Pausa=true;}
    void Rebobinar(){
        if(Fraccion<.005){Reiniciar();return;}
        Origen=Fraccion;Retroceso=1.;Pausa=false;
    }
    void Tick(double segundos){
        if(!std::isfinite(segundos)||segundos<=0.||Pausa)return;
        if(Retroceso>0.){
            Retroceso-=segundos/.85;
            if(Retroceso<=0.){Reiniciar();return;}
            Fraccion=Origen*Retroceso*Retroceso*(3.-2.*Retroceso);return;
        }
        const double t=Fraccion+Lectura*segundos/Duracion;
        // Si un tick termina en el cierre dentro del error de redondeo, empezá el siguiente ciclo.
        const double ciclos=std::floor(t+1.e-12);
        Vueltas+=ciclos;
        Fraccion=Limite(t-ciclos);
    }
    double Reloj()const{return Fraccion*Duracion;}
    double RelojModelo()const{return Fraccion*CP::Periodo;}
    bool Relajacion()const{return Fraccion<FinLlenado||Fraccion>=FinEyeccion;}
    const PC::Grupo& Publicado()const{return PC::Grupos[Grupo];}
    CP::Muestra Instante()const{return Serie.En(Reloj());}
    Desplazamiento Viaje()const{
        // Integral exacta de la señal interpolada, incluido un tramo fraccional.
        // Se normaliza la velocidad del dibujo igual que en el laboratorio. Sin inferir velocidad en cm/s.
        const double paso=Duracion/CP::N;
        Desplazamiento p={Serie.Media*Duracion*Vueltas,Serie.MediaNativa*Duracion*Vueltas,Serie.MediaLecho*Duracion*Vueltas};
        auto sumar=[&](const CP::Muestra& a,const CP::Muestra& b,double dt){
            p.Injerto+=.5*dt*(a.QPuente+b.QPuente);
            p.Nativa+=.5*dt*(a.QNativa+b.QNativa);
            p.Distal+=.5*dt*(a.QLecho+b.QLecho);
        };
        int k=int(Fraccion*CP::N);
        if(k>=CP::N)k=CP::N-1;
        for(int i=0;i<k;i++)sumar(Serie.P[i],Serie.P[i+1],paso);
        sumar(Serie.P[k],Instante(),Reloj()-k*paso);
        return {p.Injerto/35.48412,p.Nativa/22.,p.Distal/48.79};
    }
};
} // AstraCompararCaudal
