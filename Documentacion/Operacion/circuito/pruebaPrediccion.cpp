// Compilar con -std=c++17 -I con la ruta de Source/BodyDesign.
#include "AstraPrediccion.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <initializer_list>
namespace P=AstraPrediccion;
int main(){
    P::Laboratorio p;AstraOrganosEnRed::Resumen z;
    int trayectorias=0,puntos=0;
    assert(!p.Activa()&&!p.Empezar(-1)&&!p.Empezar(7)&&!p.Anticipar(2));
    const int signos[]={1,0,2,0,0,2,0};
    for(int k=0;k<P::Cantidad;++k){
        const auto d=P::Experimento(k);
        const auto a=AstraOrganosEnRed::Resolver(d.Inicial,z);
        const auto b=AstraOrganosEnRed::Resolver(d.Final,z);
        std::printf("%i %.5f a %.5f. Sensor %.4f a %.4f. Gasto %.4f a %.4f.\n",k,d.Lectura(a),d.Lectura(b),a.Ciclo.Media,b.Ciclo.Media,a.Gasto,b.Gasto);
        assert(static_cast<int>(d.Direccion(a,b))==signos[k]);
        assert(AstraRelacionesRed::Plano(d.Celda)>=0&&AstraRelacionesRed::Plano(d.VerDesenlace)>=0);
        const auto& r=AstraRelacionesRed::Ver(b.U.Acoplar,d.PierdeSenal);
        if(k==0)assert(r.Relacion(6,11)==0&&a.Ciclo.Media==b.Ciclo.Media);
        if(k==1)assert(b.Ciclo.Media<a.Ciclo.Media&&b.Ciclo.MediaNativa>a.Ciclo.MediaNativa&&std::abs(b.Radio-.5)<1.e-10);
        if(k==2)assert(b.Ciclo.Media<a.Ciclo.Media&&b.Ciclo.MediaNativa>a.Ciclo.MediaNativa);
        if(k==3)assert(b.Gasto<a.Gasto&&b.Eyeccion<a.Eyeccion);
        if(k==4)assert(b.Ciclo.Media>a.Ciclo.Media&&b.U.Aorta>a.U.Aorta&&std::abs(b.Ciclo.Media-35.3)<.2&&b.Gasto<a.Gasto);
        if(k==5)assert(std::abs(b.Pulmonar-a.Pulmonar-6.)<1.e-9&&b.Gasto==a.Gasto);
        if(k==6)assert(std::abs(a.Gradiente-89.)<1.e-9&&std::abs(b.Gradiente-79.)<1.e-9);
        for(int i=0;i<3;++i)for(int fps:{24,30,59,120}){
            assert(p.Empezar(k)&&p.Activa()&&p.Etapa==P::Fase::Pregunta);
            assert(!p.Anticipar(-1)&&!p.Anticipar(3)&&!p.Rebobinar());
            assert(p.Anticipar(i)&&!p.Anticipar(i)&&!p.Avanzar(0.));
            double x=0.;
            for(int f=0;f<fps*3;++f){
                if(!p.Avanzar(1./fps))break;
                assert(p.Mezcla()>=x&&p.Mezcla()<=1.);x=p.Mezcla();
                assert(p.Mandos().Acoplar==a.U.Acoplar);
                assert(p.Desconectada()==(k==0&&p.Fraccion>=.5));
                if(f%fps==0||x==1.){
                    const auto u=AstraOrganosEnRed::Resolver(p.Mandos(),z);
                    assert(u.ErrorBalance<1.e-5&&std::isfinite(u.Ciclo.Media));
                    if(x==1.)assert(std::abs(d.Lectura(u)-d.Lectura(b))<1.e-8);
                }
                ++puntos;
            }
            assert(x==1.&&p.Etapa==P::Fase::Medido&&(int)p.Intento==i);
            assert(p.Rebobinar()&&!p.Rebobinar()&&!p.Anticipar(2));
            p.Recuperar();
            assert(!p.Desconectada()&&p.Etapa==P::Fase::Pregunta&&p.Intento==P::Cambio::Pendiente);
            assert(std::abs(d.Lectura(AstraOrganosEnRed::Resolver(p.Mandos(),z))-d.Lectura(a))<1.e-8);
            ++trayectorias;
        }
    }
    std::printf("OK. %i estados completos y %i cambios animados.\n",trayectorias,puntos);
}

