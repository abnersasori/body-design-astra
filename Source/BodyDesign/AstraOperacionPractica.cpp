#include "AstraOperacionTinta.h"
#include "AstraClaseVinculo.h"

using OP=FAstraOperacion;
namespace AstraExperimento {
static constexpr int32 Inicio[]={0,14,18,27,32};
static constexpr int32 Fin[]={13,17,26,31,33};
static constexpr double Paso=1./60.;
static double Avance(const FAstraTexto& cap,double t,int i,double u=.15,double z=.85){
    if(i>=cap.Inicio.Num())return 0.;
    const double fin=i+1<cap.Inicio.Num()?cap.Inicio[i+1]:cap.Duracion;
    return FMath::SmoothStep(u,z,(t-cap.Inicio[i])/(fin-cap.Inicio[i]));
}
static OP::Variables Ejemplo(const FAstraTexto& cap,int grupo,double t){
    OP::Variables v;
    if(grupo==0)v.Tono=Avance(cap,t,7)*.5/.705;
    if(grupo==1)v.Nativa=FMath::Lerp(.15,1.,Avance(cap,t,14));
    if(grupo==2){
        v.Sistole=70.-20.*Avance(cap,t,20,.08,.63);
        v.Auricula=8.+6.*Avance(cap,t,24,.12,.59);
    }
    if(grupo==3)v.Venosa=6.+10.*Avance(cap,t,28,.08,.69);
    return v;
}
static FVector V(const OP::Medida& ciclo,double t){
    const auto m=ciclo.En(t);
    return FVector(m.QPuente/35.48412,m.QNativa/22.,m.QLecho/48.79);
}
// Integración con el mismo pulso que usa el panel. La tabla queda indexada
// por tiempo de ejemplo, de modo que saltar, volver o grabar dan la misma posición.
static void Trazadores(TArray<FVector>& tabla,const FAstraTexto& cap){
    tabla.SetNumZeroed(FMath::CeilToInt32(cap.Duracion/Paso)+3);
    for(int g=0;g<5;g++){
        const double inicio=cap.Inicio[Inicio[g]];
        const double fin=Fin[g]<33?cap.Inicio[Fin[g]]:cap.Duracion;
        int k=FMath::FloorToInt32(inicio/Paso);
        const int n=FMath::CeilToInt32(fin/Paso);
        OP::Variables v=Ejemplo(cap,g,inicio);
        auto anterior=AstraEnlaceFisiologico::Resolver(v);
        for(;k<n;k++){
            const double t=FMath::Max(inicio,k*Paso),d=FMath::Min(fin,(k+1)*Paso)-t;
            auto u=Ejemplo(cap,g,t+.5*d);
            if(u.Tono!=v.Tono||u.Nativa!=v.Nativa||u.Venosa!=v.Venosa)anterior=AstraEnlaceFisiologico::Resolver(u);
            v=u;
            FVector dp(0.);
            for(int j=0;j<5;j++)dp+=V(anterior.Ciclo,t-inicio+(j+.5)*d/5.)*(d/5.);
            tabla[k+1]=tabla[k]+dp;
        }
    }
}
static FVector En(const TArray<FVector>& tabla,double t){
    const double k=FMath::Clamp(t/Paso,0.,double(tabla.Num()-2));
    return FMath::Lerp(tabla[int(k)],tabla[int(k)+1],k-int(k));
}
}
void OP::PracticaLatido(A& a){
    const auto& c=a.Cap();
    const auto d=AstraClaseVinculo::En(a.Tiempo,c.Inicio.GetData(),c.Duracion);
    Frase=d.Frase;
    const int32 seleccionado=FocosLatido[Frase],foco=seleccionado==6?2:seleccionado;
    if(foco!=Enlace||CorteRed!=(seleccionado==6))Seleccionar(a,foco);
    CorteRed=seleccionado==6;FaltaRegistro=false;
    if(d.Guardado&&(!RedGuardada||Alterado.U.Perdida!=d.Previos.Perdida)){
        AstraOrganosEnRed::Resumen anterior;
        Alterado=AstraOrganosEnRed::Resolver(d.Previos,anterior);
    }
    RedGuardada=d.Guardado;EnRetorno=d.Regresa;
    Recalcular(d.Valores);
    Reloj=d.Reloj;Pulso=Reloj-.8*FMath::FloorToDouble(Reloj/.8);
    const auto p=Frase==35?
        AstraClaseVinculo::RegresoSonda(AstraOrganosEnRed::Resolver(d.Previos,ResultadoCiclo).Ciclo,Reloj,c.Inicio[35]-c.Inicio[31]):
        AstraClaseVinculo::Posicion(Vivo.Ciclo,Reloj);
    Viaje=FVector(p.injerto,p.nativa,p.distal);
}

