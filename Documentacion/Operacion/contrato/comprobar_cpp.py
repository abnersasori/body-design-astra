"""Contraste optativo con los cálculos y controles C++ locales, sin ejecutar Unreal.

Se leen los cuerpos de las funciones de esta edición. Las clases de apoyo sólo
sustituyen tipos, operaciones matemáticas y llamadas a la ventana. Se incluyen
los encabezados de cálculo y lectura reales sin modificarlos. Los ejecutables y los
temporales del compilador quedan dentro de esta carpeta durante la prueba.
"""
from __future__ import annotations

import json
import math
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True
import generar as g
import calculo_docente as modelo
import practica_docente as guia
import vinculo_docente as vinculo

APOYO = r"""
#include "AstraClaseVinculo.h"
#include "AstraRelacionesRed.h"
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>
#define TEXT(x) x
using int32=int;
using FKey=int;
namespace EKeys {enum : int {Escape,Enter,Left,Right,Up,Down};}
struct FVector2D { double X,Y; constexpr FVector2D(double x=0.,double y=0.):X(x),Y(y){} };
using TCHAR=char;
struct FString:std::string{
    using std::string::string;
    FString()=default;
    FString(const std::string& s):std::string(s){}
    bool IsNumeric()const{return !empty()&&find_first_not_of("0123456789")==npos;}
    using std::string::operator=;
    bool StartsWith(const char* s)const{return rfind(s,0)==0;}
    FString Mid(int i)const{return FString(substr(i).c_str());}
    const char* operator*()const{return c_str();}
    bool IsEmpty()const{return empty();}
    void Reset(){clear();}
};
inline FString operator+(const FString& a,const FString& b){return std::string(a)+std::string(b);}
inline FString operator+(const FString& a,const char* b){return std::string(a)+b;}
inline FString operator+(const char* a,const FString& b){return a+std::string(b);}
namespace TintaPuente{
    inline FString Num(double x,int n=1){char q[128];std::snprintf(q,sizeof(q),"%.*f",n,x);return q;}
}
#include "AstraExplicarCifra.inl"
struct FCString{ static int Atoi(const char* s){return std::atoi(s);} };
struct FPlatformApplicationMisc{ static void ClipboardCopy(const char*){} };
namespace OrganosConectados{ static const char* Citas[6]{}; }
template<class T> struct TArray:std::vector<T>{
    using std::vector<T>::vector;
    int Num()const{return int(this->size());}
    const T* GetData()const{return this->data();}
    bool IsEmpty()const{return this->empty();}
    void SetNumZeroed(int n){this->assign(n,T{});}
};
struct FVector{
    double X=0., Y=0., Z=0.;
    FVector()=default;
    explicit FVector(double v):X(v),Y(v),Z(v){}
    FVector(double x,double y,double z):X(x),Y(y),Z(z){}
    FVector operator+(FVector v)const{return {X+v.X,Y+v.Y,Z+v.Z};}
    FVector operator-(FVector v)const{return {X-v.X,Y-v.Y,Z-v.Z};}
    FVector operator*(double v)const{return {X*v,Y*v,Z*v};}
    FVector& operator+=(FVector v){*this=*this+v;return *this;}
    static const FVector ZeroVector;
};
const FVector FVector::ZeroVector{};
FVector operator*(double k,FVector v){return v*k;}
namespace FMath{
    template<class T> T Clamp(T v,T a,T b){return std::clamp(v,a,b);}
    template<class T> T Lerp(T a,T b,double f){return a+(b-a)*f;}
    template<class T> T Min(T a,T b){return std::min(a,b);}
    template<class T> T Max(T a,T b){return std::max(a,b);}
    int CeilToInt32(double x){return int(std::ceil(x));}
    int FloorToInt32(double x){return int(std::floor(x));}
    double FloorToDouble(double x){return std::floor(x);}
    double Fmod(double x,double y){return std::fmod(x,y);}
    double Abs(double x){return std::abs(x);}
    double SmoothStep(double a,double b,double v){
        double f=Clamp((v-a)/(b-a),0.,1.);return f*f*(3.-2.*f);
    }
}
struct FAstraTexto{ TArray<double> Inicio;double Duracion=0.; };
struct FAstraOperacion;
struct A{
    struct Capitulos{ bool Contains(const FString& id)const{return id=="by_vinculo";} } Indice;
    double Tiempo=0., Zoom=1., Giro=0., Elevacion=0.;
    std::vector<int> UltimaCapa;
    bool Pausa=false;
    FAstraTexto c;
    FAstraOperacion* Operacion=nullptr;
    FAstraTexto& Cap(){return c;}
    void MoverTiempo(double t){Tiempo=t;}
    void CambiarPausa(){Pausa=!Pausa;}
    void PararVoz(){}
};
struct FAstraOperacion{
    using Variables=AstraEnlaceFisiologico::Mandos;
    using Banco=AstraEnlaceFisiologico::Lectura;
    using Medida=AstraCircuitoPuente::Serie;
    using P=int;
    int Frase=0, Enlace=-1, Pieza=-1, Parte=-1;
    struct Paso{FString Modelo,Id;} etapa;
    const Paso& N()const{return etapa;}
    int Caso=0, Regreso=0;
    double MomentoVuelta=-1., EstadoOrgano=0., U=0.;
    FString Panel;
    bool Manual=false, Oculto=false;
    AstraCircuitoPuente::Entrada Ajuste;
    int Guardar(A&)const{return 0;}
    bool Portada()const{return false;}
    bool Es(const FString& k)const{return etapa.Id==k;}
    bool Grafica()const;
    void IniciarRed(A& a);
    double Reloj=0., Pulso=0., Foco=0., Acercar=1., TiempoVuelta=0.;
    bool FaltaRegistro=false, EnRetorno=false;
    FString NombreParte;
    FVector Posicion, Viaje, AntesDeVolver;
    void Seleccionar(A& a,int32 indice);
    void Recalcular(const Variables& valor);
    void Asignar(const FString& accion,double f);
    void SalirRed(A&){}
    FString Destino; int DestinoFrase=-1;
    void Derivar(A&,const FString& dest,int i){Destino=dest;DestinoFrase=i;}
    double Encuadre(A& a)const;
    @ESTADO@
};
using OP=FAstraOperacion;
@FUNCIONES@
double OP::Encuadre(A& a)const{
    if(CorteRed&&Enlace==2&&Vivo.U.Acoplar)return .5;
    if(Enlace==0||Enlace==5){
        @VISTA@
        return u;
    }
    if(Enlace==1)return Vivo.U.Tono;
    return .92;
}
"""

