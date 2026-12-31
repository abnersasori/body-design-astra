#include "AstraOperacionTinta.h"
#include "AstraClaseVinculo.h"
#include "AstraRelacionesRed.h"
#include "AstraExplicarCifra.inl"
#include "HAL/PlatformApplicationMisc.h"
using OP=FAstraOperacion;
namespace OrganosConectados {
static const TCHAR* Nombres[]={TEXT("Dos vías"),TEXT("Calibre"),TEXT("Cuerpo"),TEXT("Pulmón"),TEXT("Riñón"),TEXT("Sensor")};
static const TCHAR* Preguntas[]={
    TEXT("¿Cuánta sangre aporta cada camino?"),TEXT("¿Qué cambia si se estrecha un tramo?"),
    TEXT("¿Cómo se relacionan un latido y el oxígeno disponible?"),
    TEXT("¿Qué presión sostiene el flujo por los pulmones?"),TEXT("¿Cómo cambia la diferencia de presión para el riñón?"),
    TEXT("¿Qué parte del caudal registra el sensor?")
};
static const TCHAR* Guias[]={
    TEXT("Modificá el origen o el paso por la arteria nativa. El sensor observa el injerto. La región recibe las dos contribuciones."),
    TEXT("Reducí el radio en el corte y seguí la conductancia de ese tramo. El caudal depende también del resto del circuito."),
    TEXT("Cambiá el volumen por latido. El gasto y el aporte de oxígeno se mueven juntos. El caudal de un solo injerto no fija el gasto."),
    TEXT("Compará la presión auricular y el volumen por latido. El cálculo toma el gasto medio como flujo pulmonar y mantiene fija la resistencia."),
    TEXT("Probá cambiar la presión arterial y la venosa por separado. Esta diferencia aproxima la perfusión. El filtrado renal requiere más datos."),
    TEXT("La sonda rodea el puente. Probá Perder señal y observá qué recuadro queda sin lectura. Tocá el total para volver a la unión.")
};
static const TCHAR* GuiasLatido[]={
    TEXT("Tocá el gasto y luego la suma regional. El corazón alimenta al injerto. En este modelo los cambios locales no vuelven al corazón."),
    TEXT("Probá otro radio. Cambia la resistencia del tramo. Fijate cuánto aporta la otra vía y cuánto llega a la región."),
    TEXT("Probá reducir la contractilidad. Compará cuánto sale por latido y cuánto oxígeno llega por minuto al conjunto del cuerpo."),
    TEXT("Mirá la aurícula izquierda y el flujo pulmonar. Si uno sube y el otro baja, observá cómo se combinan sus efectos."),
    TEXT("Seguí la presión de entrada y la de salida. El filtrado también depende del riñón y requiere otras mediciones."),
    TEXT("Tocá Perder señal y compará la lectura con los caudales calculados. Este sensor observa una sola vía.")
};
static const TCHAR* Citas[]={
    TEXT("https://pmc.ncbi.nlm.nih.gov/articles/PMC4958049/"),
    TEXT("https://www.ncbi.nlm.nih.gov/books/NBK538336/"),
    TEXT("https://pmc.ncbi.nlm.nih.gov/articles/PMC10816629/"),
    TEXT("https://pmc.ncbi.nlm.nih.gov/articles/PMC10566397/"),
    TEXT("https://doi.org/10.1111/jocs.16103"),
    TEXT("https://doi.org/10.1016/j.xjtc.2022.05.002")
};
}
void OP::Recalcular(const Variables& valor){
    Vivo=AstraOrganosEnRed::Resolver(valor,ResultadoCiclo);
}
void OP::ElegirCifra(A& a,int id){
    if(id<0||id>=AstraRelacionesRed::N||VueltaRed>=0.)return;
    const int destino=AstraRelacionesRed::Plano(id);
    // Conservar un acercamiento o un corte del usuario al leer otra magnitud
    // en el mismo órgano. La selección cambia de plano solo cuando hace falta.
    if(Enlace!=destino)Seleccionar(a,destino);
    CifraFija=id;
}
bool OP::TeclaCifra(A& a,FKey tecla){
    if(CifraFija>=0&&tecla==EKeys::Escape){CifraFija=-1;return true;}
    if(VueltaRed>=0.)return false;
    if(tecla==EKeys::Enter){
        if(CifraFija>=0)CifraFija=-1;
        else ElegirCifra(a,CifraBajoCursor>=0?CifraBajoCursor:0);
        return true;
    }
    const int dx=tecla==EKeys::Left?-1:tecla==EKeys::Right?1:0;
    const int dy=tecla==EKeys::Up?-1:tecla==EKeys::Down?1:0;
    if(!dx&&!dy)return false;
    const int actual=CifraFija>=0?CifraFija:CifraBajoCursor;
    ElegirCifra(a,AstraRelacionesRed::Desplazar(actual,dx,dy));
    return true;
}
void OP::Seleccionar(A& a,int32 indice){
    if(Enlace!=indice&&VueltaRed<0.)NotaRed.Reset();
    MantenerEncuadre=false;CorteRed=false;Enlace=FMath::Clamp(indice,0,5);NotasRed=false;Pieza=Parte=-1;Foco=0.;NombreParte.Reset();
    Acercar=a.Zoom=1.;a.Giro=0.;a.Elevacion=0.;a.UltimaCapa={-91};
}
void OP::IniciarRed(A& a){
    if(Enlace>=0||Portada()||(!Panel.IsEmpty()&&!EfectosActivos()))return;
    Alternativa=EstadoRed{};Regreso=Guardar(a);Panel.Reset();
    a.PararVoz();a.Pausa=true;
    RedPausa=false;MomentoVuelta=-1.;VueltaRed=-1.;RedGuardada=false;NotaRed.Reset();
    Variables v;
    if(Grafica()){
        v.Diferencia=Ajuste.Presion-v.Aorta;
        v.Nativa=Ajuste.Nativa;v.Directa=Ajuste.Puente;
    }
    if(Es(TEXT("rinon"))){v.Aorta=85.;v.Venosa=5.+13.*EstadoOrgano;}
    if(Es(TEXT("pulmon"))){v.Sistole=5000./75.;v.Auricula=8.+10.*EstadoOrgano;}
    if(Es(TEXT("aporte")))v.Sistole=70.-26.*EstadoOrgano;
    const bool calibre=Es(TEXT("espasmo"))||Es(TEXT("nitrato"))||N().Modelo==TEXT("tono");
    if(calibre){
        if(Es(TEXT("espasmo")))v.Tono=FMath::SmoothStep(0.,.5,U);
        else if(Es(TEXT("nitrato")))v.Tono=1.-FMath::SmoothStep(.2,.69,U);
        else v.Tono=Es(TEXT("distension"))?1.-U:1.;
    }
    if(!Manual)FaltaRegistro=Oculto;
    SenalAntes=FaltaRegistro;EnRetorno=false;
    Recalcular(v);Comparacion=Vivo;Alterado=Vivo;
    Seleccionar(a,calibre?1:Es(TEXT("sensor"))||Es(TEXT("registro"))?5:Es(TEXT("pulmon"))?3:Es(TEXT("rinon"))?4:Es(TEXT("aporte"))||Es(TEXT("cuerpo"))||Es(TEXT("vigilancia"))?2:0);
    RelojRed=Reloj;AntesDeVolver=Viaje;
}
void OP::SalirRed(A& a){
    if(ClaseAbdomen&&DesdeSala.Existe){RetornarLaboratorio(a);return;}
    const auto anterior=Regreso;
    if(ClaseAbdomen&&anterior.Id.IsEmpty()){Cambiar(a,TEXT("inicio"));return;}
    if(anterior.Id.IsEmpty()){Cambiar(a,TEXT("lectura"));return;}
    Enlace=-1;NotasRed=false;VueltaRed=-1.;CifraFija=CifraBajoCursor=-1;
    Restaurar(a,anterior);
}
void OP::Asignar(const FString& accion,double f){
    const double k=FMath::Clamp(f,0.,1.);
    auto v=Vivo.U;
    if(accion==TEXT("perdida")&&v.Acoplar)v.Perdida=.58*k;
    else if(accion==TEXT("carga")&&v.Acoplar)v.Carga=.86+.32*k;
    else if(accion==TEXT("media")&&!v.Acoplar)v.Aorta=60.+55.*k;
    else if(accion==TEXT("venosa"))v.Venosa=5.+13.*k;
    else if(accion==TEXT("radio"))v.Tono=1.-k;
    else if(accion==TEXT("sistole"))v.Sistole=44.+46.*k;
    else if(accion==TEXT("auricula"))v.Auricula=8.+10.*k;
    else if(accion==TEXT("diferencia"))v.Diferencia=30.-75.*k;
    else if(accion==TEXT("nativa"))v.Nativa=k;
    else if(accion==TEXT("directa"))v.Directa=k;
    else return;
    VueltaRed=-1.;NotaRed.Reset();RedGuardada=false;Recalcular(v);
}
bool OP::OrdenRed(A& a,const FString& c,double f){
    auto& o=*a.Operacion;
    if(o.ClaseAbdomen)return o.MandoAbdomen(a,c,f);
    if(!o.NotasRed&&c==TEXT("op.red.abdomen")){o.VisitarAbdomen(a);return true;}
    if(c==TEXT("op.volver")||c==TEXT("atras")||c==TEXT("op.red.cerrar")){
        if(o.NotasRed){o.NotasRed=false;o.NotaRed.Reset();}else o.SalirRed(a);
    }else if(o.Demostracion)return o.MandoPractica(a,c,f);
    else if(c==TEXT("op.red.info")){o.NotasRed=!o.NotasRed;o.NotaRed.Reset();}
    else if(c.StartsWith(TEXT("op.red.url."))){
        const int k=FCString::Atoi(*c.Mid(11));
        if(k>=0&&k<6){
            FPlatformApplicationMisc::ClipboardCopy(OrganosConectados::Citas[k]);
            o.NotaRed=TEXT("Enlace copiado");
        }
    }else if(o.NotasRed)return true;
    else if(c==TEXT("op.red.demo")){
        const bool vinculo=o.PruebaManual?o.ClaseLatido:o.Vivo.U.Acoplar&&a.Indice.Contains(TEXT("by_vinculo"));
        o.Derivar(a,vinculo?TEXT("bypass vinculo"):TEXT("bypass laboratorio"),o.PruebaManual?o.Frase:0);
    }else if(c==TEXT("op.red.corte")&&o.Vivo.U.Acoplar){
        const bool mostrar=!o.CorteRed;
        if(AstraRelacionesRed::Plano(o.CifraFija)!=2)o.CifraFija=-1;
        o.Seleccionar(a,2);o.CorteRed=mostrar;
    }
    else if(c==TEXT("op.red.soltar"))o.CifraFija=-1;
    else if(c.StartsWith(TEXT("op.red.cifra."))){
        const FString indice=c.Mid(13);
        if(!indice.IsEmpty()&&indice.IsNumeric()){
            const int elegido=FCString::Atoi(*indice);
            if(elegido==o.CifraFija)o.CifraFija=-1;
            else o.ElegirCifra(a,elegido);
        }
    }
    else if(c.StartsWith(TEXT("op.red.ver."))){o.CifraFija=-1;o.Seleccionar(a,FCString::Atoi(*c.Mid(11)));}
    else if(c.StartsWith(TEXT("op.var.")))o.Asignar(c.Mid(7),f);
    else if(c==TEXT("op.red.modo"))o.AlternarModo();
    else if(c==TEXT("op.red.pausa"))o.RedPausa=!o.RedPausa;
    else if(c==TEXT("op.red.guardar")){
        o.Comparacion=o.Vivo;o.RedGuardada=false;o.SenalAntes=o.FaltaRegistro;
        o.RelojRed=o.Reloj;o.AntesDeVolver=o.Viaje;o.VueltaRed=-1.;
        o.NotaRed=TEXT("Referencia guardada con la fase del latido, los trazadores y el estado del sensor.");
    }else if(c==TEXT("op.red.volver")){
        o.Previa=o.Vivo.U;o.Alterado=o.Vivo;o.VueltaRed=0.;o.TiempoVuelta=o.Reloj;o.Posicion=o.Viaje;
        o.NotaRed=TEXT("Rebobinando hasta la referencia guardada...");
    }else if(c==TEXT("op.red.senal")){
        o.FaltaRegistro=!o.FaltaRegistro;
        o.NotaRed=o.FaltaRegistro?TEXT("El sensor dejó de informar. El circuito sigue calculando las dos ramas."):TEXT("El sensor vuelve a informar. No cambiamos ninguna presión.");
    }else if(c==TEXT("op.red.base")){
        Variables v;v.Acoplar=o.Vivo.U.Acoplar;o.Recalcular(v);o.NotaRed.Reset();o.RedGuardada=false;o.FaltaRegistro=false;o.VueltaRed=-1.;
    }else if(c==TEXT("op.rotulos")||c==TEXT("op.centrar")||c==TEXT("zoom+")||c==TEXT("zoom-")||c.StartsWith(TEXT("op.pieza.")))return false;
    return true;
}
void OP::AvanzarRed(double dt){
    if(NotasRed)return;
    if(VueltaRed>=0.){
        VueltaRed=FMath::Min(1.,VueltaRed+dt/1.46);
        const double k=FMath::SmoothStep(0.,1.,VueltaRed);
        Recalcular(AstraEnlaceFisiologico::Entre(Previa,Comparacion.U,k));
        constexpr double periodo=AstraCircuitoPuente::Periodo;
        const double largo=TiempoVuelta-RelojRed;
        if(FMath::Abs(largo)>2.*periodo){
            const double tramo=std::copysign(periodo+std::fmod(std::abs(largo),periodo),largo);
            Reloj=RelojRed+tramo*(1.-k);
            const auto trayecto=[&](double t){
                const auto r=AstraClaseVinculo::Posicion(Alterado.Ciclo,t);
                return FVector(r.injerto,r.nativa,r.distal);
            };
            const FVector base=trayecto(RelojRed);
            const FVector desfase=Posicion-AntesDeVolver-(trayecto(RelojRed+tramo)-base);
            const auto resto=[](double d,double v){return std::remainder(d,.336/v);};
            Viaje=AntesDeVolver+(trayecto(Reloj)-base)+(1.-k)*
                FVector(resto(desfase.X,1.35),resto(desfase.Y,1.12),resto(desfase.Z,1.35));
        }else{
            Reloj=FMath::Lerp(TiempoVuelta,RelojRed,k);
            Viaje=FMath::Lerp(Posicion,AntesDeVolver,k);
        }
        if(VueltaRed>=1.){
            RedGuardada=true;VueltaRed=-1.;FaltaRegistro=SenalAntes;
            NotaRed=TEXT("Referencia recuperada. La columna de cambios compara con el ensayo que acabás de dejar.");
        }
    }else if(!RedPausa){
        const double t=Reloj;Reloj+=dt;
        // Integramos con signo y subpasos de como máximo 4 ms.
        const int32 partes=FMath::Max(1,FMath::CeilToInt32(dt/AstraCircuitoPuente::Paso));
        for(int i=0;i<partes;i++){
            const auto m=Vivo.Ciclo.En(t+dt*(i+.5)/partes);
            Viaje+=FVector(m.QPuente/35.48412,m.QNativa/22.,m.QLecho/48.79)*(dt/partes);
        }
    }
    Pulso=Reloj-.8*FMath::FloorToDouble(Reloj/.8);
}


