#include "AstraPanelParalelo.h"

namespace AstraCifras {
using namespace AstraLienzoParalelo;
static void Camino(P& p,double x,double y,double a,double t,uint32 color,bool memoria){
    if(memoria){
        for(int i=0;i<5;i++)p.Linea2(x+a*i/6.,y,x+a*(i+.63)/6.,y,color,2.2);
        Enlace(p,x+a*.855,y,x+a,y,color,2.1);
    }else Enlace(p,x,y,x+a,y,color,2.1);
    double f=FMath::SmoothStep(0.,1.,FMath::Clamp(t,.0,1.));
    Punto(p,x+a*f,y,7.,Hoja2);
    Punto(p,x+a*f,y,5.,color);
}
static void CajaMedida(P& p,D& d,double x,double y,double a,double h,bool entrada){
    const bool dos=d.Texto(TEXT("conexion")).Len()>0;
    const uint32 color=entrada?Celeste:Menta;
    const bool lector=!p.A.Grabador;
    const bool sobre=lector&&Encima(p,x,y,a,h);
    const bool retardo=d.Valor(TEXT("desfase"))>0;
    const bool anterior=retardo&&entrada;
    const auto pin=entrada?TEXT("pinA"):TEXT("pin");
    const FString t=entrada?(dos?TEXT("ENTRADA"):TEXT("DÓNDE MIRAR")):(dos?TEXT("RESULTADO"):TEXT("CÓMO LEERLO"));
    const auto nombre=d.Texto(entrada?TEXT("variableA"):TEXT("variableB"));
    const auto valor=d.Texto(entrada?TEXT("lecturaA"):TEXT("lecturaB"));
    p.Caja(x,y,a,h,sobre?0x1B3B4B:Hoja2);
    p.Caja(x,y,a,3.,color);
    p.Txt(x+17.,y+17.,t,12.,color,true,.55*a);
    if(dos)p.Txt(x+.47*a,y+17.,anterior?TEXT("PASO PREVIO"):TEXT("PASO ACTUAL"),11.7,anterior?Ambar:Texto2,true,.53*a-17.,2);
    p.Parrafo(x+17.,y+48.,a-34.,nombre,17.1,Blanco,2,false,true);
    p.Parrafo(x+17.,y+116.,a-34.,valor,14.25,Texto2,4);
    const auto unidad=d.Texto(entrada?TEXT("ua"):TEXT("ub"));
    p.Caja(x+17.,y+h-45.,a-34.,1.,Trazo);
    p.Txt(x+17.,y+h-34.,unidad,12.3,color,true,a*.59);
    p.Txt(x+a*.615,y+h-34.,d.Texto(pin),11.5,Suave,false,a*.385-17.,2);
    if(lector)p.Hit(x,y,a,h,entrada?TEXT("ver.par.entrada"):TEXT("ver.par.resultado"));
}
}
void FAstraParalelo::PintarCircuito(FAstraPintor& p,double x,double y,double an,double al){
    using namespace AstraLienzoParalelo;
    using namespace AstraCifras;
    const auto enlace=Texto(TEXT("conexion"));
    const bool memoria=Valor(TEXT("desfase"))>0;
    const uint32 tono=memoria?Ambar:Menta;
    const bool dos=!enlace.IsEmpty();
    const bool conDatos=dos&&!Texto(TEXT("a")).IsEmpty();
    Titulo(p,x,y,an,dos?enlace+TEXT("   /   ")+Texto(TEXT("ensayo")):Texto(TEXT("seccion")),
        dos?(memoria?TEXT("VALOR ANTERIOR    /    10 ms"):TEXT("MISMO PASO")):TEXT("GUÍA DE LECTURA"),tono);
    const double filas=al-61.,medio=.102*an,ancho=(an-medio)*.5,bajo=y+57.,alto=FMath::Max(231.,filas*.486);
    const double x1=x+an-ancho;
    CajaMedida(p,*this,x,bajo,ancho,alto,true);
    CajaMedida(p,*this,x1,bajo,ancho,alto,false);
    Camino(p,x+ancho+12.,bajo+.49*alto,medio-24.,(Fase-.06)*2.7,tono,memoria);
    if(memoria)p.Txt(x+ancho+2.,bajo+.49*alto+19.,TEXT("10 ms"),12.,Ambar,true,medio-4.,1);
    const double z=bajo+alto+14.;
    if(conDatos){
        const FString et[]={TEXT("Referencia"),Texto(TEXT("etiqueta"))};
        const FString origen[]={Texto(TEXT("a")),Texto(TEXT("b"))};
        const FString resultado[]={Texto(TEXT("c")),Texto(TEXT("d"))};
        const double fc=x+an*.27,tc=x+an*.68,anCelda=an*.265;
        p.Txt(x+4.,z,TEXT("DOS ESCENARIOS"),11.3,Texto2,true,.23*an);
        p.Txt(fc,z,Texto(TEXT("instanteA"))+TEXT("     ·     ")+Texto(TEXT("ua")),11.8,Celeste,true,anCelda,1);
        p.Txt(tc,z,Texto(TEXT("instanteB"))+TEXT("     ·     ")+Texto(TEXT("ub")),11.8,Menta,true,anCelda,1);
        for(int i=0;i<2;i++){
            const double yy=z+28.+41.*i;
            p.Caja(x,yy,an,39.,i?0x19323F:Hoja2);
            p.Caja(x,yy,3.,39.,i?Ambar:Celeste);
            p.Txt(x+15.,yy+8.,et[i],13.2,i?Ambar:Texto2,true,.25*an-17.);
            p.Txt(fc,yy+5.,origen[i],17.3,Blanco,true,anCelda-1.,1);
            p.Txt(tc,yy+5.,resultado[i],17.3,Blanco,true,anCelda-1.,1);
            Camino(p,x+.548*an,yy+19.,an*.105,(Fase-(i?.60:.34))*4.,tono,memoria);
        }
        const double ny=z+122.;
        p.Txt(x+6.,ny,TEXT("AL INTERPRETAR"),11.6,Ambar,true,.202*an);
        p.Parrafo(x+.212*an,ny,an*.788,Texto(TEXT("nota")),13.25,Texto2,3);
    }else{
        Sello(p,x+3.,z+9.,an-5.,dos?TEXT("RELACIÓN EN EL MODELO"):TEXT("PARA SEGUIR EL RECORRIDO"),tono);
        p.Parrafo(x+17.,z+50.,an-34.,Texto(TEXT("regla")),16.,Blanco,3);
        p.Parrafo(x+17.,z+140.,an-34.,Texto(TEXT("nota")),13.3,Texto2,3);
    }
}