PROGRAMA = r"""
void control_cifras(){
    namespace AR=AstraRelacionesRed;
    OP o;A a;a.Operacion=&o;o.Seleccionar(a,0);o.Recalcular({});
    auto orden=[&](const FString& id){OP::OrdenRed(a,id,0.);};
    const int planos[] = {@PLANOS_CIFRAS@};
    const int direcciones[][4]={@TECLAS_CIFRAS@};
    const FKey tecla[]={EKeys::Left,EKeys::Right,EKeys::Up,EKeys::Down};
    const unsigned antes[][15]={@ANTES_CIFRAS@},despues[][15]={@DESPUES_CIFRAS@};
    const char* textos[][3]={@TEXTOS_CIFRAS@};
    const int cuentas[]={@TOTAL_CIFRAS@};
    assert(AR::Celda(126.,23.,0.,0.,391.,250.)==-1);
    assert(AR::Celda(12.,44.,0.,0.,391.,250.)==-1);
    assert(AR::Celda(12.,23.,0.,0.,80.,250.)==-1);
    for(int k=0;k<4;k++){
        if(k==2)orden("op.red.modo");
        const bool acoplar=k>1,falta=k%2!=0;
        assert(bool(o.Vivo.U.Acoplar)==acoplar);
        const auto& red=AR::Ver(acoplar,falta);
        assert(red.Total==cuentas[k]);
        for(int i=0;i<15;i++){
            assert(AR::Plano(i)==planos[i]);
            assert(AR::Celda(50.+145.5*(i/5),21.+50.*(i%5),0.,0.,391.,250.)==i);
            assert(red.Antes[i]==antes[k][i]&&red.Despues[i]==despues[k][i]);
            for(int j=0;j<15;j++){
                const int esperado=i==j?2:(antes[k][i]&(1u<<j))?-1:(despues[k][i]&(1u<<j))?1:0;
                assert(red.Relacion(i,j)==esperado);
            }
            const auto detalle=LecturaDeCifra::Explicar(i,o.Vivo,falta);
            assert(detalle.Variable==textos[k*15+i][0]&&detalle.Significado==textos[k*15+i][1]);
            assert(detalle.Alcance==textos[k*15+i][2]&&!detalle.Cuenta.IsEmpty());
            if(i==4||i==9||i==14)assert((detalle.Cuenta.find(" ÷ ")!=std::string::npos)==acoplar);
            if(i==11&&falta)assert(detalle.Cuenta=="Lectura desconocida");
            const auto anterior=o.Vivo.Ciclo.Media;
            const FString accion="op.red.cifra."+std::to_string(i);
            orden(accion);assert(o.CifraFija==i&&o.Enlace==planos[i]);
            orden(accion);assert(o.CifraFija==-1);
            o.CifraBajoCursor=i;
            assert(o.TeclaCifra(a,EKeys::Enter)&&o.CifraFija==i);
            assert(o.TeclaCifra(a,EKeys::Enter)&&o.CifraFija==-1);
            for(int j=0;j<4;j++){
                assert(o.TeclaCifra(a,tecla[j])&&o.CifraFija==direcciones[i][j]);
                assert(o.TeclaCifra(a,EKeys::Escape)&&o.CifraFija==-1);
            }
            assert(anterior==o.Vivo.Ciclo.Media);
        }
    }
    o.CifraBajoCursor=-1;
    assert(o.TeclaCifra(a,EKeys::Right)&&o.CifraFija==0);
    orden("op.red.cifra.9");orden("op.red.modo");assert(o.CifraFija==9&&!o.Vivo.U.Acoplar);
    orden("op.red.modo");assert(o.CifraFija==9&&o.Vivo.U.Acoplar);
    orden("op.red.corte");assert(o.CifraFija==-1&&o.CorteRed&&o.Enlace==2);
    orden("op.red.cifra.3");assert(o.CifraFija==3&&o.CorteRed);
    orden("op.red.cifra.8");assert(o.CifraFija==8&&o.CorteRed);
    orden("op.red.soltar");assert(o.CifraFija==-1&&o.CorteRed);
    orden("op.red.cifra.9");orden("op.red.ver.0");assert(o.CifraFija==-1);
}
void control_manual(){
    OP o;
    A a;a.Operacion=&o;
    o.Seleccionar(a,5);
    o.Reloj=2.9;o.Viaje={2.,3.,4.};o.RedPausa=true;
    auto orden=[&](const char* id,double f=0.){OP::OrdenRed(a,id,f);};
    o.Recalcular({});
    orden("op.var.nativa",.7);orden("op.red.senal");orden("op.red.guardar");
    orden("op.var.radio",.2);
    orden("op.red.modo");
    assert(o.Vivo.U.Acoplar&&o.Vivo.U.Nativa==.15&&o.Vivo.U.Tono==0.);
    assert(!o.FaltaRegistro&&o.RedPausa&&o.Enlace==5&&o.Viaje.Z==4.&&o.Reloj==2.9);
    assert(o.RelojRed==2.9&&o.AntesDeVolver.X==2.);
    orden("op.var.perdida",.5);orden("op.var.carga",1.);
    assert(o.Vivo.U.Perdida==.29&&o.Vivo.U.Carga==1.18);
    orden("op.red.guardar");orden("op.red.base");
    assert(o.Vivo.U.Acoplar&&o.Vivo.U.Perdida==0.&&o.Comparacion.U.Perdida==.29);
    orden("op.red.modo");
    assert(!o.Vivo.U.Acoplar&&o.Vivo.U.Nativa==.7&&o.Vivo.U.Tono==.8&&o.FaltaRegistro);
    orden("op.red.senal");o.Reloj=4.;o.Viaje={4.,5.,6.};
    orden("op.red.volver");o.AvanzarRed(.73);
    assert(!o.FaltaRegistro&&std::abs(o.Reloj-3.45)<1.e-10&&o.Viaje.X==3.);
    assert(std::abs(o.Vivo.U.Tono-.4)<1.e-10);
    o.AvanzarRed(.73);
    assert(o.RedGuardada&&o.FaltaRegistro&&o.Vivo.U.Tono==0.&&o.Reloj==2.9&&o.Viaje.X==2.);
    o.Reloj=6.;o.Viaje={4.,5.,6.};
    orden("op.red.volver");o.AvanzarRed(0.);
    assert(std::abs(o.Reloj-4.4)<1.e-10&&std::abs(std::remainder(o.Viaje.X-4.,.336/1.35))<1.e-10);
    assert(std::abs(std::remainder(o.Viaje.Y-5.,.336/1.12))<1.e-10);
    assert(std::abs(std::remainder(o.Viaje.Z-6.,.336/1.35))<1.e-10);
    o.AvanzarRed(.73);assert(std::abs(o.Reloj-3.65)<1.e-10);
    o.AvanzarRed(.73);assert(o.RedGuardada&&o.Reloj==2.9&&o.Viaje.X==2.);
    orden("op.red.modo");
    assert(o.Vivo.U.Acoplar&&o.Vivo.U.Perdida==0.&&o.Comparacion.U.Perdida==.29);
    orden("op.red.volver");orden("op.red.modo");orden("op.red.modo");
    assert(o.Vivo.U.Acoplar&&o.Vivo.U.Perdida==.29&&o.RedGuardada);
    orden("op.red.demo");assert(o.Destino=="bypass vinculo"&&o.DestinoFrase==0);
    const auto media=o.Vivo.Ciclo.Media, reloj=o.Reloj, fase=o.Viaje.X;
    orden("op.red.corte");
    assert(o.CorteRed&&o.Enlace==2&&o.Encuadre(a)==.5);
    assert(media==o.Vivo.Ciclo.Media&&reloj==o.Reloj&&fase==o.Viaje.X);
    orden("op.red.corte");assert(!o.CorteRed&&o.Enlace==2&&o.Encuadre(a)==.92);
    orden("op.red.corte");orden("op.red.modo");assert(!o.CorteRed&&!o.Vivo.U.Acoplar);
    orden("op.red.corte");assert(!o.CorteRed);
    orden("op.red.demo");assert(o.Destino=="bypass laboratorio"&&o.DestinoFrase==0);
    orden("op.red.modo");assert(o.CorteRed&&o.Enlace==2&&o.Vivo.U.Acoplar);
    orden("op.red.ver.2");assert(o.Enlace==2&&!o.CorteRed);
    orden("op.red.corte");orden("op.red.modo");orden("op.red.ver.5");orden("op.red.modo");
    assert(!o.CorteRed&&o.Enlace==5&&o.Vivo.U.Acoplar);
}
int main(){
    control_cifras();
    control_manual();
    OP o;
    A a;a.Operacion=&o;
    a.c.Inicio={@INICIO@};a.c.Duracion=@DURACION@;
    o.Recalcular({});
    o.Comparacion=o.Alterado=o.Vivo;
    OP l;
    A b;b.Operacion=&l;b.c.Inicio={@INICIO_V@};b.c.Duracion=@DURACION_V@;
    OP::Variables base;base.Acoplar=true;
    l.ClaseLatido=true;l.FocosLatido={@FOCOS@};
    l.Recalcular(base);l.Comparacion=l.Alterado=l.Vivo;l.SenalAntes=false;
    double t=0.;
    char modo=0;
    while(std::scanf(" %c %lf",&modo,&t)==2){
        if(modo=='E'){
            OP etapa;
            A inicio;inicio.Operacion=&etapa;
            char id[60],modelo[60],panel[60];
            int manual=0;
            assert(std::scanf("%59s%59s%59s%d",id,modelo,panel,&manual)==4);
            etapa.etapa.Id=id;etapa.etapa.Modelo=modelo;
            etapa.Caso=CasoDe(panel);
            etapa.U=t;etapa.EstadoOrgano=t;
            etapa.Manual=manual;etapa.Oculto=true;etapa.FaltaRegistro=false;
            etapa.Ajuste={73.,.62,.39};etapa.Reloj=8.2;etapa.Viaje={2.,3.,4.};
            etapa.IniciarRed(inicio);
            const auto& v=etapa.Vivo.U;
            assert(!v.Acoplar&&etapa.SenalAntes==etapa.FaltaRegistro);
            assert(etapa.RelojRed==8.2&&etapa.AntesDeVolver.Z==4.&&inicio.Pausa);
            assert(etapa.Comparacion.Ciclo.Media==etapa.Vivo.Ciclo.Media);
            for(double x:{double(etapa.Enlace),double(etapa.FaltaRegistro),v.Aorta,v.Diferencia,v.Nativa,
                          v.Directa,v.Tono,v.Sistole,v.Auricula,v.Venosa})std::printf("%.17g ",x);
            std::printf("\n");
        }else if(modo=='L'){
            l.Demostracion=true;l.PruebaManual=false;l.RedPausa=false;
            b.Pausa=false;b.Tiempo=t;
            l.Practica(b);
            const double u=l.Encuadre(b);
            const bool retorno=l.EnRetorno;
            const auto& v=l.Vivo;
            const auto& ref=l.RedGuardada?l.Alterado:l.Comparacion;
            int mascara=0;
            for(int i=0;i<15;i++)if(l.EnfasisLatido(i/5,i%5))mascara|=1<<i;
            const auto viaje=l.Viaje;
            const double reloj=l.Reloj;
            const bool corte=l.CorteRed;
            OP::OrdenRed(b,"op.red.modo",0.);assert(v.U.Acoplar);
            OP::OrdenRed(b,"op.red.tomar",0.);
            assert(!l.Demostracion&&l.PruebaManual&&l.RedPausa&&b.Pausa&&!l.EnRetorno);
            assert(l.ClaseLatido&&!l.MantenerEncuadre&&corte==l.CorteRed);
            assert(l.RelojRed==0.&&l.AntesDeVolver.X==0.&&reloj==l.Reloj);
            assert(l.Viaje.X==viaje.X&&l.Viaje.Y==viaje.Y&&l.Viaje.Z==viaje.Z);
            assert(!l.FaltaRegistro&&v.U.Acoplar&&l.Comparacion.U.Acoplar);
            const auto m=v.Ciclo.En(l.Reloj);
            const auto pulso=AstraOrganosEnRed::Pulso(l.ResultadoCiclo,l.Reloj);
            for(double x:{double(l.Frase),double(l.Enlace),double(l.CorteRed),u,l.Encuadre(b),l.Reloj,l.Pulso,
                          l.Viaje.X,l.Viaje.Y,l.Viaje.Z,double(retorno),double(l.RedGuardada),double(mascara),
                          v.U.Perdida,v.U.Carga,v.U.Tono,v.U.Diferencia,v.U.Nativa,v.U.Directa,
                          v.U.Aorta,v.U.Venosa,v.U.Sistole,v.U.Auricula,v.Pulmonar,v.ResistenciaPulmonar,
                          v.Gasto,v.Aporte,v.Gradiente,v.Eyeccion,v.FlujoPulmonar,v.Radio,v.ConductanciaLocal,
                          v.Rama.Puente,v.Rama.Presion,v.Ciclo.Media,v.Ciclo.MediaNativa,v.Ciclo.MediaLecho,
                          v.Ciclo.IndicePI,v.Ciclo.Diastolica,v.Ciclo.Retrogrado,
                          m.QPuente,m.QNativa,m.QLecho,m.QSalida,m.Distal,m.Reservorio,pulso,
                          ref.Ciclo.Media,ref.U.Perdida,ref.U.Carga,ref.U.Tono,
                          l.ResultadoCiclo.VTD,l.ResultadoCiclo.VTS,AstraOrganosEnRed::Volumen(l.ResultadoCiclo,l.Reloj),
                          std::round(AstraOrganosEnRed::Volumen(l.ResultadoCiclo,l.Reloj))})std::printf("%.17g ",x);
            std::printf("\n");
            OP::OrdenRed(b,"op.red.demo",0.);
            assert(l.Destino=="bypass vinculo"&&l.DestinoFrase==l.Frase);
        }else if(modo=='P'){
            o.Demostracion=true;o.PruebaManual=false;o.MantenerEncuadre=false;
            a.Tiempo=t;
            o.Practica(a);
            double u=o.Encuadre(a);
            bool retorno=o.EnRetorno;
            OP::OrdenRed(a,"op.red.modo",0.);
            assert(!o.Vivo.U.Acoplar);
            OP::OrdenRed(a,"op.red.tomar",0.);
            assert(!o.Demostracion&&o.PruebaManual&&o.RedPausa&&a.Pausa&&!o.EnRetorno);
            assert(o.RelojRed==0.&&o.AntesDeVolver.X==0.&&o.MantenerEncuadre==(o.Frase==0));
            const auto& v=o.Vivo;
            const auto m=v.Ciclo.En(o.Reloj);
            for(double x:{double(o.Frase),double(o.Enlace),u,o.Encuadre(a),o.Reloj,o.Pulso,
                          o.Viaje.X,o.Viaje.Y,o.Viaje.Z,double(o.FaltaRegistro),double(retorno),double(o.RedGuardada),
                          v.U.Tono,v.U.Nativa,v.U.Sistole,v.U.Auricula,v.U.Venosa,
                          v.Ciclo.Media,v.Ciclo.MediaNativa,v.Ciclo.MediaLecho,v.Gasto,v.Aporte,v.Pulmonar,
                          v.Gradiente,m.QPuente,m.QNativa,m.QLecho,m.QSalida,m.Distal,m.Reservorio})
                std::printf("%.17g ",x);
            std::printf("\n");
            OP::OrdenRed(a,"op.red.ver.0",0.);
            assert(!o.MantenerEncuadre);
        }else{
            OP::Variables v;
            v.Acoplar=modo=='V';
            assert(std::scanf("%lf%lf%lf%lf%lf%lf%lf%lf%lf%lf",&v.Perdida,&v.Carga,&v.Tono,&v.Diferencia,
                              &v.Nativa,&v.Directa,&v.Aorta,&v.Venosa,&v.Sistole,&v.Auricula)==10);
            o.Recalcular(v);
            const auto& z=o.Vivo;
            const auto& c=z.Ciclo;
            const auto m=c.En(t);
            auto pulso=v.Acoplar?AstraOrganosEnRed::Pulso(o.ResultadoCiclo,t):
                AstraCircuitoPuente::Contraccion(t)*std::clamp(z.U.Sistole/70.,0.,1.);
            for(double x:{z.U.Aorta,z.U.Venosa,z.U.Sistole,z.U.Auricula,z.Pulmonar,z.ResistenciaPulmonar,
                          z.Gasto,z.Aporte,z.Gradiente,z.Eyeccion,z.FlujoPulmonar,z.Radio,z.ConductanciaLocal,
                          z.Rama.Puente,z.Rama.Presion,c.Media,c.MediaNativa,c.MediaLecho,c.IndicePI,c.Diastolica,
                          c.Retrogrado,double(c.PIValido),double(c.DiastolicaValida),double(c.RetrogradoValido),
                          z.ErrorBalance,z.Deriva,z.BalanceCiclo,m.QPuente,m.QNativa,m.QLecho,m.QSalida,
                          m.Distal,m.Reservorio,pulso,v.Acoplar?o.ResultadoCiclo.VTD:0.,
                          v.Acoplar?o.ResultadoCiclo.VTS:0.,v.Acoplar?AstraOrganosEnRed::Volumen(o.ResultadoCiclo,t):0.})
                std::printf("%.17g ",x);
            std::printf("\n");
        }
    }
}
"""