void OP::EsquemaRed(P& p,double x,double y,double w,double h,bool cine){
    using namespace TintaPuente;
    const auto& hoy=Vivo;const auto& v=hoy.U;
    const auto& antes=RedGuardada?Alterado:Comparacion;
    const double columna=(w-91.)/3.,salto=columna+45.5,alto=h/5.,nodo=alto-8.;
    auto xx=[&](int k){return x+k*salto;};
    auto yy=[&](int k){return y+k*alto;};
    auto mitad=[&](int k){return yy(k)+nodo*.5;};
    namespace AR=AstraRelacionesRed;
    const auto& red=AR::Ver(v.Acoplar,FaltaRegistro);
    const int elegidoRed=cine||NotasRed||VueltaRed>=0.?-1:CifraFija>=0?CifraFija:AR::Celda(p.Cursor.X,p.Cursor.Y,x,y,w,h);
    auto hilo=[&](const AR::Arista& arco,int papelRuta){
        const bool reverso=arco.Fuente/5>arco.Destino/5;
        const double x0=xx(arco.Fuente/5)+(reverso?0.:columna),x1=xx(arco.Destino/5)+(reverso?columna:0.);
        const double a=mitad(arco.Fuente%5),b=mitad(arco.Destino%5),dir=reverso?-1.:1.;
        const bool apartar=elegidoRed>=0&&papelRuta==0;
        const uint32 normal=arco.Tinta==AR::Tono::Injerto?agua:arco.Tinta==AR::Tono::Sensor?ambar:azul;
        const uint32 color=apartar?0x253A4A:papelRuta<0?azul:papelRuta>0?agua:normal;
        const double c=FMath::Lerp(x0,x1,arco.Canal),t=apartar?1.:papelRuta?2.55:1.55;
        p.Linea2(x0,a,c,a,color,t,.95f);
        if(a!=b){
            p.Linea2(c,a,c,b,color,t,.95f);
            if(!apartar)Punto(p,c,a,color,papelRuta?3.1:2.7);
        }
        Flecha(p,V2(c,b),V2(x1-dir*3.,b),color,t,papelRuta?7.:5.8);
    };
    auto celda=[&](int ix,int iy,const FString& etiqueta,const FString& valor,uint32 col,int destino,double cambio=-9999.,int dec=1){
        const double l=xx(ix),t=yy(iy);
        const bool activar=destino>=0&&!cine;
        const bool elegido=Demostracion&&ClaseLatido?EnfasisLatido(ix,iy):Demostracion?
            (Frase<=2?((iy==0&&ix>0)||(iy==1&&ix==1)||(Frase==0&&ix==2&&iy==1)):
              Frase<=5?(ix==2&&iy==1)||(ix==1&&iy==1):
              Frase<12?(iy==1&&ix<2):Frase<17?(iy==0||(iy==1&&ix==1)):
              Frase<22?iy==3:Frase<26?iy==4:Frase<31?iy==2:Enlace==destino):Enlace==destino;
        const int vinculo=red.Relacion(elegidoRed,ix*5+iy);
        const bool resaltar=activar&&vinculo==2;
        const bool ajena=elegidoRed>=0&&!vinculo;
        if(elegidoRed>=0)col=ajena?tenue:resaltar?ambar:vinculo<0?azul:agua;
        const bool delta=cambio>-9990.&&FMath::Abs(cambio)>=.5*FMath::Pow(10.,-dec);
        const double espacio=delta?53.:0.;
        p.Caja(l,t,columna,nodo,ajena?0x0B1B28:resaltar?0x3B3026:vinculo<0?0x142D49:vinculo?0x103735:elegido?0x173748:0x102534);
        p.Caja(l,t,resaltar?4.:elegido&&!ajena?3.5:2.,nodo,col);
        if(resaltar||(elegido&&Demostracion)){
            p.Caja(l,t,columna,1.,col);p.Caja(l+columna-1.,t,1.,nodo,col);p.Caja(l,t+nodo-1.,columna,1.,col);
        }
        if(activar)p.Hit(l,t,columna,nodo,TEXT("op.red.cifra.")+FString::FromInt(ix*5+iy));
        p.Txt(l+11.,t+5.,etiqueta,cine?12.2:11.15,col,true,columna-20.);
        const double yValor=t+nodo*.49;
        p.Txt(l+11.,yValor,valor,cine?15.4:13.5,ajena?gris:papel,true,columna-20.-espacio);
        if(delta){
            const FString diferencia=(cambio<0.?TEXT(""):TEXT("+"))+Num(cambio,dec);
            p.Txt(l+columna-58.,yValor+1.,diferencia,12.,ambar,true,51.,2);
        }
    };
    // Un hilo representa el sentido de la lectura o del cálculo. Encima de la
    // trama se dibuja la ruta destacada. El dato no depende del puntero.
    for(int capa=0;capa<2;++capa)for(int k=0;k<red.Total;++k){
        const auto& arista=red.Pasos[k];
        const int papelRuta=elegidoRed<0?0:red.Ruta(elegidoRed,arista);
        if(arista.Auxiliar&&!papelRuta)continue;
        if((papelRuta!=0)==(capa==1))hilo(arista,papelRuta);
    }
    if(FaltaRegistro){
        const double cx=xx(2)-22.75,cy=mitad(1);
        p.Linea2(cx-4.,cy-4.,cx+4.,cy+4.,ambar,1.7);
        p.Linea2(cx-4.,cy+4.,cx+4.,cy-4.,ambar,1.7);
    }
    celda(0,0,TEXT("Arterial media"),Num(v.Aorta,v.Acoplar?1:0)+TEXT(" mmHg"),azul,0,v.Aorta-antes.U.Aorta);
    celda(0,1,TEXT("Radio local"),Num(hoy.Radio*100.)+TEXT(" %"),agua,1,(hoy.Radio-antes.Radio)*100.);
    celda(0,2,TEXT("Venosa central"),Num(v.Venosa)+TEXT(" mmHg"),azul,4,v.Venosa-antes.U.Venosa);
    celda(0,3,TEXT("Volumen por latido"),Num(v.Sistole)+TEXT(" mL"),azul,2,v.Sistole-antes.U.Sistole);
    celda(0,4,TEXT("Aurícula izquierda"),Num(v.Auricula)+TEXT(" mmHg"),azul,3,v.Auricula-antes.U.Auricula);
    celda(1,0,TEXT("Coronaria nativa"),Num(hoy.Ciclo.MediaNativa)+TEXT(" mL/min"),ambar,0,hoy.Ciclo.MediaNativa-antes.Ciclo.MediaNativa);
    celda(1,1,TEXT("Injerto"),Num(hoy.Ciclo.Media)+TEXT(" mL/min"),agua,0,hoy.Ciclo.Media-antes.Ciclo.Media);
    celda(1,2,TEXT("Entrada − salida"),Num(v.Aorta,v.Acoplar?1:0)+TEXT(" − ")+Num(v.Venosa),azul,4);
    celda(1,3,TEXT("Gasto cardíaco"),Num(hoy.Gasto,2)+TEXT(" L/min"),agua,2,hoy.Gasto-antes.Gasto,2);
    celda(1,4,TEXT("Salida y resistencia"),Num(v.Auricula)+TEXT(" mmHg · ")+Num(hoy.ResistenciaPulmonar,2)+TEXT(" UW"),azul,3);
    celda(2,0,TEXT("Total de la región"),Num(hoy.Ciclo.MediaLecho)+TEXT(" mL/min"),papel,0,hoy.Ciclo.MediaLecho-antes.Ciclo.MediaLecho);
    celda(2,1,TEXT("Sensor del injerto"),FaltaRegistro?FString(TEXT("Sin señal")):Num(hoy.Ciclo.Media)+TEXT(" mL/min"),ambar,5);
    celda(2,2,TEXT("Gradiente renal*"),Num(hoy.Gradiente)+TEXT(" mmHg"),agua,4,hoy.Gradiente-antes.Gradiente);
    celda(2,3,TEXT("Aporte de oxígeno"),Num(hoy.Aporte,0)+TEXT(" mL/min"),agua,2,hoy.Aporte-antes.Aporte,0);
    celda(2,4,TEXT("Media art. pulmonar"),Num(hoy.Pulmonar)+TEXT(" mmHg"),agua,3,hoy.Pulmonar-antes.Pulmonar);
}
void OP::Red(P& p,bool cine){
    const FVector2D cursorPrevio=p.Cursor;
    if(PunteroEnsayo.X>=0. && !cine)p.Cursor=PunteroEnsayo;
    using namespace TintaPuente;
    namespace OC=OrganosConectados;
    const double x=PW+23.,arriba=PY-PH*.5,abajo=PY+PH*.5,w=An-PW-46.,h=PH-32.;
    p.Caja(0.,0.,An,arriba,tinta);
    if(Prediccion.Activa()){
        static constexpr const TCHAR* preguntas[]={
            TEXT("¿Qué cambia cuando se pierde la señal?"),
            TEXT("¿Puede compensar la coronaria un injerto más estrecho?"),
            TEXT("¿Qué pasa si la otra vía deja pasar más sangre?"),
            TEXT("¿Cómo depende el aporte de oxígeno del latido?"),
            TEXT("¿La misma señal implica el mismo gasto cardíaco?"),
            TEXT("¿Cómo afecta la aurícula al circuito pulmonar?"),
            TEXT("¿Qué le pasa al riñón si aumenta la presión de salida?")
        };
        static_assert(UE_ARRAY_COUNT(preguntas)==AstraPrediccion::Cantidad);
        p.Txt(22.,10.,FString(TEXT("OPERACIÓN    /    PRÁCTICA    ·    "))+FString(OC::Nombres[Enlace]).ToUpper(),11.8,agua,true,PW-42.);
        p.Txt(22.,37.,preguntas[Prediccion.Caso],19.2,papel,true,PW-43.);
    }else{
        p.Txt(22.,10.,TEXT("OPERACIÓN    /    LABORATORIO   ·   ")+(PruebaManual?FString(TEXT("EL MAPA DE LAS CONEXIONES")):N().Nombre.ToUpper()),11.8,agua,true,PW-42.);
        p.Txt(22.,37.,CorteRed?TEXT("¿Qué fracción del volumen expulsa el ventrículo?"):OC::Preguntas[Enlace],19.2,papel,true,PW-43.);
    }
    p.Txt(x,11.,TEXT("ELEGÍ UN PLANO"),11.,gris,true,w-404.);
    if(!cine&&(VueltaRed<0.||Prediccion.Activa()))
        p.Boton(x+w-395.,4.,186.,29.,Prediccion.Activa()?TEXT("Salir de práctica    F8"):TEXT("Practicar    F8"),TEXT("op.experimento"),Prediccion.Activa(),11.9,ambar);
    if(!cine&&p.A.Indice.Contains(TEXT("by_abdomen")))
        p.Boton(x+w-201.,4.,201.,29.,TEXT("Abdomen y pulmón    F7"),TEXT("op.red.abdomen"),false,11.9,agua);
    else p.Txt(x+w-174.,11.,TEXT("ANATOMY    /    ASTRA"),10.8,tenue,true,174.,2);
    static constexpr int32 orden[]={0,5,1,2,3,4};
    const double tab=(w-30.)/6.;
    for(int i=0;i<6;i++){
        const int32 id=orden[i];
        p.Boton(x+i*(tab+6.),39.,tab,37.,OC::Nombres[id],TEXT("op.red.ver.")+FString::FromInt(id),id==Enlace,12.);
    }
    p.Caja(0.,arriba-1.,An,1.,surco);
    Modelo(p);
    p.Caja(PW,arriba,An-PW,PH,panel);
    p.Caja(PW,arriba,1.,PH,surco);
    const double yy=arriba+18.;
    CifraBajoCursor=cine||NotasRed||VueltaRed>=0.?-1:AstraRelacionesRed::Celda(p.Cursor.X,p.Cursor.Y,x,yy+43.,w,h-305.);
    const int fijada=cine||NotasRed||VueltaRed>=0.?-1:CifraFija;
    const int aLeer=fijada>=0?fijada:CifraBajoCursor;
    const bool explicar=aLeer>=0;
    const auto dato=LecturaDeCifra::Explicar(aLeer,Vivo,FaltaRegistro);
    if(explicar){
        p.Caja(x,yy+4.,4.,13.,azul);p.Txt(x+14.,yy,TEXT("Entradas"),11.8,azul,true,111.);
        p.Caja(x+119.,yy+4.,4.,13.,ambar);p.Txt(x+133.,yy,TEXT("Dato elegido"),11.8,ambar,true,141.);
        p.Caja(x+266.,yy+4.,4.,13.,agua);p.Txt(x+280.,yy,TEXT("Salidas"),11.8,agua,true,92.);
        if(fijada>=0)p.Boton(x+w-180.,yy-6.,180.,30.,TEXT("Soltar cifra    Esc"),TEXT("op.red.soltar"),false,11.8,ambar);
        else p.Txt(x+378.,yy,TEXT("Clic para fijar y ubicar"),11.3,gris,false,w-378.,2);
        p.Caja(x,yy+30.,w,1.,surco);
    }else Franja(p,x,yy,w,TEXT("SEÑALÁ UNA CIFRA   ·   CLIC PARA FIJAR"),RedGuardada?TEXT("Cambio frente al ensayo"):TEXT("Cambio frente al inicio"));
    EsquemaRed(p,x,yy+43.,w,h-305.,cine);
    const auto& v=Vivo.U;
    const double cY=abajo-259.;
    if(Prediccion.Activa())CuadernoPrediccion(p,x,cY,w);
    else{
    p.Txt(x,cY+1.,v.Acoplar?TEXT("* Gradiente estimado. Presiones calculadas por el circuito."):TEXT("* Diferencia de presiones. El filtrado requiere más datos."),11.3,gris,false,w-231.);
    p.Boton(x+w-220.,cY-7.,220.,32.,v.Acoplar?TEXT("Separar variables    F6"):TEXT("Vincular al latido    F6"),TEXT("op.red.modo"),v.Acoplar,12.,agua);
    p.Caja(x,cY+29.,w,1.,surco);
    const double sel=(w-32.)*.5;
    auto mando=[&](int est,const FString& nom,const FString& valor,const FString& id,double u){
        const double q=x+(est%2)*(sel+32.),t=cY+44.+(est/2)*52.;
        p.Txt(q,t,nom,11.75,papel,true,sel*.67);
        p.Txt(q+sel*.68,t,valor,11.35,agua,true,sel*.32,2);
        Barra(p,q+4.,t+31.,sel-8.,TEXT("op.var.")+id,u,agua);
    };
    if(v.Acoplar){
        mando(0,TEXT("Pérdida de contractilidad"),Num(v.Perdida*100.)+TEXT(" %"),TEXT("perdida"),v.Perdida/.58);
        mando(1,TEXT("Resistencia sistémica"),TEXT("× ")+Num(v.Carga,2),TEXT("carga"),(v.Carga-.86)/.32);
    }else{
        mando(0,TEXT("Presión arterial"),Num(v.Aorta,0)+TEXT(" mmHg"),TEXT("media"),(v.Aorta-60.)/55.);
        mando(1,TEXT("Presión venosa"),Num(v.Venosa)+TEXT(" mmHg"),TEXT("venosa"),(v.Venosa-5.)/13.);
    }
    mando(2,TEXT("Radio del tramo"),Num(Vivo.Radio*100.)+TEXT(" %"),TEXT("radio"),1.-v.Tono);
    mando(3,TEXT("Aorta menos origen"),Num(v.Aorta-Vivo.Rama.Presion)+TEXT(" mmHg"),TEXT("diferencia"),(30.-v.Diferencia)/75.);
    if(v.Acoplar){
        mando(4,TEXT("Conductancia nativa"),Num(v.Nativa,2),TEXT("nativa"),v.Nativa);
        mando(5,TEXT("Base del puente"),Num(v.Directa,2),TEXT("directa"),v.Directa);
        p.Caja(x,cY+201.,w,47.,pizarra);
        p.Boton(x+5.,cY+205.,w*.55-9.,39.,(CorteRed?FString(TEXT("Ver cuerpo")):FString(TEXT("Ver ventrículo")))+TEXT("     ·     Eyección   ")+Num(Vivo.Eyeccion)+TEXT(" %"),TEXT("op.red.corte"),CorteRed,12.7,agua);
        p.Txt(x+w*.55,cY+215.,TEXT("Caudal pulmonar     ")+Num(Vivo.FlujoPulmonar,2)+TEXT(" L/min"),13.,papel,true,w*.45-12.,2);
    }else{
    mando(4,TEXT("Volumen por latido"),Num(v.Sistole)+TEXT(" mL"),TEXT("sistole"),(v.Sistole-44.)/46.);
    mando(5,TEXT("Aurícula izquierda"),Num(v.Auricula)+TEXT(" mmHg"),TEXT("auricula"),(v.Auricula-8.)/10.);
    mando(6,TEXT("Conductancia nativa"),Num(v.Nativa,2),TEXT("nativa"),v.Nativa);
    mando(7,TEXT("Base del puente"),Num(v.Directa,2),TEXT("directa"),v.Directa);
    }
    }
    p.Caja(0.,abajo,An,Al-abajo,tinta);
    p.Caja(0.,abajo,An,1.,surco);
    const bool preguntaActiva=Prediccion.Etapa==AstraPrediccion::Fase::Pregunta;
    p.Txt(23.,abajo+12.,preguntaActiva?FString(TEXT("TU TURNO   /   ANTES DE VER EL RESULTADO")):explicar?dato.Variable.ToUpper():FString(TEXT("QUÉ OBSERVAR")),11.5,explicar?ambar:agua,true,PW-47.);
    const FString observar=CorteRed?FString(TEXT("La mitral comunica la aurícula con el ventrículo izquierdo. Al bajar la fuerza activa, compará la eyección y los mililitros por latido.")):v.Acoplar?FString(OC::GuiasLatido[Enlace]):FString(OC::Guias[Enlace]);
    p.Parrafo(23.,abajo+38.,PW-47.,preguntaActiva?FString(TEXT("Buscá la magnitud de la pregunta en el mapa. Elegí si va a bajar, mantenerse igual o subir. Después podés rebobinar y probar otra respuesta.")):explicar?dato.Significado:NotaRed.IsEmpty()?observar:NotaRed,explicar?13.1:13.8,papel,2);
    // Se muestran cifras redondeadas. Los valores proceden del mismo estado que
    // la escena y las flechas. No se alimenta el cálculo con números de pantalla.
    const auto conSigno=[](double n)->FString{
        if(n<-.005)return TEXT("(")+Num(n,2)+TEXT(")");
        return Num(n,2);
    };
    FString cuenta,lectura;
    if(Enlace==0){
        cuenta=Num(Vivo.Ciclo.MediaNativa,2)+TEXT(" + ")+conSigno(Vivo.Ciclo.Media)+TEXT(" ≈ ")+Num(Vivo.Ciclo.MediaLecho,2)+TEXT(" mL/min");
        lectura=TEXT("Vía original + puente. Una cifra negativa indica retorno.");
    }else if(Enlace==1){
        cuenta=TEXT("Tramo     (")+Num(Vivo.Radio*100.)+TEXT(" %)⁴ ≈ ")+Num(100.*Vivo.ConductanciaLocal,2)+TEXT(" %   de su conductancia inicial");
        lectura=TEXT("Puente completo al ")+Num(100.*Vivo.Rama.Puente)+TEXT(" % de la base por el radio y las demás resistencias.");
    }else if(Enlace==2){
        cuenta=Num(v.Sistole)+TEXT(" mL × 75/min ÷ 1000 ≈ ")+Num(Vivo.Gasto,2)+TEXT(" L/min");
        lectura=TEXT("Cada litro lleva ")+Num(10.*AstraEnlaceFisiologico::Contenido)+TEXT(" mL de oxígeno. Entrega total ≈ ")+Num(Vivo.Aporte,0)+TEXT(" mL/min.");
    }else if(Enlace==3){
        const double flujo=v.Acoplar?Vivo.FlujoPulmonar:Vivo.Gasto;
        cuenta=v.Acoplar?TEXT("(")+Num(Vivo.Pulmonar,2)+TEXT(" − ")+Num(v.Auricula,2)+TEXT(") ÷ ")+Num(flujo,2)+TEXT(" ≈ ")+Num(Vivo.ResistenciaPulmonar,2)+TEXT(" UW"):
            Num(v.Auricula,2)+TEXT(" + ")+Num(flujo,2)+TEXT(" × ")+Num(Vivo.ResistenciaPulmonar,2)+TEXT(" ≈ ")+Num(Vivo.Pulmonar,2)+TEXT(" mmHg");
        lectura=v.Acoplar?TEXT("(Media pulmonar − aurícula) ÷ caudal pulmonar. Así estimamos la resistencia."):TEXT("Aurícula + flujo × resistencia. Acá fijamos la resistencia pulmonar.");
    }else if(Enlace==4){
        cuenta=Num(v.Aorta,2)+TEXT(" − ")+Num(v.Venosa,2)+TEXT(" ≈ ")+Num(Vivo.Gradiente,2)+TEXT(" mmHg");
        lectura=TEXT("Usamos la presión venosa central para aproximar la salida renal.");
    }else{
        cuenta=FaltaRegistro?FString(TEXT("Sin registro   ·   Caudal medido desconocido")):FString(TEXT("Lectura simulada del puente     "))+Num(Vivo.Ciclo.Media,2)+TEXT(" mL/min");
        lectura=TEXT("El modelo calcula ")+Num(Vivo.Ciclo.MediaLecho,2)+TEXT(" mL/min al sumar las dos vías.");
    }
    if(CorteRed){
        cuenta=TEXT("Fracción de eyección ≈ ")+Num(v.Sistole)+TEXT(" / ")+Num(100.*v.Sistole/FMath::Max(1.,Vivo.Eyeccion))+TEXT(" ≈ ")+Num(Vivo.Eyeccion)+TEXT(" %");
        lectura=TEXT("Volumen expulsado / volumen inicial. La forma ilustra el cálculo.");
    }
    if(explicar){cuenta=dato.Cuenta;lectura=dato.Alcance;}
    if(preguntaActiva){
        cuenta=Prediccion.D.Inicial.Acoplar?TEXT("Los vasos y el corazón están vinculados."):TEXT("Una variable cambia. Las demás entradas se mantienen.");
        lectura=TEXT("Cada práctica usa su propia referencia. Los valores son ilustrativos.");
    }
    p.Txt(x,abajo+12.,preguntaActiva?TEXT("CONDICIONES DEL ENSAYO    /    SIMULACIÓN"):fijada>=0?TEXT("CIFRA FIJA    /    FLECHAS PARA EXPLORAR    ·    SIMULACIÓN"):explicar?TEXT("LECTURA DEL VALOR    /    SIMULACIÓN"):v.Acoplar?TEXT("CIRCULACIÓN VINCULADA    /    DEL CORAZÓN AL INJERTO"):TEXT("VARIABLES INDEPENDIENTES    /    CÁLCULO EN VIVO"),11.5,explicar?agua:ambar,true,w);
    p.Txt(x,abajo+35.,cuenta,14.,papel,true,w);
    p.Txt(x,abajo+59.,lectura,12.75,gris,false,w);
    if(Prediccion.Activa())BotonesPrediccion(p);
    else{
    const double k=(An-44.-7.*8.)/8.;
    auto tecla=[&](int j,const FString& et,const FString& id,bool act=false,uint32 col=papel){
        p.Boton(22.+(k+8.)*j,Al-61.,k,43.,et,TEXT("op.red.")+id,act,12.1,col);
    };
    tecla(0,TEXT("Volver al paso   F5"),TEXT("cerrar"),true);
    tecla(1,RedPausa?TEXT("Continuar"):TEXT("Pausar latido"),TEXT("pausa"));
    tecla(2,TEXT("Guardar referencia"),TEXT("guardar"));
    tecla(3,TEXT("Rebobinar    R"),TEXT("volver"),false,ambar);
    tecla(4,FaltaRegistro?TEXT("Recuperar señal"):TEXT("Perder señal"),TEXT("senal"));
    tecla(5,TEXT("Valores iniciales"),TEXT("base"));
    tecla(6,TEXT("Supuestos y fuentes"),TEXT("info"),false,azul);
    if(p.A.Indice.Contains(TEXT("by_laboratorio")))tecla(7,PruebaManual?TEXT("Volver al ejemplo"):v.Acoplar?TEXT("Ejemplo con latido"):TEXT("Ejemplo narrado"),TEXT("demo"),false,agua);
    }
    if(NotasRed)FundamentoRed(p);
    p.Cursor=cursorPrevio;
}


