#pragma once
// Anatomía funcional. Contratos de valor v1. Sin estado de Unreal ni referencias a órganos externos.
// Los factores de regulación, extracción y respuesta son hipótesis de docencia. No ajustar a pacientes.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <type_traits>

namespace AstraVital {
using std::clamp;
inline double Sigue(double actual,double objetivo,double dt,double tau){return objetivo+(actual-objetivo)*std::exp(-dt/tau);}
struct FTiempo { std::uint64_t paso=0; double s=0; std::uint32_t version=1; };
template<class D> struct TMensaje { FTiempo tiempo; D datos; };
struct FAjuste
{
    double radio=1, esfuerzo=1, hb=15, bomba=0, estenosis=0, isquemia=0, nefropatia=0,
        oxidacion=1, reseccion=0, difusion=1, glomerulo=0, FiO2=.2095, hipoVentilacion=0, diabetes=0, tiroides=1, linfa=1, gonada=1;
};
struct FRespuesta {double estimulo=1, VCO2=200, tono=1, deficit=0;};
struct FPulmon
{
    double ciclo=0, presion=0, volumen=0, flujo=0, tidal=.50, VA=4.2, frecuencia=12, R=2, C=.1,
        PCO2=40, PAO2=100, PaO2=94, Sat=.967, espacio=.15, area=1;
};
struct FBomba {double lpm=72, gasto=5, PAM=91.5, sistolico=69.44;};
struct FSangre {double hb=15, arterial=19.8, entrega=990;};
struct FRinon
{
    double sangre=1100, plasma=605, filtrado=120, sodio=16.8, reabsorbido=16.69, agua=119,
        orina=1, extrac=0, demanda=16, aporte=210, consumo=16, HCO3=24, ph=7.4, oxigenacion=1;
};
struct FLecho { double mlMin=0, oferta=0, demanda=0, consumo=0, fraccion=0; };
struct FTejidos
{
    FLecho musculo, cerebro, miocardio, higadoDigestivo, otros;
    double consumo=250, satVenosa=.73, deficit=0, suministroATP=1, venoso=14.8;
};
struct FRegulacion {double glucosa=92,insulina=.5,tiroides=1,linfa=1,gonada=1;};
inline FRegulacion Regular(const FAjuste& a,const FRegulacion& anterior,double dt){
    FRegulacion r;
    r.insulina=Sigue(anterior.insulina,.5*(1.-.82*a.diabetes),dt,3.);
    r.glucosa=Sigue(anterior.glucosa,92.+260.*(.5-r.insulina),dt,7.);
    r.tiroides=a.tiroides;r.linfa=a.linfa;r.gonada=a.gonada;
    return r;
}
struct FCuadro
{
    TMensaje<FAjuste> condicion;
    TMensaje<FRegulacion> endocrino;
    TMensaje<FPulmon> pulmon;
    TMensaje<FBomba> corazon;
    TMensaje<FSangre> sangre;
    TMensaje<FRinon> rinon;
    TMensaje<FTejidos> tejidos;
    TMensaje<FRespuesta> siguiente;
};
static_assert(std::is_trivially_copyable_v<FCuadro>);
// Datos de la simulación cardiovascular ya resuelta en el tick previo del mundo.
struct FEntradaHemodinamica {double gasto=5, pam=91.5, frecuencia=72;};
struct FVentilacion {
    FPulmon p; double alto=.5,bajo=0;
    FPulmon Avanza(double dt,const FAjuste& a,const FRespuesta& prev){
        const double pi=3.141592653589793;
        const double u=clamp(a.radio,.32,1.25);
        p.R=.8+1.2/std::pow(u,4.);
        p.area=1.-.16*a.reseccion;
        p.C=.10*p.area;
        p.frecuencia=12.*clamp(prev.estimulo,.85,2.15);
        p.ciclo+=dt*p.frecuencia/60;
        if(p.ciclo>=1.){
            p.ciclo-=1;
            p.tidal=clamp(alto-bajo,0.,2.);
            alto=p.volumen;bajo=p.volumen;
        }
        // R dV/dt + V/C = Pmus. Solución exacta con Pmus constante durante el paso.
        const double f=std::min(1.,p.ciclo/.7);
        const double empuje=(5.17+1.45*(prev.estimulo-1))*(1.-a.hipoVentilacion*.6);
        p.presion=empuje*.5*(1.-std::cos(2.*pi*f));
        const double anterior=p.volumen;
        p.volumen=Sigue(p.volumen,p.presion*p.C,dt,p.R*p.C);
        p.flujo=(p.volumen-anterior)/dt;
        alto=std::max(alto,p.volumen);bajo=std::min(bajo,p.volumen);
        p.VA=Sigue(p.VA,std::max(.0,p.tidal-p.espacio)*p.frecuencia,dt,2.8);
        p.PCO2=Sigue(p.PCO2,clamp(.863*prev.VCO2/std::max(.5,p.VA),19.,115.),dt,6.4);
        p.PAO2=std::max(5.,a.FiO2*(760.-47.)-p.PCO2/.8);
        p.PaO2=std::max(4.,(p.PAO2-6.)*a.difusion);
        p.Sat=1./(1.+std::pow(26.7/p.PaO2,2.72));
        return p;
    }
};
inline FBomba Bombear(const FEntradaHemodinamica& base,const FAjuste& a,const FRespuesta& previa){
    FBomba b;
    const double respuesta=1.+.21*(a.esfuerzo-1.)*(1.-.85*a.bomba)+.12*(previa.tono-1.);
    // El modelo nativo de válvulas ya incluye estenosis e isquemia si están activadas.
    b.lpm=clamp(base.frecuencia,30.,200.);
    b.gasto=clamp(base.gasto*respuesta*(1.-.55*a.bomba),.65,25.);
    b.PAM=clamp(base.pam*(1.-.43*a.bomba)*(1.+.08*(previa.tono-1.)),27.,185.);
    b.sistolico=1000.*b.gasto/b.lpm;
    return b;
}
inline FSangre Transportar(const FPulmon& p,const FBomba& c,const FAjuste& a){
    double contenido=1.34*a.hb*p.Sat+.0031*p.PaO2;
    return {a.hb,contenido,10.*contenido*c.gasto};
}
inline FRinon Filtrar(const FBomba& c,const FSangre& s,const FPulmon& p,const FAjuste& a){
    FRinon r;
    const double fraccion=clamp(c.PAM/80.,.1,1.);
    r.sangre=std::min(c.gasto*260.,1100.*fraccion*(1.-.3*a.nefropatia));
    const double hto=clamp(.03*s.hb,.15,.60);
    r.plasma=r.sangre*(1.-hto);
    // Fracción de filtración basal ≈ 0,2. Autoregulación simplificada y límite de plasma disponible.
    r.filtrado=std::min(r.plasma*.26,120.*fraccion*fraccion*(1.-.70*a.nefropatia)*(1.-.6*a.glomerulo));
    r.sodio=.140*r.filtrado;
    r.aporte=s.arterial*r.sangre/100.;
    r.demanda=3.+.78*r.sodio;
    r.consumo=std::min(r.demanda,.19*r.aporte);
    r.oxigenacion=r.consumo/r.demanda;
    const double reabs=clamp(.9935-.024*(1.-r.oxigenacion)-.004*a.nefropatia,0.,1.);
    r.reabsorbido=r.sodio*reabs;
    r.extrac=r.sodio-r.reabsorbido;
    r.agua=r.filtrado*clamp(.991-.013*(1.-r.oxigenacion)-.005*a.nefropatia,0.,1.);
    r.orina=r.filtrado-r.agua;
    r.HCO3=24.-7.*a.nefropatia;
    r.ph=6.1+std::log10(r.HCO3/(.03*p.PCO2));
    return r;
}
inline FTejidos Consumir(const FBomba& c,const FSangre& s,const FRinon& r,const FAjuste& a){
    FTejidos o;
    const double libre=1000.*c.gasto-r.sangre;
    const double ejercicio=(a.esfuerzo-1.)/4.;
    auto lecho=[&](double fr,double pedido,double limite,double capacidad=1.){
        FLecho t;t.mlMin=fr*libre;t.oferta=t.mlMin*s.arterial/100.;
        t.demanda=pedido;t.consumo=std::min(pedido*capacidad,t.oferta*limite);
        t.fraccion=t.consumo/std::max(.001,t.oferta);
        return t;
    };
    const double fm=.25+.30*ejercicio,fb=.19-.07*ejercicio,fc=.067*(1.-.65*a.isquemia),fh=.31-.115*ejercicio;
    o.musculo=lecho(fm,45.*a.esfuerzo*a.tiroides,.70,a.oxidacion);
    o.cerebro=lecho(fb,49.,.63);
    o.miocardio=lecho(fc,30.+16.*ejercicio,.85);
    o.higadoDigestivo=lecho(fh,55.*a.tiroides,.55);
    o.otros=lecho(1-fm-fb-fc-fh,55.,.65);
    o.consumo=o.musculo.consumo+o.cerebro.consumo+o.miocardio.consumo+o.higadoDigestivo.consumo+o.otros.consumo+r.consumo;
    o.suministroATP=o.musculo.consumo/o.musculo.demanda;
    o.venoso=std::max(0.,s.arterial-o.consumo/(10.*c.gasto));
    o.satVenosa=clamp((o.venoso-.12)/(1.34*s.hb),0.,1.);
    o.deficit=std::max(0.,45.*a.esfuerzo*a.tiroides+134.+55.*a.tiroides+16.*ejercicio+r.demanda-o.consumo);
    return o;
}
struct FSistema {
    FTiempo ahora;
    FVentilacion ventilacion;
    FCuadro salidas;
    void Paso(double dt,const FAjuste& a,const FEntradaHemodinamica& base){
        // Niveles del DAG: contexto, pulmón y bomba, contenido, filtrado, consumo, realimentación.
        // Cada componente consume mensajes inmutables. La instantánea se publica completa al final.
        const FRespuesta prev=salidas.siguiente.datos;
        ahora.s+=dt; ++ahora.paso;
        FCuadro n;
        n.condicion={ahora,a};
        n.endocrino={ahora,Regular(a,salidas.endocrino.datos,dt)};
        n.pulmon={ahora,ventilacion.Avanza(dt,a,prev)};
        n.corazon={ahora,Bombear(base,a,prev)};
        n.sangre={ahora,Transportar(n.pulmon.datos,n.corazon.datos,a)};
        n.rinon={ahora,Filtrar(n.corazon.datos,n.sangre.datos,n.pulmon.datos,a)};
        n.tejidos={ahora,Consumir(n.corazon.datos,n.sangre.datos,n.rinon.datos,a)};
        FRespuesta respuesta;
        const auto& p=n.pulmon.datos;
        const auto& t=n.tejidos.datos;
        respuesta.VCO2=Sigue(prev.VCO2,t.consumo*.80,dt,8.);
        double sensor=(p.PCO2-40.)*.012+std::max(0.,70.-p.PaO2)*.009+std::max(0.,7.38-n.rinon.datos.ph)*.5;
        respuesta.estimulo=Sigue(prev.estimulo,clamp(1.+sensor+.118*(a.esfuerzo-1.),.90,2.15),dt,4.);
        respuesta.tono=Sigue(prev.tono,clamp(1.+.012*(90.-n.corazon.datos.PAM)+t.deficit*.002,1.,1.45),dt,5.);
        respuesta.deficit=t.deficit;
        n.siguiente={ahora,respuesta};
        salidas=n;
    }
};
}