def verificar_lectura(programa_c, red):
    """Convierte las rutas de las quince celdas publicadas en máscaras de comprobación."""
    fichas = red["cifras"]
    claves = [x["id"] for x in fichas]
    totales, antes, despues, textos = [], [], [], []

    def fila(valores):
        return "{" + ",".join(str(x) for x in valores) + "}"

    for mapa in red["redes"]:
        modo, senal = mapa["modo"], mapa["falta_registro"]
        totales.append(len(mapa["flechas"]))
        entradas, salidas = [], []
        for ficha in fichas:
            for fuente, destino, lista in (("a", "de", entradas), ("de", "a", salidas)):
                actuales = {ficha["id"]}
                while True:
                    nuevos = {x[destino] for x in mapa["flechas"] if x[fuente] in actuales}
                    if nuevos <= actuales:
                        break
                    actuales.update(nuevos)
                lista.append(sum(1 << claves.index(x) for x in actuales if x != ficha["id"]))
            perfil = next(x for x in ficha["opciones"] if x["modo"] == modo and
                          x["falta_registro"] == (senal and ficha["indice"] in (6, 11)))
            textos.append(fila(json.dumps(perfil[k], ensure_ascii=False) for k in
                               ("variable", "significado", "alcance")))
        antes.append(fila(entradas))
        despues.append(fila(salidas))
    valores = {
        "PLANOS": [f["plano"] for f in fichas],
        "TECLAS": [fila(f["mover"][k] for k in ("izquierda", "derecha", "arriba", "abajo")) for f in fichas],
        "ANTES": antes, "DESPUES": despues, "TOTAL": totales, "TEXTOS": textos,
    }
    for clave, vector in valores.items():
        programa_c = programa_c.replace("@"+clave+"_CIFRAS@", ",\n".join(map(str, vector)))
    return programa_c


