#pragma once
// Grafo de lectura de los quince valores visibles en el laboratorio. Los valores
// los suministra AstraOrganosEnRed. No se retroalimenta un número de pantalla.
namespace AstraRelacionesRed {
inline constexpr int N=15;
// Columna por columna. El índice del plano se comparte entre ratón y teclado.
inline constexpr int Plano(int cifra){
    constexpr int ruta[]={0,1,4,2,3, 0,0,4,2,3, 0,5,4,2,3};
    return cifra>=0&&cifra<N?ruta[cifra]:-1;
}
inline constexpr int Desplazar(int cifra,int dc,int df){
    if(cifra<0||cifra>=N)return 0;
    const int c=cifra/5+dc,f=cifra%5+df;
    return (c<0||c>2||f<0||f>4)?cifra:(5*c+f);
}
enum class Tono { Arterial,Injerto,Sensor };
struct Arista{
    int Fuente,Destino;
    double Canal;
    Tono Tinta;
    bool Auxiliar;
};
struct Mapa{
    Arista Pasos[20]{};
    int Total=0;
    unsigned Antes[N]{},Despues[N]{};
    bool Vinculado=false,Perdida=false;
    void Poner(int de,int a,Tono tono,double canal=.5,bool auxiliar=false){
        Pasos[Total++]={de,a,canal,tono,auxiliar};
        Despues[de]|=(1u<<a);
        Antes[a]|=(1u<<de);
    }
    explicit Mapa(bool latido,bool perdida):Vinculado(latido),Perdida(perdida){
        constexpr auto A=Tono::Arterial,B=Tono::Injerto,C=Tono::Sensor;
        Poner(0,5,A);Poner(0,6,A,.47);
        Poner(1,6,B);Poner(2,7,A);Poner(0,7,A,.26);Poner(2,6,A,.70);
        // Las dos vías comparten la unión. Mostrar sus términos secundarios
        // solo al señalar la ruta para no cubrir las tres flechas contiguas.
        Poner(1,5,B,.625,true);Poner(2,5,A,.13,true);
        Poner(5,10,B);Poner(6,10,B);
        if(!perdida)Poner(6,11,C);
        Poner(7,12,A);
        Poner(3,8,A);Poner(8,13,B);
        Poner(4,9,A);
        // En F5 se impone una resistencia y se calcula la presión media.
        // En F6 el ciclo entrega las dos presiones y el caudal pulmonar.
        // La resistencia efectiva se deduce de esos tres resultados.
        if(latido)Poner(14,9,A);
        else{Poner(8,14,B);Poner(9,14,A);}
        for(int k=0;k<N;++k)for(int i=0;i<N;++i){
            if(Despues[i]&(1u<<k))Despues[i]|=Despues[k];
            if(Antes[i]&(1u<<k))Antes[i]|=Antes[k];
        }
    }
    int Relacion(int elegido,int otro)const{
        if(elegido<0||elegido>=N||otro<0||otro>=N)return 0;
        if(elegido==otro)return 2;
        if(Antes[elegido]&(1u<<otro))return -1;
        if(Despues[elegido]&(1u<<otro))return 1;
        return 0;
    }
    int Ruta(int elegido,const Arista& paso)const{
        if(paso.Fuente==elegido||Relacion(elegido,paso.Fuente)==1)return 1;
        if(paso.Destino==elegido||Relacion(elegido,paso.Destino)==-1)return -1;
        return 0;
    }
};
inline const Mapa& Ver(bool latido,bool perdida){
    static const Mapa redes[]{Mapa(false,false),Mapa(false,true),Mapa(true,false),Mapa(true,true)};
    return redes[(latido?2:0)+(perdida?1:0)];
}
// Mismo sistema de coordenadas que las celdas. Las calles entre filas,
// las franjas de control y el puntero de una grabación no escogen una ruta.
inline int Celda(double px,double py,double x,double y,double ancho,double alto){
    if(px<x||py<y||px>x+ancho||py>y+alto||ancho<=91.||alto<=40.)return -1;
    const double w=(ancho-91.)/3.,h=alto/5.;
    for(int i=0;i<3;++i){
        const double u=x+i*(w+45.5);
        if(px<u||px>u+w)continue;
        for(int j=0;j<5;++j)if(py>=y+j*h&&py<=y+j*h+h-8.)return 5*i+j;
    }
    return -1;
}
}

