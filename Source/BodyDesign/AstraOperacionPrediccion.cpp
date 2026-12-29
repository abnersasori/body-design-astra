#include "AstraOperacionTinta.h"
#include "AstraRutasPractica.h"

using OP=FAstraOperacion;
namespace APred=AstraPrediccion;
using FPasoP=APred::Fase;

void OP::ConfigurarPrediccion(A& a,int indice){
    if(indice<0||indice>=APred::Cantidad)return;
    if(!Prediccion.Activa()){
        auto& d=DesdePrediccion;
        d={};d.Existe=true;d.Plano=Enlace;d.Fijada=CifraFija;
        d.Mantener=MantenerEncuadre;d.Quieto=RedPausa;d.Encuadre=Guardar(a);
        d.Mandos=Previa;d.Otra=Alternativa;d.Leyenda=NotaRed;
        d.Inicio=Posicion;d.Desde=TiempoVuelta;d.Vuelta=VueltaRed;
        d.Actual={Vivo.U,Comparacion.U,Alterado.U,Reloj,RelojRed,Viaje,AntesDeVolver,RedGuardada,FaltaRegistro,SenalAntes,true,CorteRed};
    }
    Prediccion.Empezar(indice);
    RedPausa=false;VueltaRed=-1.;RedGuardada=false;FaltaRegistro=SenalAntes=false;
    Recalcular(Prediccion.D.Inicial);
    Alterado=Comparacion=Vivo;Reloj=RelojRed=0.;
    Viaje=AntesDeVolver=FVector::ZeroVector;
    Seleccionar(a,AstraRelacionesRed::Plano(Prediccion.D.Celda));
    CifraBajoCursor=-1;CifraFija=Prediccion.D.Celda;
    CorteRed=indice==3;NotaRed.Reset();
}
void OP::SalirPrediccion(A& a){
    if(!Prediccion.Activa()||!DesdePrediccion.Existe)return;
    const auto& d=DesdePrediccion;
    const auto& v=d.Actual;
    Seleccionar(a,d.Plano);CifraFija=d.Fijada;CifraBajoCursor=-1;CorteRed=v.Corte;
    MantenerEncuadre=d.Mantener;RedPausa=d.Quieto;Previa=d.Mandos;
    Posicion=d.Inicio;TiempoVuelta=d.Desde;VueltaRed=d.Vuelta;
    Alternativa=d.Otra;NotaRed=d.Leyenda;RedGuardada=v.Comparando;
    FaltaRegistro=v.Sinal;SenalAntes=v.Antes;
    Comparacion=AstraOrganosEnRed::Resolver(v.Copia,ResultadoCiclo);
    Alterado=AstraOrganosEnRed::Resolver(v.Anterior,ResultadoCiclo);
    Recalcular(v.U);Reloj=v.Tiempo;RelojRed=v.Marca;Viaje=v.Viaje;AntesDeVolver=v.Guardado;
    const auto& r=d.Encuadre;
    a.Giro=r.Giro;a.Elevacion=r.Elev;a.Zoom=r.Zoom;Acercar=r.Zoom;
    Pieza=r.Pieza;FocoCM=r.Posicion;Foco=Pieza>=0?1.:0.;Parte=r.Parte;NombreParte=r.NombrePieza;
    Prediccion={};DesdePrediccion={};
}
bool OP::MandarPrediccion(A& a,const FString& accion,double valor){
    auto& m=Prediccion;
    if(NotasRed)return false;
    if(accion==TEXT("op.experimento")){
        if(m.Activa())SalirPrediccion(a);
        else if(VueltaRed<0.)ConfigurarPrediccion(a,0);
        return true;
    }
    if(!m.Activa())return false;
    if(accion==TEXT("op.volver")||accion==TEXT("atras")||accion==TEXT("op.red.cerrar")){
        SalirPrediccion(a);return true;
    }
    if(accion==TEXT("op.red.abdomen")){
        SalirPrediccion(a);VisitarAbdomen(a);return true;
    }
    if(accion==TEXT("op.probar.anterior")||accion==TEXT("op.probar.siguiente")){
        const int siguiente=m.Caso+(accion==TEXT("op.probar.anterior")?-1:1);
        ConfigurarPrediccion(a,(siguiente+APred::Cantidad)%APred::Cantidad);
        return true;
    }
    if(accion==TEXT("op.probar.foco")||accion==TEXT("op.probar.efecto")){
        const bool efecto=accion==TEXT("op.probar.efecto");
        if(m.Etapa==FPasoP::Retorno||(efecto&&m.Etapa!=FPasoP::Medido))return true;
        ElegirCifra(a,efecto?m.D.VerDesenlace:m.D.Celda);
        const bool verCorte=!efecto&&m.Caso==3;
        if(CorteRed!=verCorte){Seleccionar(a,Enlace);CorteRed=verCorte;}
        return true;
    }
    for(int i=0;i<3;++i){
        if(accion==FString::Printf(TEXT("op.probar.%d"),i)){
            if(m.Anticipar(i)){
                RedPausa=false;RedGuardada=false;
                RelojRed=Reloj;AntesDeVolver=Viaje;
                SenalAntes=FaltaRegistro;Comparacion=Vivo;
                ElegirCifra(a,m.D.Celda);CorteRed=m.Caso==3;
            }
            return true;
        }
    }
    if(accion==TEXT("op.red.volver")){
        if(m.Rebobinar()){
            OrdenRed(a,accion,valor);RedPausa=false;
        }
        return true;
    }
    // Una pregunta se refiere a una sola modificación. Los mandos libres
    // se conservan fuera del ejercicio, incluso si se llega con un atajo.
    if(accion.StartsWith(TEXT("op.var."))||accion==TEXT("op.red.modo")||
       accion==TEXT("op.red.guardar")||accion==TEXT("op.red.base")||
       accion==TEXT("op.red.senal")||accion==TEXT("op.red.demo"))return true;
    if(m.Etapa==FPasoP::Retorno&&accion==TEXT("op.red.pausa"))return true;
    return false;
}
void OP::AnimarPrediccion(double dt){
    auto& m=Prediccion;
    if(NotasRed)return;
    if(!RedPausa&&m.Avanzar(dt)){
        Recalcular(m.Mandos());FaltaRegistro=m.Desconectada();
    }
    AvanzarRed(dt);
    if(m.Etapa==FPasoP::Retorno&&VueltaRed<0.){
        m.Recuperar();NotaRed.Reset();RedGuardada=false;
        Recalcular(m.D.Inicial);Alterado=Comparacion=Vivo;
        CifraFija=AstraRelacionesRed::Plano(m.D.Celda)==Enlace?m.D.Celda:-1;
    }
}



