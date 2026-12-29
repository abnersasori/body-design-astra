#include "AstraPepsina.h"

// Se vuelve al mismo encuadre de la TC y a los mismos modelos de glándula y bomba
// de la clase de fisiología. Una ampliación celular ya no comparte la unidad de la TC.
namespace AstraEstomago {
    void anatomia(FAstraAtlas&,double,bool,bool);
    void glandula(FAstraDibujo&,double,bool);
    void bomba(FAstraDibujo&,double,bool,bool);
}
namespace AstraDetalleDigestivo {
static bool Cristal(const FString& m){
    return m==TEXT("libre")||m==TEXT("complejo")||m==TEXT("registro");
}
static bool Alterno(const FAstraProteinas& d){
    return d.Fase>=.44;
}
static void DeCamara(FAstraProteinas& d,const FAstraDibujo& e,double mult=1.){
    for(const auto& q:e.Rotulos)d.Notas.Add({q.Ancla,q.Texto,q.Color,q.Lado});
    const FRotator orientacion(-e.PitchCam,e.YawCam,0.);
    d.Vista.Ojo=-orientacion.Vector();
    d.Vista.Arriba=FRotationMatrix(orientacion).GetScaledAxis(EAxis::Z);
    d.Vista.Centro=e.CentroCam;
    d.Vista.R=e.DistanciaCam*(6.31/42.)*mult;
}
}
bool FAstraPepsina::TresD(const L& d){
    const FString& m=d.PasoActual().Modo;
    return AstraDetalleDigestivo::Cristal(m)||m==TEXT("lipasa")||m==TEXT("organo")||m==TEXT("pared")||
        m==TEXT("reflujo")||m==TEXT("bomba")||m==TEXT("cadena")||m==TEXT("hidro")||m==TEXT("plegado")||
        m==TEXT("carga")||d.PasoActual().Id==TEXT("sonda");
}
bool FAstraPepsina::Ocupada(const L& d){
    if(d.EstadoManual==TEXT("inhibidor"))return true;
    if(d.EstadoManual==TEXT("libre"))return false;
    const auto& p=d.PasoActual();
    if(p.Modo==TEXT("complejo"))return true;
    if(p.Modo!=TEXT("registro"))return false;
    if(p.Id==TEXT("alternar"))return AstraDetalleDigestivo::Alterno(d);
    return p.Id==TEXT("diferencia");
}
bool FAstraPepsina::SinTapa(const L& d){
    if(d.EstadoManual==TEXT("cubierta"))return false;
    if(d.EstadoManual==TEXT("sitio"))return true;
    return d.PasoActual().Id==TEXT("triada")||(d.PasoActual().Id==TEXT("tapa")&&d.Fase>.51);
}
bool FAstraPepsina::Reglas(const L& d){
    if(d.Grado>=0.&&AstraDetalleDigestivo::Cristal(d.PasoActual().Modo))return d.Grado>.5;
    const FString& k=d.PasoActual().Id;
    return k==TEXT("medir")||k==TEXT("distancias")||k==TEXT("alternar");
}
double FAstraPepsina::Fraccion(double ph){
    // Fracción de HA en equilibrio para un grupo aislado con pKa de ejemplo igual a 4.
    return 1./(1.+FMath::Pow(10.,ph-4.));
}
int FAstraPepsina::Referencia(const L& d){
    if(d.Ajuste){
        if(AstraDetalleDigestivo::Cristal(d.PasoActual().Modo))return Ocupada(d)?9:8;
        if(d.PasoActual().Modo==TEXT("carga"))return 6;
        if(d.PasoActual().Modo==TEXT("lipasa"))return 16;
    }
    return d.PasoActual().Ref;
}
FString FAstraPepsina::Explicar(const L& d){
    if(!d.Ajuste)return d.Frases[d.Frase];
    const auto& m=d.PasoActual().Modo;
    if(m==TEXT("carga")){
        return TEXT("A pH ")+L::Num(d.PH,1)+TEXT(", la fracción de grupos con un protón unido es del ")+
            L::Num(100.*Fraccion(d.PH),1)+TEXT(" %. La cuenta supone un ácido ideal con pKa 4. No predice la fracción de proteínas desplegadas.");
    }
    if(m==TEXT("lipasa"))return SinTapa(d)?
        TEXT("Ocultaste los residuos 215 a 244 de la tapa. Así podés ubicar la serina 153 sin cambiar las coordenadas de la enzima."):
        TEXT("La tapa está visible en el modelo experimental. Ocultala para explorar el sitio del que forma parte la serina 153.");
    if(AstraDetalleDigestivo::Cristal(m))return Ocupada(d)?
        TEXT("En el cristal 1PSO la pepstatina ocupa la hendidura. Las distancias parten del oxígeno de un grupo hidroxilo del inhibidor."):
        TEXT("En el cristal 1PSN el oxígeno del agua 363 queda entre los dos aspartatos. Podés alternar los modelos sin mover la cámara.");
    return d.Frases[d.Frase];
}
bool FAstraPepsina::Orden(L& d,FAstraAtlas& a,const FString& o,double frac){
    const auto& m=d.PasoActual().Modo;
    const bool sitio=AstraDetalleDigestivo::Cristal(m);
    if(o==TEXT("valor.equilibrio")&&m==TEXT("carga")){
        d.Grado=FMath::RoundToDouble(60.*FMath::Clamp(frac,0.,1.))/60.;
        d.PH=1.+6.*d.Grado;
    }else if(o==TEXT("pep.regla")&&sitio){
        d.Grado=Reglas(d)?0.:1.;
        if(d.EstadoManual.IsEmpty())d.EstadoManual=Ocupada(d)?TEXT("inhibidor"):TEXT("libre");
    }else if(o==TEXT("pep.libre")&&sitio)d.EstadoManual=TEXT("libre");
    else if(o==TEXT("pep.complejo")&&sitio)d.EstadoManual=TEXT("inhibidor");
    else if(o==TEXT("pep.tapa")&&m==TEXT("lipasa"))d.EstadoManual=SinTapa(d)?TEXT("cubierta"):TEXT("sitio");
    else return false;
    d.Pausar(true);d.Ajuste=true;d.Actualizada.Reset();d.Actualizar(a,0.);
    return true;
}
void FAstraPepsina::Componer(L& d,FAstraAtlas& a){
    using namespace AstraDetalleDigestivo;
    if(!a.Malla.IsValid())return;
    auto& e=a.E;
    const FString& m=d.PasoActual().Modo;
    const FString& k=d.PasoActual().Id;
    const bool ver=TresD(d);
    a.Malla->SetVisibility(ver);
    e.Inicia();d.Notas.Reset();d.Medida=L::FMedida{};
    if(!ver){a.Anatomia();d.Actualizada.Reset();return;}
    TGuardValue<double> instante(e.T,d.T);
    TGuardValue<FAstraFlujo> flujo(e.Flujo,FAstraFlujo{});
    const double f=d.Fase;
    if(m==TEXT("carga")&&d.Grado<0.&&!d.Ajuste&&d.Frase>0&&d.Etapas[d.Frase-1].Modo==m)
        d.PH=FMath::Lerp(d.Etapas[d.Frase-1].PH,d.PasoActual().PH,d.Paso);
    if(Cristal(m)||m==TEXT("lipasa"))Estructura(d,e);
    else if(m==TEXT("organo")){
        const double u=k==TEXT("comienzo")?.58*f:.58+.42*f;
        AstraEstomago::anatomia(a,u,false,false);DeCamara(d,e,1.09);
    }else if(m==TEXT("reflujo")){
        const double u=k==TEXT("tejido")?.05+1.85*f:1.90+.99*f;
        AstraEstomago::anatomia(a,u,true,false);DeCamara(d,e,1.05);
    }else if(k==TEXT("sonda")){
        AstraEstomago::anatomia(a,.2+1.55*f,false,true);DeCamara(d,e,1.025);
    }else if(m==TEXT("bomba")){
        AstraEstomago::bomba(e,4.52+2.3*f,false,true);DeCamara(d,e,1.08);
    }else if(m==TEXT("pared")&&k!=TEXT("activacion")){
        const bool moco=k==TEXT("moco");
        AstraEstomago::glandula(e,moco?13.5:1.21,moco);DeCamara(d,e);
        if(k==TEXT("precursor")){
            const double u=FMath::SmoothStep(.03,.7,f);
            d.Vista.Centro=FMath::Lerp(d.Vista.Centro,FVector(-.62,0.,-2.65),u);
            d.Vista.R=FMath::Lerp(d.Vista.R,2.95,u);
        }
    }else Reaccion(d,e);
    a.Anatomia();
    for(int32 i=0;i<2;++i)e.Piel[i].Subir(a.Malla.Get(),i);
    d.Camara(a);
}
