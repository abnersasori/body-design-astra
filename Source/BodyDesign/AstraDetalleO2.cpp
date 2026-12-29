#include "AstraDetalleO2.h"
#include "AstraCamaraDeEstudio.h"
#include "AstraTurbina.h"
#include "AstraGlobulo.h"
#if __has_include("AstraMatriz.h")
#include "AstraMatriz.h"
#define CON_MATRIZ_ASTRA 1
#else
#define CON_MATRIZ_ASTRA 0
#endif
#if __has_include("AstraContraccion.h")
#include "AstraContraccion.h"
#define CON_CONTRACCION_ASTRA 1
#else
#define CON_CONTRACCION_ASTRA 0
#endif

struct FAstraDetalleO2::FVista {
    virtual ~FVista()=default;
    virtual void Actualizar(FAstraAtlas& a,FAstraParalelo& d,int paso)=0;
    virtual bool Orden(const FString& o,double frac)=0;
    virtual void Pintar(FAstraPintor& p,double x,double y,double w,double h)=0;
    virtual bool Lista()const=0;
};
template<class T> struct TAstraVistaDeCelula final : FAstraDetalleO2::FVista {
    T Modulo;
    void Actualizar(FAstraAtlas& a,FAstraParalelo& d,int paso)override{
        Modulo.Actualizar(a,d.Texto(TEXT("fase")),d.Texto(TEXT("enlace")),paso,a.Vista->Relato->T,d.Fase,d.Giro,d.Eleva,d.Zoom);
    }
    bool Orden(const FString& o,double frac)override{return Modulo.Orden(o,frac);}
    void Pintar(FAstraPintor& p,double x,double y,double w,double h)override{Modulo.Pintar(p,x,y,w,h);}
    bool Lista()const override{return Modulo.Lista();}
};
bool FAstraDetalleO2::Actualizar(FAstraAtlas& a,FAstraParalelo& d){
    const int b=d.Valor(TEXT("pasoBio")),o=d.Valor(TEXT("pasoO2"));
    int g=-1;
    if((o>=31&&o<=50)||(b>=109&&b<=113))g=1;
    else if(b>=92&&b<=135)g=2;
    else if(b>=9&&b<92)g=3;
    else if((b>=1&&b<=8)||(b>=146&&b<=180))g=4;
    if(g<0){Actual.Reset();Grupo=-1;return false;}
    if(g!=Grupo){
        Actual.Reset();Grupo=g;
        if(g==1)Actual=MakeShared<TAstraVistaDeCelula<FAstraGlobulo>>();
        if(g==2)Actual=MakeShared<TAstraVistaDeCelula<FAstraTurbina>>();
#if CON_MATRIZ_ASTRA
        if(g==3)Actual=MakeShared<TAstraVistaDeCelula<FAstraMatriz>>();
#endif
#if CON_CONTRACCION_ASTRA
        if(g==4)Actual=MakeShared<TAstraVistaDeCelula<FAstraContraccion>>();
#endif
    }
    if(!Actual)return false;
    d.Region.Reset();d.VistaId.Reset();d.Puntos.Reset();
    d.Viaje.Reset();AstraEncuadre::Iniciar(a);
    if(a.Malla.IsValid())a.Malla->SetVisibility(false);
    Actual->Actualizar(a,d,b?b:o);d.XMax=a.Ancho*.565;
    return true;
}
void FAstraDetalleO2::Pintar(FAstraPintor& p,double x,double y,double w,double h){
    if(Actual)Actual->Pintar(p,x,y,w,h);
}
bool FAstraDetalleO2::Orden(FAstraAtlas& a,FAstraParalelo& d,const FString& o,double frac){
    if(!Actual||!(o.StartsWith(TEXT("ver.tur."))||o.StartsWith(TEXT("ver.mat."))||o.StartsWith(TEXT("ver.con."))||o.StartsWith(TEXT("ver.hb3."))))return false;
    d.Pausar(a,true);Actual->Orden(o,frac);return true;
}
bool FAstraDetalleO2::Lista()const{return Actual&&Actual->Lista();}