def programa(t, tiempos_vinculo):
    """Extrae el código sin copiar sus fórmulas en el programa auxiliar."""
    def leer(nombre):
        return (g.MOTOR / ("AstraOperacion" + nombre)).read_text("utf-8-sig")

    def extraer(texto, inicio, fin):
        i = texto.index(inicio)
        return texto[i:texto.index(fin, i)]

    cab, p, e, v, op = (leer(x) for x in (".h", "Practica.cpp", "Enlace.cpp", "Vista.cpp", ".cpp"))
    estado = extraer(cab, "double VueltaRed=", "void Red(P&")
    if "struct RegresoExperimento" in estado:
        # F7 mantiene su verificador de presión aparte. Este ensayo cubre solo
        # F5 y F6 y detecta cualquier desvío inesperado hacia la otra aula.
        sala = extraer(estado, "struct RegresoExperimento", "void AlternarModo();")
        estado = estado.replace(sala, """bool ClaseAbdomen=false;
    void VisitarAbdomen(A&){std::abort();}
    bool MandoAbdomen(A&,const FString&,double){std::abort();}
    """, 1)
    cuerpos = "\n".join((
        extraer(op, "static int CasoDe(", "\n}").rstrip() + "\n}",
        next(x for x in op.splitlines() if "bool OP::Grafica()const" in x),
        extraer(p, "namespace AstraExperimento", "void OP::MostrarPractica"),
        extraer(e, "void OP::Recalcular", "void OP::SalirRed"),
        extraer(e, "void OP::Asignar", "void OP::EsquemaRed"),
        e[e.index("void OP::AlternarModo"):],
    ))
    vista = extraer(v, "const bool sensor=Enlace==5", "AstraInjerto::Caudal")
    return ((APOYO + PROGRAMA).replace("@ESTADO@", estado).replace("@FUNCIONES@", cuerpos)
            .replace("@VISTA@", vista).replace("@INICIO@", ",".join(map(repr, t[:-1])))
            .replace("@DURACION@", repr(t[-1]))
            .replace("@INICIO_V@", ",".join(map(repr, tiempos_vinculo[:-1])))
            .replace("@DURACION_V@", repr(tiempos_vinculo[-1]))
            .replace("@FOCOS@", ",".join(map(str, vinculo.FOCOS))))


