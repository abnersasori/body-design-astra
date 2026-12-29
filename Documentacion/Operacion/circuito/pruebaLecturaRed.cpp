// g++ -std=c++17 -Wall -Wextra -Werror -O2 pruebaLecturaRed.cpp -I../../../Source/BodyDesign -o pruebaRed
#include "AstraRelacionesRed.h"
#include <cstdio>
#include <initializer_list>
#include <cassert>
using namespace AstraRelacionesRed;
int main(){
    int grafos=0,casos=0,zonas=0;
    for(const bool latido:{false,true})for(const bool falta:{false,true}){
        const auto& m=Ver(latido,falta);
        ++grafos;
        assert(m.Vinculado==latido&&m.Perdida==falta);
        assert(m.Total==(latido?16:17)-int(falta));
        assert(m.Relacion(6,11)==int(!falta));
        assert(m.Relacion(8,14)==int(!latido));
        assert(m.Relacion(14,9)==(latido?1:-1));
        assert(m.Relacion(2,10)==1&&m.Relacion(10,1)==-1);
        assert(m.Relacion(7,12)==1&&m.Relacion(6,12)==0);
        for(int i=0;i<N;++i){
            assert(m.Relacion(i,i)==2&&!(m.Antes[i]&m.Despues[i]));
            assert(!(m.Antes[i]&(1u<<i))&&!(m.Despues[i]&(1u<<i)));
            for(int j=0;j<N;++j){
                if(i!=j)assert(m.Relacion(i,j)==-m.Relacion(j,i));
                ++casos;
            }
            for(int k=0;k<m.Total;++k){
                const auto& a=m.Pasos[k];
                assert(m.Relacion(a.Fuente,a.Destino)==1);
                if(a.Destino==i)assert(m.Ruta(i,a)==-1);
                if(a.Fuente==i)assert(m.Ruta(i,a)==1);
            }
        }
    }
    const int esperados[]={0,1,4,2,3,0,0,4,2,3,0,5,4,2,3};
    assert(Plano(-1)==-1&&Plano(15)==-1&&Desplazar(-1,1,0)==0);
    for(int i=0;i<N;i++){
        assert(Plano(i)==esperados[i]);
        assert(Desplazar(i,0,-1)==(i%5?i-1:i));
        assert(Desplazar(i,0,1)==(i%5<4?i+1:i));
        assert(Desplazar(i,-1,0)==(i>=5?i-5:i));
        assert(Desplazar(i,1,0)==(i<10?i+5:i));
    }
    assert(Celda(0,0,0,0,0,0)==-1);
    for(double w:{588.,721.,988.,1337.})for(double h:{179.,277.,366.,563.}){
        const double x=412.5,y=99.25,c=(w-91.)/3.,r=h/5.;
        for(int i=0;i<N;++i){
            const double u=x+(i/5)*(c+45.5),v=y+(i%5)*r;
            for(double a:{.001,.5,.999})for(double b:{.001,.5,.999}){
                assert(Celda(u+c*a,v+(r-8.)*b,x,y,w,h)==i); ++zonas;
            }
            assert(Celda(u+c+.3,v+3,x,y,w,h)==-1);
            assert(Celda(u+c*.5,v+r-3,x,y,w,h)==-1);
            zonas+=2;
        }
    }
    std::printf("OK %i grafos / %i relaciones / %i puntos\n",grafos,casos,zonas);
}
