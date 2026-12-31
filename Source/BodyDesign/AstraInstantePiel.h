#pragma once
// Reloj compartido por el pecho, el bisel, la sección y el mapa de regreso.
// Los umbrales son claves de montaje. No describen velocidad, posición ni
// profundidad para ejecutar una intervención. El eje Z pertenece al atlas.
#include "AstraBarreraPiel.h"
namespace AstraInstantePiel {
using AstraBarrera::Recorta;
using AstraBarrera::Suave;
using AstraBarrera::Interp;
constexpr double Nivel=46.25;
constexpr double Inicio=.111,Fin=.335,Centro=(Inicio+Fin)*.5;
constexpr double Mitad=7.85;
constexpr double Retardo=.042;
constexpr double Distancia=.038;
// Breve cámara lenta sólo al atravesar la región señalada. Así se distinguen
// la entrada y la rotura, conservando una única posición y un sentido de avance.
inline double Fraccion(double u){
    const double d=u<Centro?Centro-u:u-Centro;
    const double c=Suave(Retardo+.003,Fin-Centro,d);
    const double r=Recorta(.028*d/(Fin-Centro))*(1.-c)+c;
    return .5+(u<Centro?-.5:.5)*r;
}
inline double Altura(double u){return Nivel+Mitad*(1.-2.*Fraccion(u));}
inline double Avance(double u,double z){
    return Suave(0.,.46,z-Altura(u))*Suave(Nivel-Mitad-.02,Nivel-Mitad+.42,z)*
           (1.-Suave(Nivel+Mitad-.38,Nivel+Mitad,z));
}
inline double TiempoAsa(double u){
    return Recorta(.25+(u-Centro)*(.75/Retardo));
}
inline double FaseHoja(double t){
    return Centro+(Recorta(t)-.25)*(Retardo/.75);
}
inline double AntesDeCortar(){return .155;}
inline double Lado(double u){return Suave(.320,.371,u);}
inline double Hueso(double u){return Suave(.395,.555,u);}
inline double Separar(double u){return .025*Lado(u)+.975*Hueso(u);}
inline double Sombra(double u){return Suave(.047,Inicio,u)*(1.-Suave(Fin,.368,u));}
inline double Retirar(double u){return Suave(Fin,.383,u);}
inline double Punto(double u){
    AstraBarrera::Ensayo e;
    e.T=TiempoAsa(u);
    const auto f=AstraBarrera::Fuente(e,e.T);
    return Recorta(f.Asa/.22)*(1.-Suave(.483,.582,u));
}
inline double Guia(double u){
    return Suave(.050,.123,u)*(1.-Suave(.953,1.,u));
}
// Empalmes de la clase narrada. Se pueden recorrer también hacia atrás.
struct Momento {
    int N;
    double U; // relativo a una frase
    double P=.0; // reloj del tórax, no segundos de acto clínico
    double T=.0; // fase de la lesión o del ensayo
    double Cerca=.0; // ampliación del punto, antes de girar el plano
    double Giro=.0; // orientación de la sección virtual
    bool B=false;
    bool Ensayo()const{return N>=15&&N<=19;}
    bool Torax()const{return N<=4||N>=23;}
    bool Atlas()const{return N==7||N==8;}
    bool Red()const{return N>=20&&N<=22;}
    bool Laboratorio()const{return N==6;}
    // Reencuadre en el mismo espacio tridimensional. La reproducción aislada
    // conserva su propio inicio. En la operación el último plano devuelve
    // la perspectiva del tórax antes de que llegue el paso del esternón.
    double VistaDeLaLupa(bool enlazada,double segundosDeFrase)const{
        if(enlazada&&N==3)return Suave(0.,1.40,segundosDeFrase);
        if(enlazada&&N==24)return 1.-Suave(.72,.986,U);
        return 1.;
    }
    Momento(int i,double u):N(i),U(Recorta(u)){
        const double k=Suave(.0,1.,U);
        P=.385;
        switch(i){
        case 0:P=Interp(0.,.054,k);break;
        case 1:P=Interp(.054,.149,k);break;
        case 2:P=Interp(.149,.312,k);Cerca=.286*Suave(.12,.98,U);break;
        case 3:P=Interp(.312,.385,k);Cerca=.286+.124*k;break;
        case 4:Cerca=.41+.59*k;break;
        case 5:P=Interp(.385,AntesDeCortar(),Suave(.02,.36,U));Giro=Suave(.40,.94,U);break;
        case 6: case 7: case 8: case 9: case 10:P=AntesDeCortar();break;
        case 11:P=Interp(AntesDeCortar(),FaseHoja(0.),k);break;
        case 12: case 13: case 14:
            // La pared queda íntegra al final de la frase anterior. El comienzo
            // de «ahora sí» lleva el filo al vaso y el resto muestra la salida.
            T=i==14?.50+.5*Suave(.0,.79,U):i==13?.25+.25*(.442*Suave(.0,.256,U)+.558*Suave(.18,1.,U)):.25*k;
            P=i==14?Interp(FaseHoja(T),.385,Suave(.79,1.,U)):FaseHoja(T);
            break;
        case 15:T=.5*U;break;
        case 16:T=.5+.5*U;break;
        case 17:T=1.-Suave(.014,.56,U);break;
        case 18:B=true;T=.5*U;break;
        case 19:B=true;T=.5+.5*U;break;
        case 20:case 21:case 22:B=true;T=1.;break;
        case 23:P=Interp(.385,.594,Suave(.20,.93,U));Cerca=1.-Suave(.01,.82,U);break;
        case 24:P=Interp(.594,1.,k);break;
        default:break;
        }
    }
    AstraBarrera::Ensayo Muestra()const{
        AstraBarrera::Ensayo e;
        if(Ensayo()||Red())e.Modo=B?AstraBarrera::Caso::Control:AstraBarrera::Caso::Aspirar;
        e.T=Recorta(T);return e;
    }
};
}
