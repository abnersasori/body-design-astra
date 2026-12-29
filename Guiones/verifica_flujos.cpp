#include "../Source/BodyDesign/AstraModelo.h"
#include <cassert>
#include <cstdio>
using namespace AstraVital;
int main(){
    std::setbuf(stdout,nullptr);
    std::puts("escenario,radio,volumen_corriente_l,ventilacion_alveolar_l_min,PaO2_mmHg,SaO2_pct,PaCO2_mmHg,gasto_l_min,DO2_ml_min,VO2_ml_min,SvO2_pct,TFG_ml_min,sodio_excretado_mmol_min,orina_ml_min,ATP_aerobico_pct,pH");
    double normal=0;
    for(int i=0;i<10;++i){
        FSistema s;FAjuste a;
        const char* casos[]={"basal","obstruccion","anemia","miopatia","bomba","nefropatia","esfuerzo","esfuerzo_anemia","hipoperfusion_esfuerzo","difusion"};
        if(i==1)a.radio=.55;
        if(i==2||i==7)a.hb=8;
        if(i==3)a.oxidacion=.42;
        if(i==4||i==8)a.bomba=1;
        if(i==5)a.nefropatia=1;
        if(i>=6&&i<=8)a.esfuerzo=5;
        if(i==9)a.difusion=.48;
        for(int k=0;k<18000;++k){
            s.Paso(.01,k<3000 ? FAjuste{}:a,{});
            auto& n=s.salidas;
            const auto& r=n.rinon.datos;const auto& t=n.tejidos.datos;
            assert(n.siguiente.tiempo.paso==n.rinon.tiempo.paso);
            assert(std::abs(r.agua+r.orina-r.filtrado)<1e-8);
            assert(std::abs(r.sodio-r.reabsorbido-r.extrac)<1e-8);
            assert(r.orina>=0&&r.orina<=r.filtrado&&r.filtrado<=r.plasma);
            assert(std::abs(r.sangre+t.cerebro.mlMin+t.miocardio.mlMin+t.musculo.mlMin+t.higadoDigestivo.mlMin+t.otros.mlMin-1000.*n.corazon.datos.gasto)<1e-6);
            assert(t.consumo>=0 && t.consumo<=n.sangre.datos.entrega);
            assert(std::abs(n.sangre.datos.entrega-t.consumo-t.venoso*n.corazon.datos.gasto*10.)<1e-5);
            assert(std::isfinite(r.ph)&&std::isfinite(t.consumo));
        }
        auto& n=s.salidas;const auto& r=n.rinon.datos;const auto& t=n.tejidos.datos;const auto& p=n.pulmon.datos;
        std::printf("%s,%.2f,%.3f,%.3f,%.1f,%.1f,%.1f,%.2f,%.2f,%.2f,%.2f,%.1f,%.4f,%.3f,%.1f,%.3f\n",casos[i],a.radio,p.tidal,p.VA,p.PaO2,p.Sat*100,p.PCO2,n.corazon.datos.gasto,n.sangre.datos.entrega,t.consumo,t.satVenosa*100,r.filtrado,r.extrac,r.orina,t.suministroATP*100,r.ph);
        if(!i){normal=n.sangre.datos.entrega; assert(p.Sat>.94 && p.Sat<1 && p.PCO2>34 && p.PCO2<47);}
        if(i==1||i==2||i==4||i==9)assert(n.sangre.datos.entrega<normal);
        if(i==3||i==8)assert(t.suministroATP<.99);
        if(i==4||i==5)assert(r.filtrado<100);
    }
}