def pruebas_guia(doc, t):
    """Inicios, centros, extremos izquierdos, focos, señal y comparaciones."""
    instantes = {0., 2.63, 3.25, 3.82999, 3.83, 4.15, 4.99, t[-1]}
    for a, b in zip(t, t[1:]):
        instantes.update((a, .5 * (a + b), b - 1.e-6))
    cambio = doc["sensor"]["sin_senal_despues_s"]
    instantes.update((cambio - 1.e-6, cambio + 1.e-6))
    for fila in doc["pasos"]:
        for c in fila["cambios"]:
            a, b = c["inicio_s"], c["fin_s"]
            instantes.update((a, a + (b - a) * .23, .5 * (a + b), b))
            if fila["retorno"]:
                for u in (.001, .999):
                    s = a + (b - a) * guia.inversa(u)
                    instantes.update((s - 1.e-6, s + 1.e-6))
    for s in sorted(instantes):
        q = guia.resolver_instante(t, s)
        v = q["estado"]["mandos"]
        r = q["estado"]["salidas"]
        valores = [q["indice"], q["foco"], q["u_guia"], q["u_manual"], q["reloj_s"], q["fase_s"],
                   *q["viaje"], q["sensor_mL_min"] is None, q["en_retorno"], q["comparando_con_ensayo"],
                   *(v[k] for k in ("tono", "gn", "vs", "pai", "pvc")),
                   *(r[k] for k in ("media_puente", "media_nativa", "media_region", "gc", "do2", "papm", "gradiente")),
                   *q["muestras"].values()]
        yield f"P {s!r}", valores


