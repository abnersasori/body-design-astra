#include "AstraEnParalelo.h"
#include <cmath>

// Un minuto simulado con el mismo método y calentamiento de Comparar.
// Se guarda un cuadro completo cada 20 pasos de 10 ms. Todas las señales de
// la pantalla se obtienen del mismo cuadro, incluso después de buscar un tiempo.
namespace AstraSenales {
namespace V=AstraVital;
namespace B=AstraContraste;
using F=FAstraParalelo;
using Q=V::FCuadro;
using S=F::FSenal;
static double PorCiento(double x){return x*100.;}
static const S Tabla[]={
    {TEXT("esfuerzo"),TEXT("Demanda muscular relativa"),TEXT("×"),TEXT("esfuerzo"),0,6,1,[](const Q& a){return a.condicion.datos.esfuerzo;}},
    {TEXT("uso"),TEXT("Oxígeno que usa el músculo"),TEXT("mL/min"),TEXT("t.musculo.consumo"),0,250,1,[](const Q& a){return a.tejidos.datos.musculo.consumo;}},
    {TEXT("aire"),TEXT("Ventilación alveolar"),TEXT("L/min"),TEXT("p.VA"),0,8,2,[](const Q& a){return a.pulmon.datos.VA;}},
    {TEXT("gasto"),TEXT("Gasto cardíaco"),TEXT("L/min"),TEXT("c.gasto"),0,10,2,[](const Q& a){return a.corazon.datos.gasto;}},
    {TEXT("contenido"),TEXT("Contenido arterial de O₂"),TEXT("mL/dL"),TEXT("s.arterial"),0,22,2,[](const Q& a){return a.sangre.datos.arterial;}},
    {TEXT("entrega"),TEXT("Entrega total de O₂"),TEXT("mL/min"),TEXT("s.entrega"),0,2000,0,[](const Q& a){return a.sangre.datos.entrega;}},
    {TEXT("aporte"),TEXT("O₂ que llega al músculo"),TEXT("mL/min"),TEXT("t.musculo.oferta"),0,1000,1,[](const Q& a){return a.tejidos.datos.musculo.oferta;}},
    {TEXT("venosa"),TEXT("Contenido venoso de O₂"),TEXT("mL/dL"),TEXT("t.venoso"),0,22,2,[](const Q& a){return a.tejidos.datos.venoso;}},
    {TEXT("oxidacion"),TEXT("Capacidad oxidativa"),TEXT("%"),TEXT("oxidacion"),0,100,0,[](const Q& a){return PorCiento(a.condicion.datos.oxidacion);}},
    {TEXT("demanda"),TEXT("Demanda muscular de O₂"),TEXT("mL/min"),TEXT("t.musculo.demanda"),0,250,1,[](const Q& a){return a.tejidos.datos.musculo.demanda;}},
    {TEXT("cobertura"),TEXT("Cobertura aeróbica"),TEXT("%"),TEXT("t.suministroATP"),0,100,1,[](const Q& a){return PorCiento(a.tejidos.datos.suministroATP);}},
    {TEXT("produccion"),TEXT("Producción estimada de CO₂"),TEXT("mL/min"),TEXT("v.VCO2"),125,400,1,[](const Q& a){return a.siguiente.datos.VCO2;}},
    {TEXT("total"),TEXT("Consumo total de O₂"),TEXT("mL/min"),TEXT("t.consumo"),0,500,1,[](const Q& a){return a.tejidos.datos.consumo;}},
    {TEXT("co2"),TEXT("Presión alveolar de CO₂"),TEXT("mmHg"),TEXT("p.PCO2"),30,50,2,[](const Q& a){return a.pulmon.datos.PCO2;}},
    {TEXT("bicarbonato"),TEXT("Bicarbonato"),TEXT("mmol/L"),TEXT("r.HCO3"),15,25,1,[](const Q& a){return a.rinon.datos.HCO3;}},
    {TEXT("ph"),TEXT("pH estimado"),TEXT(""),TEXT("r.ph"),7.25,7.5,3,[](const Q& a){return a.rinon.datos.ph;}},
    {TEXT("estimulo"),TEXT("Estímulo respiratorio"),TEXT("×"),TEXT("v.estimulo"),.8,1.7,2,[](const Q& a){return a.siguiente.datos.estimulo;}},
    {TEXT("radio"),TEXT("Radio de la vía aérea"),TEXT("%"),TEXT("radio"),50,100,0,[](const Q& a){return PorCiento(a.condicion.datos.radio);}},
    {TEXT("resist"),TEXT("Resistencia al flujo"),TEXT("cmH₂O·s/L"),TEXT("p.R"),0,7,2,[](const Q& a){return a.pulmon.datos.R;}},
    {TEXT("alveolo"),TEXT("O₂ en el alvéolo"),TEXT("mmHg"),TEXT("p.PAO2"),0,120,1,[](const Q& a){return a.pulmon.datos.PAO2;}},
    {TEXT("arterial"),TEXT("O₂ en sangre arterial"),TEXT("mmHg"),TEXT("p.PaO2"),0,120,1,[](const Q& a){return a.pulmon.datos.PaO2;}},
    {TEXT("sat"),TEXT("Saturación arterial de O₂"),TEXT("%"),TEXT("p.Sat"),75,100,2,[](const Q& a){return PorCiento(a.pulmon.datos.Sat);}},
    {TEXT("hb"),TEXT("Hemoglobina"),TEXT("g/dL"),TEXT("s.hb"),0,20,1,[](const Q& a){return a.sangre.datos.hb;}},
    {TEXT("coronaria"),TEXT("Flujo coronario"),TEXT("mL/min"),TEXT("t.miocardio.mlMin"),0,300,1,[](const Q& a){return a.tejidos.datos.miocardio.mlMin;}},
    {TEXT("aporteC"),TEXT("O₂ que recibe el miocardio"),TEXT("mL/min"),TEXT("t.miocardio.oferta"),0,60,1,[](const Q& a){return a.tejidos.datos.miocardio.oferta;}},
    {TEXT("usoC"),TEXT("O₂ que usa el miocardio"),TEXT("mL/min"),TEXT("t.miocardio.consumo"),0,40,1,[](const Q& a){return a.tejidos.datos.miocardio.consumo;}},
    {TEXT("presion"),TEXT("Presión arterial media"),TEXT("mmHg"),TEXT("c.PAM"),0,110,1,[](const Q& a){return a.corazon.datos.PAM;}},
    {TEXT("renal"),TEXT("Sangre que llega al riñón"),TEXT("mL/min"),TEXT("r.sangre"),0,1200,0,[](const Q& a){return a.rinon.datos.sangre;}},
    {TEXT("plasma"),TEXT("Flujo de plasma renal"),TEXT("mL/min"),TEXT("r.plasma"),0,700,0,[](const Q& a){return a.rinon.datos.plasma;}},
    {TEXT("filtrado"),TEXT("Filtrado glomerular"),TEXT("mL/min"),TEXT("r.filtrado"),0,140,1,[](const Q& a){return a.rinon.datos.filtrado;}},
    {TEXT("agua"),TEXT("Agua reabsorbida"),TEXT("mL/min"),TEXT("r.agua"),0,140,2,[](const Q& a){return a.rinon.datos.agua;}},
    {TEXT("orina"),TEXT("Orina formada"),TEXT("mL/min"),TEXT("r.orina"),0,2,2,[](const Q& a){return a.rinon.datos.orina;}},
    {TEXT("ajuste"),TEXT("Cambio de la entrada"),TEXT("×"),TEXT("diabetes"),0,1,2,[](const Q& a){return a.condicion.datos.diabetes;}},
    {TEXT("insulina"),TEXT("Señal de insulina"),TEXT("relativa"),TEXT("e.insulina"),0,.6,2,[](const Q& a){return a.endocrino.datos.insulina;}},
    {TEXT("glucosa"),TEXT("Glucosa estimada"),TEXT("mg/dL"),TEXT("e.glucosa"),0,220,1,[](const Q& a){return a.endocrino.datos.glucosa;}},
    {TEXT("tiroides"),TEXT("Actividad tiroidea relativa"),TEXT("%"),TEXT("e.tiroides"),0,100,0,[](const Q& a){return PorCiento(a.endocrino.datos.tiroides);}},
    {TEXT("usoH"),TEXT("Uso de O₂ en hígado y digestión"),TEXT("mL/min"),TEXT("t.higadoDigestivo.consumo"),0,60,1,[](const Q& a){return a.tejidos.datos.higadoDigestivo.consumo;}},
    {TEXT("flujoB"),TEXT("Flujo de sangre al cerebro"),TEXT("mL/min"),TEXT("t.cerebro.mlMin"),0,1200,0,[](const Q& a){return a.tejidos.datos.cerebro.mlMin;}},
    {TEXT("flujoM"),TEXT("Flujo de sangre al músculo"),TEXT("mL/min"),TEXT("t.musculo.mlMin"),0,5000,0,[](const Q& a){return a.tejidos.datos.musculo.mlMin;}}
};
}


