#pragma once
#include "AstraOrganosEnRed.h"
#include "AstraRelacionesRed.h"

// Siete predicciones reversibles. Mismas variables, unidades y límites que los
// controles libres. El acierto se determina al observar las dos soluciones de
// cada experimento, sin atribuir al simulador respuesta clínica individual.
namespace AstraPrediccion {
using Entrada=AstraEnlaceFisiologico::Mandos;
using Resultado=AstraEnlaceFisiologico::Lectura;
constexpr int Cantidad=7;
enum class Fase { Libre, Pregunta, Avance, Medido, Retorno };
enum class Cambio:int { Baja=0, Igual=1, Sube=2, Pendiente=3 };
struct Datos {
    Entrada Inicial{},Final{};
    int Celda=11,VerDesenlace=6;
    bool PierdeSenal=false;
    int Decimales=1;
    double Lectura(const Resultado& r)const{
        // Solo se aceptan resultados que el usuario ve en el grafo.
        switch(VerDesenlace){
        case 6:return r.Ciclo.Media;
        case 8:return r.Gasto;
        case 10:return r.Ciclo.MediaLecho;
        case 12:return r.Gradiente;
        case 13:return r.Aporte;
        case 14:return r.Pulmonar;
        default:return 0.;
        }
    }
    Cambio Direccion(const Resultado& antes,const Resultado& ahora)const{
        const double factor=Decimales==0?1.:Decimales==1?10.:100.;
        const double x=std::round(Lectura(antes)*factor),y=std::round(Lectura(ahora)*factor);
        return y>x?Cambio::Sube:y<x?Cambio::Baja:Cambio::Igual;
    }
};
inline Datos Experimento(int i){
    Datos d;
    if(i==3||i==4)d.Inicial.Acoplar=true;
    if(i==4)d.Inicial.Perdida=.58;
    d.Final=d.Inicial;
    switch(i){
    case 1:d.Celda=1;d.Final.Tono=.5/.705;d.VerDesenlace=10;break;
    case 2:d.Celda=5;d.Final.Nativa=1.;d.VerDesenlace=10;break;
    case 3:d.Celda=3;d.Final.Perdida=.58;d.VerDesenlace=13;d.Decimales=0;break;
    case 4:d.Celda=11;d.Final.Carga=1.18;d.VerDesenlace=8;d.Decimales=2;break;
    case 5:d.Celda=4;d.Final.Auricula=14.;d.VerDesenlace=14;break;
    case 6:d.Celda=2;d.Final.Venosa=16.;d.VerDesenlace=12;break;
    default:d.PierdeSenal=true;break;
    }
    return d;
}
struct Laboratorio {
    Fase Etapa=Fase::Libre;
    Cambio Intento=Cambio::Pendiente;
    int Caso=-1;
    double Fraccion=0.;
    Datos D{};
    bool Activa()const{return Etapa!=Fase::Libre;}
    bool Empezar(int n){
        if(n<0||n>=Cantidad)return false;
        Etapa=Fase::Pregunta;Intento=Cambio::Pendiente;Caso=n;Fraccion=0.;D=Experimento(n);
        return true;
    }
    bool Anticipar(int opcion){
        if(Etapa!=Fase::Pregunta||opcion<0||opcion>2)return false;
        Intento=static_cast<Cambio>(opcion);Etapa=Fase::Avance;
        Fraccion=0.;return true;
    }
    bool Avanzar(double dt){
        if(Etapa!=Fase::Avance||!(dt>0.)||!std::isfinite(dt))return false;
        // Este tiempo solo anima la variación entre escenarios.
        // No representa un tiempo de respuesta fisiológica o farmacológica.
        Fraccion+=dt/2.4;
        if(Fraccion>=1.-1.e-10){Fraccion=1.;Etapa=Fase::Medido;}
        return true;
    }
    double Mezcla()const{return Fraccion*Fraccion*(3.-2.*Fraccion);}
    Entrada Mandos()const{return AstraEnlaceFisiologico::Entre(D.Inicial,D.Final,Mezcla());}
    bool Desconectada()const{return D.PierdeSenal&&Fraccion>=.5;}
    bool Rebobinar(){
        if(Etapa!=Fase::Avance&&Etapa!=Fase::Medido)return false;
        Etapa=Fase::Retorno;return true;
    }
    void Recuperar(){if(Etapa==Fase::Retorno)Empezar(Caso);}
};
}