def pruebas_vinculo(doc, t):
    """Se contrasta la clase real después de pausar en cada instantánea y al hacer saltos."""
    instantes = {t[-1]}
    for a, b in zip(t, t[1:]):
        instantes.update((a, .5 * (a + b), math.nextafter(b, -math.inf)))
    for fila in doc["pasos"]:
        if fila["cambios"]:
            _, a, centro, b, _ = (p["tiempo_s"] for p in fila["puntos"])
            instantes.update((a - 1.e-6, a, centro, b, b + 1.e-6))
            if fila["retorno"]:
                instantes.update((a + .23*(b-a), b - .07*(b-a)))
    # Se salta directamente de un estado restaurado al otro, sin pasar por las rampas.
    for s in sorted(instantes) + [t[36] - .01, t[31] - .01, t[36] - .01, 0.]:
        p = vinculo.resolver_instante(t, s)
        v = p["estado"]["mandos"]
        r = p["estado"]["salidas"]
        antes = p["referencia"]
        mascara = sum(1 << j for j, c in enumerate(vinculo.CELDAS) if c["id"] in vinculo.enfasis(p["indice"]))
        yield f"L {s!r}", [
            p["indice"], p["foco"], p["corte"], p["u_guia"], p["u_manual"], p["reloj_s"], p["fase_s"],
            *p["viaje"], p["en_retorno"], p["comparando_con_ensayo"], mascara,
            *(v[k] for k in ("perdida", "carga", "tono", "delta", "gn", "gp")),
            *(r[k] for k in ("pam", "pvc", "vs", "pai", "papm", "rvp", "gc", "do2", "gradiente",
                             "fe", "flujo_pulmonar", "radio_rel", "g_local", "gp_efectiva", "po",
                             "media_puente", "media_nativa", "media_region", "pi", "diastolica", "retrogrado")),
            *p["muestras"].values(), p["pulso_visual"], antes["salidas"]["media_puente"],
            *(antes["mandos"][k] for k in ("perdida", "carga", "tono")),
            r["vtd"], r["vts"], p["volumen_vi_mL"], p["rotulo_vi_mL"]
        ]