namespace TarjetasPrediccion {
struct Pregunta {
    const TCHAR* Titulo;
    const TCHAR* Accion;
    const TCHAR* Variable;
    const TCHAR* Unidad;
    const TCHAR* Motivo;
};
constexpr Pregunta Casos[]{
    {TEXT("La señal del sensor"),TEXT("Se interrumpe el registro de la sonda. El circuito conserva la misma forma y las mismas presiones."),
     TEXT("el caudal calculado del injerto"),TEXT("mL/min"),
     TEXT("La sonda queda sin señal y la sangre sigue pasando. Un valor ausente no permite decir si el flujo es alto, bajo o nulo.")},
    {TEXT("Un estrechamiento local"),TEXT("Reducimos a la mitad el radio de un tramo corto del injerto. La arteria original sigue abierta."),
     TEXT("el caudal total de la región"),TEXT("mL/min"),
     TEXT("La arteria original aporta más. En este ejemplo solo compensa parte de lo que se pierde por el puente.")},
    {TEXT("Un segundo camino"),TEXT("El calibre del injerto se conserva. Aumentamos la facilidad de paso por la arteria original."),
     TEXT("el caudal total de la región"),TEXT("mL/min"),
     TEXT("Pasa menos por el injerto, pero la arteria propia aporta más. La suma aumenta aunque la lectura de la sonda baje.")},
    {TEXT("El ventrículo pierde fuerza"),TEXT("Reducimos la contractilidad en el circuito. Seguimos a 75 latidos por minuto, con el mismo contenido de oxígeno por litro."),
     TEXT("el aporte de oxígeno por minuto"),TEXT("mL/min"),
     TEXT("En cada latido sale menos sangre. Al circular menos litros por minuto también cae la entrega de oxígeno. El consumo del tejido requeriría otros datos.")},
    {TEXT("El sensor vuelve a marcar cerca de 35"),TEXT("El ventrículo sigue debilitado. Aumentamos la resistencia de los vasos del cuerpo un 18 %. Compará con el instante previo."),
     TEXT("el gasto cardíaco"),TEXT("L/min"),
     TEXT("La nueva presión favorece al puente y al ventrículo le cuesta más eyectar. El sensor se acerca al valor del primer latido. El gasto sigue por debajo.")},
    {TEXT("La salida de la circulación pulmonar"),TEXT("Subimos de 8 a 14 mmHg la presión de la aurícula izquierda. En este ensayo mantenemos el mismo caudal y la misma resistencia."),
     TEXT("la presión media de la arteria pulmonar"),TEXT("mmHg"),
     TEXT("Para conservar esa diferencia de presión, la entrada también sube 6 mmHg. En el modo vinculado, el caudal y la resistencia pueden cambiar.")},
    {TEXT("La salida del riñón"),TEXT("La presión venosa sube de 6 a 16 mmHg. La presión arterial media se mantiene en 95 mmHg."),
     TEXT("el gradiente estimado para el riñón"),TEXT("mmHg"),
     TEXT("Restamos una presión de salida mayor a la misma presión de entrada. Para conocer el filtrado faltan otras observaciones.")}
};
static_assert(sizeof(Casos)/sizeof(Casos[0])==APred::Cantidad);
static const TCHAR* Cambio(int k){return k==0?TEXT("Baja"):k==1?TEXT("Se mantiene"):TEXT("Sube");}
}
void OP::CuadernoPrediccion(P& p,double x,double y,double ancho){
    using namespace TintaPuente;
    const auto& m=Prediccion;
    const auto& ficha=TarjetasPrediccion::Casos[m.Caso];
    const auto& d=m.D;
    const bool antes=m.Etapa==FPasoP::Pregunta;
    const bool vuelve=m.Etapa==FPasoP::Retorno;
    const bool leyendo=m.Etapa==FPasoP::Medido;
    const bool sinSensor=m.Caso==0;
    const FString inicio=Num(d.Lectura(Comparacion),d.Decimales),fin=Num(d.Lectura(Vivo),d.Decimales);
    const FString activo=TEXT("PRÁCTICA    ")+Dig(m.Caso+1)+TEXT(" / ")+Dig(APred::Cantidad);
    p.Caja(x,y-6.,ancho,2.,surco);
    p.Caja(x,y-6.,ancho*(m.Caso+1.)/APred::Cantidad,2.,agua);
    p.Txt(x,y+5.,activo,11.7,agua,true,147.);
    p.Txt(x+172.,y+2.,ficha.Titulo,15.,papel,true,ancho-174.);
    p.Parrafo(x,y+32.,ancho,ficha.Accion,13.1,gris,2);
    if(antes){
        p.Txt(x,y+88.,FString(TEXT("¿Qué pasa con "))+ficha.Variable+TEXT("?"),15.6,papel,true,ancho);
        p.Txt(x,y+119.,FString(TEXT("Valor de partida     "))+inicio+TEXT(" ")+ficha.Unidad,13.,agua,true,ancho);
        const double col=(ancho-18.)/3.;
        for(int i=0;i<3;i++){
            const auto rotulo=FString::FromInt(i+1)+TEXT("     ")+TarjetasPrediccion::Cambio(i);
            p.Boton(x+i*(col+9.),y+152.,col,49.,rotulo,FString::Printf(TEXT("op.probar.%d"),i),false,14.,papel);
        }
        p.Txt(x,y+218.,TEXT("Elegí una respuesta para ver el cambio. Tu ensayo anterior queda guardado."),12.,gris,false,ancho);
        return;
    }
    const FString elegida=TarjetasPrediccion::Cambio(static_cast<int>(m.Intento));
    const auto sentido=d.Direccion(Comparacion,Vivo);
    const uint32 color=m.Intento==sentido?agua:ambar;
    const double col=ancho*.54;
    p.Caja(x,y+81.,ancho,76.,pizarra);
    p.Caja(x,y+81.,3.,76.,leyendo?color:azul);
    p.Txt(x+13.,y+89.,FString(ficha.Variable).ToUpper(),11.5,gris,true,col-20.);
    p.Txt(x+13.,y+115.,inicio+TEXT("    →    ")+fin+TEXT(" ")+ficha.Unidad,16.4,papel,true,col-23.);
    p.Caja(x+col,y+92.,1.,52.,surco);
    p.Txt(x+col+14.,y+89.,TEXT("TU PREDICCIÓN     ·     ")+elegida.ToUpper(),11.5,gris,true,ancho-col-18.);
    FString respuesta=vuelve?TEXT("Recuperando el inicio"):RedPausa?TEXT("Cambio en pausa"):TEXT("Probando el cambio");
    if(leyendo)respuesta=FString(TarjetasPrediccion::Cambio(static_cast<int>(sentido)))+(m.Intento==sentido?TEXT("   ·   Coincide"):TEXT("   ·   Revisá el resultado"));
    p.Txt(x+col+14.,y+115.,respuesta,14.,leyendo?color:azul,true,ancho-col-20.);
    if(!leyendo){
        const double parte=vuelve?1.-FMath::Clamp(VueltaRed,0.,1.):m.Fraccion;
        p.Caja(x,y+157.,ancho*parte,2.,azul);
    }
    const FString razon=leyendo?ficha.Motivo:vuelve?TEXT("Volvemos a la misma fase del latido y al mismo estado de la señal."):
        TEXT("Seguí el cambio en las flechas. El tiempo de la animación permite comparar estados y no representa una duración clínica.");
    p.Parrafo(x,y+168.,ancho,razon,12.7,papel,2);
    const FString estado=sinSensor&&FaltaRegistro?FString(TEXT("Sin señal")):Num(Vivo.Ciclo.Media)+TEXT(" mL/min");
    FString pie=TEXT("Sensor    ")+estado;
    if(m.Caso==1||m.Caso==2)pie+=TEXT("     ·     Nativa    ")+Num(Vivo.Ciclo.MediaNativa)+TEXT(" mL/min");
    else if(m.Caso==3||m.Caso==4)pie+=TEXT("     ·     Gasto    ")+Num(Vivo.Gasto,2)+TEXT(" L/min");
    else if(m.Caso==5)pie=TEXT("Aurícula    ")+Num(Vivo.U.Auricula)+TEXT(" mmHg     ·     Resistencia    ")+Num(Vivo.ResistenciaPulmonar,2)+TEXT(" UW");
    else if(m.Caso==6)pie=TEXT("Entrada    ")+Num(Vivo.U.Aorta)+TEXT(" mmHg     ·     Salida    ")+Num(Vivo.U.Venosa)+TEXT(" mmHg");
    if(leyendo)pie+=TEXT("     ·     R para repetir");
    p.Txt(x,y+222.,pie,12.35,agua,true,ancho);
}
void OP::BotonesPrediccion(P& p){
    using namespace TintaPuente;
    const auto etapa=Prediccion.Etapa;
    const bool volver=etapa==FPasoP::Retorno;
    const double k=(An-44.-7.*8.)/8.;
    auto tecla=[&](int j,const FString& et,const FString& id,bool marcar=false,uint32 col=papel,bool habilitar=true){
        const double x=22.+(k+8.)*j;
        if(habilitar)p.Boton(x,Al-61.,k,43.,et,TEXT("op.")+id,marcar,12.4,col);
        else p.Txt(x,Al-49.,et,12.4,tenue,true,k,1);
    };
    tecla(0,TEXT("Volver al ensayo    F8"),TEXT("experimento"));
    tecla(1,TEXT("Práctica anterior"),TEXT("probar.anterior"));
    tecla(2,RedPausa?TEXT("Continuar"):TEXT("Pausar"),TEXT("red.pausa"),false,papel,!volver);
    tecla(3,TEXT("Ver origen"),TEXT("probar.foco"),false,azul,!volver);
    tecla(4,TEXT("Ver resultado"),TEXT("probar.efecto"),false,agua,!volver&&etapa==FPasoP::Medido);
    tecla(5,volver?TEXT("Rebobinando"):TEXT("Rebobinar   R"),TEXT("red.volver"),false,ambar,!volver&&etapa!=FPasoP::Pregunta);
    tecla(6,TEXT("Supuestos y fuentes"),TEXT("red.info"),false,azul);
    tecla(7,Prediccion.Caso+1==APred::Cantidad?TEXT("Primera práctica"):TEXT("Siguiente práctica"),TEXT("probar.siguiente"),true);
}