bool OP::EnfasisLatido(int32 x,int32 y)const{
    if(Frase==7||Frase==30||Frase==35)return x==2;
    if(Frase==24)return x==0&&(y==0||y==3);
    if(Frase>=20&&Frase<=21)return (x==0&&y==0)||(x>0&&y==1);
    if(Frase==28)return y==3&&x>0;
    if(Frase==23||Frase==22)return (x==0&&!y)||(y==3&&x==1);
    switch(Enlace){
        case 0:return (y==0&&x>0)||(y==1&&x==1);
        case 1:return y==1&&x<2;
        case 2:return y==3;
        case 3:return y==4||(y==3&&x==1);
        case 4:return y==2||(!x&&!y);
        case 5:return y==1&&x>=1;
        default:return false;
    }
}
void OP::Practica(A& a){
    if(ClaseLatido){PracticaLatido(a);return;}
    namespace AE=AstraExperimento;
    const auto& c=a.Cap();
    Frase=0;while(Frase<32&&a.Tiempo>=c.Inicio[Frase+1])Frase++;
    const int grupo=Frase<14?0:Frase<18?1:Frase<27?2:Frase<32?3:4;
    const int siguiente=AE::Fin[grupo];
    if(PracticaPulso.IsEmpty())AE::Trazadores(PracticaPulso,c);
    const double tIni=c.Inicio[AE::Inicio[grupo]];
    const double tFin=siguiente==33?c.Duracion:c.Inicio[siguiente];
    const int foco=((Frase>=3&&Frase<=5)||(Frase==0&&a.Tiempo>=3.83))?5:Frase>=6&&Frase<12?1:Frase>=18&&Frase<23?2:Frase>=23&&Frase<26?3:Frase>=26&&Frase<31?4:0;
    if(Enlace!=foco)Seleccionar(a,foco);
    EnRetorno=false;RedGuardada=false;
    FaltaRegistro=(Frase==3&&AE::Avance(c,a.Tiempo,3)>.88)||Frase==4;
    if(Frase==siguiente){
        const double z=AE::Avance(c,a.Tiempo,Frase,.03,.57);
        Alterado=AstraEnlaceFisiologico::Resolver(AE::Ejemplo(c,grupo,tFin));
        Recalcular(AstraEnlaceFisiologico::Entre(Alterado.U,Comparacion.U,z));
        RedGuardada=z>=.999;
        EnRetorno=z>.001&&!RedGuardada;
        // Sólo los dos últimos ciclos. La corrección de las tres fases de
        // trazadores es inferior a media separación y termina en la marca inicial.
        const double periodo=AstraCircuitoPuente::Periodo;
        const double tramo=periodo+FMath::Fmod(tFin-tIni,periodo);
        Reloj=tramo*(1.-z);
        const double base=tFin-tramo;
        const FVector dif=AE::En(PracticaPulso,base)-AE::En(PracticaPulso,tIni);
        const auto fase=[](double d,double v){return std::remainder(d,.336/v);};
        Viaje=AE::En(PracticaPulso,base+Reloj)-AE::En(PracticaPulso,base)+
            (1.-z)*FVector(fase(dif.X,1.35),fase(dif.Y,1.12),fase(dif.Z,1.35));
    }else{
        Recalcular(AE::Ejemplo(c,grupo,a.Tiempo));
        Reloj=FMath::Max(0.,a.Tiempo-tIni);
        Viaje=AE::En(PracticaPulso,a.Tiempo)-AE::En(PracticaPulso,tIni);
    }
    Pulso=Reloj-.8*FMath::FloorToDouble(Reloj/.8);
}