def pruebas_ciclo():
    """Cada muestra de fase y una entre muestras por cada ensayo independiente."""
    ensayos = [(False, v) for v in ({}, {"tono": .5/.705}, {"gn": 1.}, {"vs": 50., "pai": 14.},
                                    {"pvc": 16.}, {"delta": -33.}, {"gp": 0., "gn": 0.})]
    ensayos += [(True, v) for _, v in modelo.EJEMPLOS]
    ensayos += [(True, v) for v in ({"perdida": .58, "carga": 1.18}, {"perdida": .58, "carga": 1.09},
                                   {"perdida": .29, "carga": 1.09}, {"tono": .5/.705}, {"tono": .25/.705})]
    ensayos += [(True, {"perdida": .29, "carga": 1.18, "gp": .28, "gn": .68, "tono": .61, "delta": -43.})]
    for vinculo, mandos in ensayos:
        v, r, onda = modelo.resolver(mandos, vinculo)
        params = {**modelo.F5, **modelo.F6, **mandos}
        ids = ("perdida", "carga", "tono", "delta", "gn", "gp", "pam", "pvc", "vs", "pai")
        origen = " ".join(repr(params[k]) for k in ids)
        d = {**v, **r}
        lecturas = ("pam", "pvc", "vs", "pai", "papm", "rvp", "gc", "do2", "gradiente", "fe", "flujo_pulmonar",
                    "radio_rel", "g_local", "gp_efectiva", "po", "media_puente", "media_nativa", "media_region")
        indices = ("pi", "diastolica", "retrogrado")
        bloque = [d.get(k, 1.5 if k == "rvp" else 0.) for k in lecturas]
        bloque += [r[k] or 0. for k in indices] + [r[k] is not None for k in indices]
        bloque += [r[k] if k in r else 0. for k in ("error_balance", "deriva", "cierre")]
        for t in [i * .004 for i in range(200)] + [.00134, .79913, 2.12]:
            volumen = modelo.latido(v["perdida"], v["carga"]).volumen(t) if vinculo else 0.
            valores = [*bloque, *onda.en(t), onda.pulso(t, d["vs"], vinculo),
                       r.get("vtd", 0.), r.get("vts", 0.), volumen]
            yield f"{'V' if vinculo else 'I'} {t!r} {origen}", valores


def pruebas_entradas():
    """Contrasta los 45 destinos y los ocho grupos de importación de variables."""
    fichas = g.leer(g.DESTINO)
    nodos = g.leer(g.ACTIVOS / "recorrido.json")["nodos"]
    reglas = fichas["conexiones"]["entrada_f5"]["reglas"]
    for nodo, ficha in zip(nodos, fichas["pasos"]):
        id_ = nodo["id"]
        for t, manual in ((.39, 0), (.73, 1)):
            valores = {"Ajuste.Presion − pam": 73. - 95., "Ajuste.Nativa": .62, "Ajuste.Puente": .39,
                       "S(0, 0.5, U)": guia.suavizar(0., .5, t), "1": 1., "1 − U": 1. - t,
                       "1 − S(0.2, 0.69, U)": 1. - guia.suavizar(.2, .69, t),
                       "70 − 26 × EstadoOrgano": 70. - 26. * t, "5000 / 75": 5000. / 75.,
                       "8 + 10 × EstadoOrgano": 8. + 10. * t, "85": 85., "5 + 13 × EstadoOrgano": 5. + 13. * t}
            u = modelo.F5.copy()
            for regla in reglas:
                if id_ in regla["etapas"]:
                    for x in regla["asignaciones"]:
                        u[x["id"]] = valores[x["expresion"]]
            foco = int(ficha["conexiones"]["panel"].split(".")[-1])
            linea = f"E {t} {id_} {nodo['modelo']} {nodo['panel']} {manual}"
            yield linea, [foco, 1-manual, *u.values()]


