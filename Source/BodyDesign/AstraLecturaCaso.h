#pragma once
#include "CoreMinimal.h"

// Esta sesión pertenece al investigador, no al reloj del caso observado.
// No asignar segundos ni latidos a la abscisa de las trazas impresas.
namespace AstraLecturaCaso {
struct Traza {
    TArray<double> Serie;
    TArray<FIntPoint> Huecos;
    double X0=0.,Y0=0.,Publicada=0.,MediaGrafica=0.,Px100=46.4;
    bool Completa()const{return Serie.Num()==757;}
    int Columna(double u)const{return FMath::Clamp(FMath::RoundToInt(756.*u),0,756);}
    bool Interpolada(int k)const{
        for(const auto& h:Huecos)if(h.X<=k&&k<=h.Y)return true;
        return false;
    }
};
struct Lectura {
    Traza Registros[4];
    int Paso=-1;
    bool Gong=false,Foto=false,Pausa=false,Detallar=false,TiempoAtras=false,Pared=false;
    double Curso=0.,Lupa=0.,Foco=0.,Previo=0.,Destino=0.,Fase=1.,Reloj=0.;
    bool Activa()const{return Paso>=0;}
    bool Grafica()const{return Activa()&&Gong&&!Foto;}
    bool Angio()const{return Activa()&&!Gong&&(Paso==1||Paso==2);}
    bool HayDetalle()const{return Activa()&&(Gong||Angio()||Paso==0);}
    int IdCurva()const{return Paso==1?2:Paso==2?1:Paso;}
    const Traza& Actual()const{return Registros[IdCurva()];}
    bool Resultado()const{return Paso>=2;}
    double Tono()const{return Foco;}
    void Seleccionar(int i,bool animar=true){
        if(i<0||i>3)return;
        const bool previoVaso=Angio();
        Paso=i;Foto=false;TiempoAtras=false;Pausa=false;
        if(!Angio())Pared=false;
        // Las figuras cambian de una en una. Sólo el modelo de pared interpola.
        Curso=.0;Lupa=0.;Detallar=false;Previo=Foco;
        Destino=Paso==1?1.:0.;
        Fase=animar&&previoVaso&&Angio()&&FMath::Abs(Foco-Destino)>.000001?0.:1.;
        if(Fase==1.)Foco=Destino;
    }
    void Empezar(bool caso,int i){
        Paso=-1;Gong=caso;Pared=false;Reloj=0.;Seleccionar(i,false);
    }
    void Rebobinar(){
        if(!Activa())return;
        // El retorno recorre la lectura. No se extrapola una evolución entre imágenes del caso.
        if(Gong){
            Foto=false;TiempoAtras=true;Pausa=false;Detallar=false;
        }else{
            Seleccionar(1);TiempoAtras=Fase<1.;
        }
    }
    void Tick(double dt){
        if(!Activa())return;
        Lupa=FMath::Clamp(Lupa+(Detallar?1.:-1.)*dt*2.75,0.,1.);
        if(Pausa||Foto)return;
        Reloj+=dt;
        if(Fase<1.){
            Fase=FMath::Min(1.,Fase+dt/1.72);
            Foco=FMath::Lerp(Previo,Destino,FMath::SmoothStep(0.,1.,Fase));
            if(Fase>=1.)TiempoAtras=false;
        }
        if(!Gong)return;
        if(TiempoAtras){
            Curso=FMath::Max(0.,Curso-dt*.95);
            if(Curso<=0.){Seleccionar(0);Pausa=true;Reloj=0.;}
        }else{
            Curso=FMath::Min(1.,Curso+dt/15.);
            if(Curso>=1.)Pausa=true;
        }
    }
};
bool Cargar(Lectura& estado);
}
