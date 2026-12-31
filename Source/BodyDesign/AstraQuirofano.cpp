// Anatomy Astra. Una sola escena, escala en centímetros; la cámara pertenece al lector nativo.
#include "AstraQuirofano.h"
#include "AstraQuirurgicoDatos.h"
#include "AstraVolumen.h"
#include "AstraAbdomenRespira.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "AstraGeometriaQ.inl"
#include "AstraInjerto.h"
#include "AstraAccesoTorax.h"
#include "AstraCircuitoPuente.h"
#include "AstraParedVascular.h"
#include "AstraTrayectoQ.inl"
#include "AstraAnatomiaQ.inl"
#include "AstraAulaQ.inl"
#include "AstraMesaQ.inl"
#include "AstraPuertoQ.inl"
#include "AstraInstrumentosQ.inl"
#include "AstraOpticaQ.inl"
#include "AstraVentilacionQ.inl"
#include "AstraHormonaQ.inl"
#include "AstraRxQ.inl"
#include "AstraIntercambioQ.inl"
#include "AstraMontajeQ.inl"

// Comprobación que usa el mismo integrador que acciona la pared y las pantallas.
bool AstraEnsayoAtlasPared(){return AstraAccesoTorax::AtlasParedListo();}
bool AstraEnsayoRelojCO2(){
    using namespace AstraQuirofano;
    const auto antes=Control(39,.0),abierta=Control(39,.7),vuelta=Control(39,.99);
    if(!(abierta.Presion<antes.Presion && abierta.EntradaRel>antes.EntradaRel &&
        abierta.Fuga>.05 && Control(39,.88).Fuga<abierta.Fuga &&
        Control(38,.28).EntradaRel>Control(38,.89).EntradaRel))return false;
    for(int j=0;j<48;++j){
        const double dt=(47.-j)*.05;
        const auto a=ControlDesdeTiempo(39,antes.Reloj-dt);
        const auto b=ControlDesdeTiempo(39,vuelta.Reloj-dt);
        if(FMath::Abs(a.EntradaRel-b.EntradaRel)>1.e-7 || FMath::Abs(a.Presion-b.Presion)>1.e-7)return false;
    }
    for(int n:{35,38,39,69}){
        double previo=Control(n,0.).Vol;
        for(int j=1;j<=120;++j){
            const auto p=Control(n,j/120.);
            if(p.Vol<0.||p.Vol>1.||!FMath::IsFinite(p.Presion)||!FMath::IsFinite(p.EntradaRel))return false;
            if((n==69&&p.Vol>previo+1.e-7)||(n==35&&p.Vol<previo-1.e-7))return false;
            previo=p.Vol;
        }
    }
    return Control(35,1.).Vol>.99 && Control(69,1.).Vol<.01;
}