def ejecutar():
    compilador = shutil.which("g++") or shutil.which("clang++")
    if not compilador:
        raise RuntimeError("El contraste optativo necesita un compilador C++17 compatible con g++")
    g.verificar_motor()
    modelo.configurar(g.archivo(g.CALC))
    t = guia.tiempos(g.leer(g.ACTIVOS / "laboratorio.json"))
    t6 = vinculo.tiempos(g.leer(g.archivo(vinculo.CLASE)))
    datos = g.leer(g.DESTINO)
    doc = datos["practica"]
    with tempfile.TemporaryDirectory(prefix="cpp_", dir=g.AQUI) as carpeta:
        sitio = Path(carpeta).resolve()
        if sitio.parent != g.AQUI:
            raise RuntimeError("El directorio temporal debe pertenecer al contrato")
        variables = dict(os.environ, TEMP=str(sitio), TMP=str(sitio), TMPDIR=str(sitio))
        ejecutable = sitio / ("contraste.exe" if os.name == "nt" else "contraste")
        opciones = [compilador, "-std=c++17", "-O1", "-ffp-contract=off", "-o", str(ejecutable)]
        opciones += ["-I" + str(r) for r in dict.fromkeys((g.MOTOR, g.CIRCUITO, g.BASE))]
        codigo = verificar_lectura(programa(t, t6), datos["conexiones"]["puntero"])
        subprocess.run(opciones + ["-x", "c++", "-"], input=codigo.encode("utf8"), cwd=sitio,
                       env=variables, check=True, timeout=60)
        guion = list(pruebas_guia(doc, t))
        asociada = list(pruebas_vinculo(datos["vinculo"], t6))
        curvas = list(pruebas_ciclo())
        puertas = list(pruebas_entradas())
        pruebas = guion + asociada + curvas + puertas
        entradas = "".join(cmd + "\n" for cmd, _ in pruebas).encode("ascii")
        salida = subprocess.run([str(ejecutable)], input=entradas, cwd=sitio, env=variables,
                                stdout=subprocess.PIPE, check=True, timeout=60)
        filas = salida.stdout.decode("ascii").splitlines()
    if len(filas) != len(pruebas):
        raise ValueError("El programa de contraste no devolvió todas las filas")
    errores = {"P": 0., "I": 0., "V": 0., "E": 0., "L": 0.}
    for fila, (entrada, previstos) in zip(filas, pruebas):
        valores = [float(x) for x in fila.split()]
        if len(valores) != len(previstos):
            raise ValueError("Número de columnas incorrecto en " + entrada)
        for j, (a, b) in enumerate(zip(valores, previstos)):
            if not math.isclose(a, b, rel_tol=0., abs_tol=1.e-8):
                raise ValueError(f"Diferencia en {entrada}, columna {j}, C++ {a!r}, contrato {b!r}")
            errores[entrada[0]] = max(errores[entrada[0]], abs(a - b))
    print(f"{len(guion)} instantes F5, {len(asociada)} instantes F6 y {len(curvas)} muestras de ciclo. "
          f"Diferencia máxima absoluta en guía F5 {errores['P']:.3g}, en guía F6 {errores['L']:.3g}, "
          f"en F5 {errores['I']:.3g} y en F6 {errores['V']:.3g}.")
    print("Verificados el corte, la toma manual, las dos memorias de modo, la pausa, la señal y la vuelta.")
    print(f"{len(puertas)} entradas a F5 desde 45 etapas. Diferencia máxima {errores['E']:.3g}.")
    print("Se contrastaron 15 celdas en cuatro estados de lectura, incluidas las teclas y las 900 relaciones.")
    # Usa la comprobación independiente publicada, que ejecuta su propio programa C++17.
    # El directorio temporal se asigna solo sobre la instancia local del módulo.
    leccion = g.abdomen.Leccion(g.archivo)
    g.abdomen.validar(datos["abdomen"], leccion)
    v = leccion.control
    v.AQUI = g.AQUI
    instantes = v.instantes(leccion.doc, leccion.t)
    error = v.nativo(g.archivo(g.abdomen.CABECERA), leccion.doc, leccion.t, leccion.tomas, instantes)
    print(f"F7 · {len(instantes)} instantes, 10.201 repartos y 64 tomas de control. Diferencia máxima {error:.3g}.")


if __name__ == "__main__":
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    ejecutar()