int OP::PracticaDe(const FAstraResultadoCardio& r){
    namespace Rutas=AstraRutasPractica;
    const auto& c=r.Comando;
    if(c==TEXT("bypass laboratorio"))return Rutas::Buscar(Rutas::Serie::Laboratorio,r.FraseOperacion);
    if(c==TEXT("bypass vinculo"))return Rutas::Buscar(Rutas::Serie::Vinculo,r.FraseOperacion);
    if(c==TEXT("bypass abdomen"))return Rutas::Buscar(Rutas::Serie::Abdomen,r.FraseOperacion);
    if(c==TEXT("bypass sensor")||c==TEXT("bypass registro"))return 1;
    if(c==TEXT("bypass resistencia"))return 2;
    if(c==TEXT("bypass competencia")||c==TEXT("bypass dos_vias"))return 3;
    if(c==TEXT("bypass aporte"))return 4;
    if(c==TEXT("bypass lectura"))return 5;
    if(c==TEXT("bypass pulmon"))return 6;
    if(c==TEXT("bypass rinon"))return 7;
    return 0;
}
const TCHAR* OP::NombrePractica(int numero){
    static const TCHAR* nombres[]={TEXT(""),TEXT("La señal"),TEXT("El calibre"),TEXT("Dos vías"),
        TEXT("Oxígeno"),TEXT("El gasto"),TEXT("El pulmón"),TEXT("El riñón"),TEXT("Resistencia"),TEXT("Expansión")};
    static_assert(sizeof(nombres)/sizeof(nombres[0])==AstraRutasPractica::Total+1);
    return numero>0&&numero<=AstraRutasPractica::Total?nombres[numero]:TEXT("");
}
bool OP::AbrirPractica(A& a,int numero){
    if(numero<=0||numero>AstraRutasPractica::Total)return false;
    if(numero>APred::Cantidad){
        if(!a.Indice.Contains(TEXT("by_abdomen")))return false;
        if(!Activa(a)||!ClaseAbdomen){
            if(Activa(a)&&Enlace>=0){
                if(Prediccion.Activa())SalirPrediccion(a);
                VisitarAbdomen(a);
            }else Derivar(a,TEXT("bypass abdomen"),numero==8?17:20);
            if(!ClaseAbdomen)return false;
            ProcesarAbdomen(a,0.);
        }
        if(Abdomen.Fuentes)MandoAbdomen(a,TEXT("op.gas.fuentes"),0.);
        if(!Meseta.Activa())PreguntarEnAbdomen(a,TEXT("op.meseta"));
        if(Meseta.Caso!=numero-8)PreguntarEnAbdomen(a,TEXT("op.meseta.otra"));
        else PreguntarEnAbdomen(a,TEXT("op.meseta.repetir"));
        return Meseta.Activa();
    }
    if(!Activa(a)||Enlace<0||Demostracion||ClaseAbdomen){
        const bool guardar=Activa(a)&&Enlace<0;
        const Registro entrada=guardar?Guardar(a):Registro{};
        Cambiar(a,TEXT("lectura"));IniciarRed(a);
        if(guardar)Regreso=entrada;
    }
    if(Enlace<0)return false;
    NotasRed=false;ConfigurarPrediccion(a,numero-1);return true;
}