void OP::FundamentoRed(P& p){
    using namespace TintaPuente;
    p.A.Areas.Reset();
    p.Caja(0.,0.,p.W,p.H,0x020910,.9f);
    p.Hit(0.,0.,p.W,p.H,TEXT("op.red.info"));
    const double ancho=FMath::Min(p.W-120.,1330.),x=(p.W-ancho)*.5,y=(p.H-794.)*.5;
    const double l=x+32.,w=ancho-64.;
    p.Caja(x,y,ancho,794.,panel);p.Hit(x,y,ancho,794.,TEXT("op.nada"));
    p.Caja(x,y,ancho,3.,agua);
    p.Txt(l,y+20.,TEXT("LABORATORIO    /    LÍMITES DE LA SIMULACIÓN"),12.,agua,true,w-220.);
    p.Txt(l,y+44.,TEXT("Qué calculamos y qué se midió en personas"),23.,papel,true,w-220.);
    p.Boton(l+w-170.,y+25.,170.,44.,TEXT("Volver     Esc"),TEXT("op.red.info"),true,13.);
    const TCHAR* titulos[]={
        TEXT("El radio y el caudal"),TEXT("Oxígeno disponible en un minuto"),
        TEXT("Presión en el circuito pulmonar"),TEXT("Diferencia de presión y riñón"),
        TEXT("Ajuste a 50 personas"),TEXT("Otra muestra de 212 injertos")
    };
    const TCHAR* fuente[]={
        TEXT("Hemodinámica   /   Poiseuille"),TEXT("Fisiología del transporte de oxígeno"),
        TEXT("Resistencia vascular pulmonar"),TEXT("Estudio de cirugía cardíaca"),
        TEXT("Halfwerk y cols.   /   tabla 2"),TEXT("Registro REQUEST   /   tabla 3")
    };
    const TCHAR* cuerpo[]={
        TEXT("En un tubo rígido con flujo laminar estable, la conductancia depende del radio a la cuarta potencia. Aquí ese tramo aporta el 10 % de la resistencia inicial del puente. Es un supuesto para explorar el efecto del calibre."),
        TEXT("El gasto es el volumen por latido multiplicado por 75 latidos por minuto. Cada decilitro lleva 19,73 mL de O₂ con hemoglobina de 15 g/dL, saturación de 96,7 % y presión arterial de O₂ de 94 mmHg. Son valores de ejemplo."),
        TEXT("Suponemos el mismo gasto medio en ambos lados del corazón. Por cada litro por minuto, la resistencia elegida añade 1,5 mmHg a la presión auricular izquierda. La gráfica no calcula edema ni diagnostica hipertensión."),
        TEXT("Restamos la presión venosa central de la presión arterial media. Es una aproximación. Se necesitan otras mediciones para hablar de flujo renal, filtración o lesión. Las líneas hacia el riñón representan presiones compartidas."),
        TEXT("Un ensayo aparte ajustó dos resistencias a las medianas de flujo. Con la vía nativa abierta dio 20 mL/min y con oclusión temporal dio 30. Subestimó la pulsatilidad en ambos estados. Acá usamos el circuito original."),
        TEXT("En injertos simples sin bomba, la mediana fue 26 mL/min y el índice de pulsatilidad fue 2,4. En el ensayo ajustado obtuvimos 20 y 1,39. Ese desacuerdo limita el uso del modelo a la enseñanza.")
    };
    const double b=(w-24.)*.5;
    for(int i=0;i<6;i++){
        const double a=l+(i%2)*(b+24.),t=y+99.+(i/2)*196.;
        const uint32 color=i>=4?ambar:agua;
        p.Caja(a,t,b,181.,0x0D1D2D);
        p.Caja(a,t,3.,181.,color);
        p.Txt(a+19.,t+13.,titulos[i],16.,papel,true,b-35.);
        const TCHAR* info=cuerpo[i];
        if(Vivo.U.Acoplar&&i==2)info=TEXT("El modelo de ocho compartimentos resuelve las presiones en cada latido. La resistencia pulmonar efectiva se calcula a partir de esas presiones y el flujo. Los valores son de simulación.");
        if(Vivo.U.Acoplar&&i==3)info=TEXT("Usamos la media del compartimento de venas cavas como aproximación de salida. Su diferencia con la presión aórtica media no equivale al flujo por el riñón ni al filtrado.");
        p.Parrafo(a+19.,t+44.,b-35.,info,12.6,gris,4);
        p.Txt(a+19.,t+139.,fuente[i],11.55,color,true,b-177.);
        p.Boton(a+b-151.,t+128.,135.,36.,TEXT("Copiar enlace"),TEXT("op.red.url.")+FString::FromInt(i),false,12.);
    }
    p.Txt(l,y+694.,Vivo.U.Acoplar?TEXT("La contractilidad escala el componente activo del ventrículo izquierdo. La resistencia modifica la poscarga sistémica."):TEXT("El sensor observa una rama. La presión, el volumen por latido y el estado de la señal se controlan por separado."),14.,papel,true,w);
    p.Txt(l,y+730.,TEXT("Simulación educativa con unidades físicas. Los resultados no sirven para decidir una intervención en un paciente."),12.8,ambar,false,w-200.);
    p.Txt(l+w-192.,y+730.,NotaRed==TEXT("Enlace copiado")?NotaRed:FString(),12.,agua,true,190.,2);
}