const FAstraParalelo::FSenal* FAstraParalelo::Canal(const FString& Id){
    for(const auto& s:AstraSenales::Tabla)if(Id.Equals(s.Id,ESearchCase::CaseSensitive))return &s;
    return nullptr;
}
FString FAstraParalelo::Pin()const{
    if(SenalLibre>=0&&(Texto(TEXT("modo"))==TEXT("curvas")||Texto(TEXT("modo"))==TEXT("comparar"))){
        const auto* s=Canal(Texto(SenalLibre==0?TEXT("uno"):SenalLibre==1?TEXT("dos"):TEXT("tres")));
        if(s)return s->Pin;
    }
    return Texto(TEXT("pin"));
}
double FAstraParalelo::Entrada(int32 Caso,int32 Grupo,double T){
    namespace B=AstraContraste;
    if(Caso==B::NCasos){
        // Rama adicional. El comparador original conserva sus nueve ensayos.
        if(Grupo==0)return 0.;
        return Grupo==2&&T>B::InicioC?B::Detalle::Tramo(T,B::InicioC,B::FinC,1.,.5):
            B::Detalle::Tramo(T,B::InicioB,B::FinB,0.,1.);
    }
    return B::EntradaEn(Caso,Grupo,T,B::Caso(Caso).Parcial);
}
void FAstraParalelo::Ejecutar(int32 Caso,int32 Grupo,TArray<Q>& Trayecto){
    namespace B=AstraContraste;
    using namespace AstraVital;
    const FEntradaHemodinamica base{};
    constexpr double dt=1./B::Detalle::Hz;
    FSistema sistema{};
    Trayecto.Reset(B::NPuntos);
    for(int32 j=0;j<B::Detalle::Previos;++j)sistema.Paso(dt,FAjuste{},base);
    Trayecto.Add(sistema.salidas);
    for(int32 i=1;i<=(B::NPuntos-1)*B::Detalle::Salto;++i){
        double valor=Entrada(Caso,Grupo,double(i)/B::Detalle::Hz);
        FAjuste condicion{};
        if(Caso==B::NCasos)condicion.diabetes=valor;
        else condicion=B::Condicion(Caso,valor);
        sistema.Paso(dt,condicion,base);
        if(i%B::Detalle::Salto==0)Trayecto.Add(sistema.salidas);
    }
}
const TArray<FAstraParalelo::Q>& FAstraParalelo::Serie(int32 Caso,int32 Grupo){
    namespace B=AstraContraste;
    if(Laboratorio.IsEmpty())Laboratorio.SetNum((B::NCasos+1)*B::NSeries);
    const int32 i=FMath::Clamp(Caso,0,int32(B::NCasos))*B::NSeries+FMath::Clamp(Grupo,0,int32(B::NSeries-1));
    if(!Laboratorio[i].Num())Ejecutar(Caso,Grupo,Laboratorio[i]);
    return Laboratorio[i];
}
const FAstraParalelo::Q& FAstraParalelo::Muestra(int32 Caso,int32 Grupo,double T){
    return Serie(Caso,Grupo)[AstraContraste::PuntoEn(T)];
}
bool AstraParalelos::ComprobarCalculos(int32& Pruebas,double& Error){
    using namespace AstraSenales;
    Pruebas=0;Error=0.;
    TArray<Q> trayecto;
    for(int i=0;i<B::NCasos;++i){
        B::FResultado ref{};
        B::Calcular(ref,i);
        for(int j=0;j<B::NSeries;++j){
            F::Ejecutar(i,j,trayecto);
            if(trayecto.Num()!=B::NPuntos)return false;
            for(int k=0;k<B::NPuntos;k++){
                const auto& q=trayecto[k];
                const auto& r=ref.Puntos[k].Grupo[j];
                if(FMath::Abs(F::Entrada(i,j,ref.Puntos[k].Segundos)-r.Entrada)>.0000001)return false;
                for(int m=0;m<B::NMedidas;++m){
                    const double valor=B::Leer(B::Caso(i).Medidas[m].Campo,q);
                    if(!std::isfinite(valor))return false;
                    Error=FMath::Max(Error,FMath::Abs(valor-r.Valor[m]));
                    ++Pruebas;
                }
            }
        }
    }
    F::Ejecutar(B::NCasos,1,trayecto);
    if(trayecto.Num()!=B::NPuntos||trayecto.Last().endocrino.datos.insulina>=.10||
        trayecto.Last().endocrino.datos.glucosa<197.||trayecto[30].endocrino.datos.glucosa!=92.)return false;
    F::Ejecutar(4,2,trayecto);
    if(FMath::Abs(trayecto[60].tejidos.datos.musculo.consumo-225.)>.0001||
       FMath::Abs(trayecto[180].tejidos.datos.musculo.consumo-135.)>.0001||
       FMath::Abs(trayecto.Last().pulmon.datos.VA-5.773)>.001)return false;
    return Pruebas==24381&&Error<.00000001;
}