bool OP::MandoPractica(A& a,const FString& c,double f){
    if(c==TEXT("op.red.pausa")){
        if(a.Tiempo>a.Cap().Duracion-.05){a.Pausa=false;a.MoverTiempo(0.);}
        else a.CambiarPausa();
    }else if(c==TEXT("op.red.volver"))a.MoverTiempo(0.);
    else if(c==TEXT("op.red.anterior")||c==TEXT("op.red.siguiente")){
        const int32 i=FMath::Clamp(Frase+(c==TEXT("op.red.siguiente")?1:-1),0,a.Cap().Inicio.Num()-1);
        a.MoverTiempo(a.Cap().Inicio[i]);
    }else if(c==TEXT("op.var.guia"))a.MoverTiempo(f*a.Cap().Duracion);
    else if(c==TEXT("op.red.tomar")){
        a.PararVoz();a.Pausa=true;Demostracion=false;EnRetorno=false;
        PruebaManual=true;MantenerEncuadre=!ClaseLatido&&Frase==0;VueltaRed=-1.;NotaRed=TEXT("Seguís en el mismo instante del ejemplo. Probá mover una variable o guardar esta referencia.");
        AntesDeVolver=FVector::ZeroVector;RelojRed=0.;RedPausa=true;
    }else if(c==TEXT("op.rotulos")||c==TEXT("op.centrar")||c==TEXT("zoom+")||c==TEXT("zoom-")||c.StartsWith(TEXT("op.pieza.")))return false;
    return true;
}
void OP::MostrarPractica(P& p){
    using namespace TintaPuente;
    auto& a=p.A;
    const auto& cap=a.Cap();
    const bool cine=Cine(p);
    const double x=PW+22.,y0=PY-.5*PH,y1=PY+.5*PH,w=An-PW-44.,t=y0+19.;
    const bool rev=EnRetorno||RedGuardada;
    const uint32 color=rev?ambar:agua;
    p.Caja(0.,0.,An,y0,tinta);
    p.Txt(22.,10.,TEXT("OPERACIÓN    /    LABORATORIO    /    CONEXIONES"),11.8,agua,true,PW-40.);
    const auto& titulos=ClaseLatido?TituloLatido:PistaTitulo;
    const auto& textos=ClaseLatido?TextoLatido:PistaTexto;
    p.Txt(22.,32.,titulos[Frase],21.2,papel,true,PW-40.);
    const FString clase=ClaseLatido?TEXT("LATIDO VINCULADO"):TEXT("EXPERIMENTO GUIADO");
    p.Txt(x,11.,clase+TEXT("    /    ")+Dig(Frase+1)+TEXT("    DE    ")+Dig(cap.Frases.Num()),11.7,color,true,w-200.);
    if(ClaseLatido){
        const auto& v=Vivo.U;
        p.Txt(x,34.,TEXT("Fuerza activa del modelo   ")+Num(100.*(1.-v.Perdida),0)+TEXT(" %     ·     Resistencia sistémica   × ")+Num(v.Carga,2)+TEXT("     ·     75 latidos/min"),12.7,gris,false,w);
    }else p.Txt(x,34.,TEXT("Modelo educativo   ·   75 latidos por minuto"),13.,gris,false,w);
    p.Txt(x+w-192.,11.,TEXT("ANATOMY    /    ASTRA"),11.,tenue,true,192.,2);
    Modelo(p);
    p.Caja(PW,y0,An-PW,PH,panel);p.Caja(PW,y0,1.,PH,surco);
    p.Caja(0.,y0-1.,An,1.,surco);
    Franja(p,x,t,w,ClaseLatido?TEXT("FRACCIÓN DE EYECCIÓN   ")+Num(Vivo.Eyeccion)+TEXT(" %"):FString(TEXT("ENTRADAS, CÁLCULOS Y RESULTADOS")),EnRetorno?TEXT("Rebobinando"):RedGuardada?TEXT("Frente al ensayo"):TEXT("Frente al inicio"),color);
    const double alto=PH-233.;
    EsquemaRed(p,x,t+45.,w,alto,true);
    const double yy=t+alto+55.;
    p.Txt(x,yy,TEXT("* Diferencia de presión aproximada. El filtrado requiere otros datos."),11.5,gris,false,w);
    Ficha(p,x,yy+32.,w,96.,titulos[Frase].ToUpper(),textos[Frase],color,cine?16.4:15.);
    p.Caja(0.,y1,An,Al-y1,tinta);p.Caja(0.,y1,An,1.,surco);
    const double tam=cine?17.:15.8,ancho=An-104.;
    const bool dos=p.Mide(cap.Frases[Frase],tam)>ancho-8.;
    p.Parrafo(52.,y1+(cine?(dos?13.:28.):(dos?9.:21.)),ancho,cap.Frases[Frase],tam,papel,2,true);
    const double pos=FMath::Clamp(a.Tiempo/cap.Duracion,0.,1.);
    if(cine){p.Caja(0.,Al-3.,An*pos,3.,color);return;}
    p.Txt(23.,Al-95.,Tiempo(a.Tiempo),12.,papel,true);
    p.Txt(An-88.,Al-95.,Tiempo(cap.Duracion),12.,gris,true,66.,2);
    Barra(p,95.,Al-83.,An-190.,TEXT("op.var.guia"),pos,color);
    for(double t0:cap.Inicio)if(t0>0.&&FMath::Abs(t0/cap.Duracion-pos)>.009)p.Caja(94.+(An-190.)*t0/cap.Duracion,Al-88.,2.,10.,gris);
    const double k=(An-44.-5.*9.)/6.;
    auto tecla=[&](int j,const FString& et,const FString& id,bool act=false,uint32 col=papel){
        p.Boton(22.+(k+9.)*j,Al-61.,k,43.,et,TEXT("op.red.")+id,act,12.4,col);
    };
    tecla(0,TEXT("Volver al paso     F5"),TEXT("cerrar"));
    tecla(1,TEXT("Frase anterior"),TEXT("anterior"));
    tecla(2,a.Pausa?TEXT("Continuar"):TEXT("Pausa"),TEXT("pausa"));
    tecla(3,TEXT("Frase siguiente"),TEXT("siguiente"));
    tecla(4,TEXT("Repetir    R"),TEXT("volver"),false,ambar);
    tecla(5,TEXT("Explorar este instante"),TEXT("tomar"),true);
}