void OP::AlternarModo(){
    if(VueltaRed>=0.)AvanzarRed(1.51);
    EstadoRed anterior=Alternativa;
    Alternativa={Vivo.U,Comparacion.U,Alterado.U,Reloj,RelojRed,Viaje,AntesDeVolver,RedGuardada,FaltaRegistro,SenalAntes,true,CorteRed};
    if(!anterior.Existe){
        anterior.U.Acoplar=!Vivo.U.Acoplar;anterior.Copia=anterior.Anterior=anterior.U;
        anterior.Tiempo=anterior.Marca=Reloj;
        anterior.Viaje=anterior.Guardado=Viaje;
    }
    Comparacion=AstraOrganosEnRed::Resolver(anterior.Copia,ResultadoCiclo);
    Alterado=AstraOrganosEnRed::Resolver(anterior.Anterior,ResultadoCiclo);
    Recalcular(anterior.U);
    Reloj=anterior.Tiempo;RelojRed=anterior.Marca;Viaje=anterior.Viaje;AntesDeVolver=anterior.Guardado;
    CorteRed=Enlace==2&&anterior.Corte&&Vivo.U.Acoplar;
    RedGuardada=anterior.Comparando;FaltaRegistro=anterior.Sinal;SenalAntes=anterior.Antes;VueltaRed=-1.;
    NotaRed=Vivo.U.Acoplar?TEXT("El ventrículo y los vasos calculan ahora las presiones y el volumen por latido. Probá reducir la contracción."):TEXT("Volviste al ensayo de variables independientes. Se conserva tu referencia en cada modo.");
}
