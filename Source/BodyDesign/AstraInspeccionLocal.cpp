#include "AstraEscalas.h"
#include "AstraPanelParalelo.h"
#include "AstraViajeOxigeno.h"
#include "AstraCamaraDeEstudio.h"
#include "AstraDetalleO2.h"

namespace AstraEscalas {
using namespace AstraLienzoParalelo;
using A=FAstraAtlas;
struct FDestinoCelular{
    FString Que,Funcion,Tecnica,Alteracion;
    int Curso=-1,Regreso=0,Estudio=0,Patologia=0;
};
bool AdmiteFoco(const D& d){
    return (d.Curso>=6||d.Curso==2)&&d.Viaje&&!d.Viaje->Evidencia&&d.Viaje->Actual!=8&&d.Viaje->MapaBomba<0&&
           (!d.DetalleO2||!d.DetalleO2->Actual)&&d.Puntos.Num()>0;
}
static FDestinoCelular LecturaDelGrupo(const D& d,const FString& rot){
    const int n=d.Viaje->Actual;
    const auto tema=TemaActual(d);
    const bool pulmon=d.Curso>=6||tema==TEXT("alveolo")||tema==TEXT("pulmon");
    const auto contiene=[&](const TCHAR* s){return rot.Contains(s);};
    if(contiene(TEXT("Eritrocito"))||contiene(TEXT("Glóbulo rojo")))
        return {TEXT("Una célula que lleva hemoglobina por el interior del capilar. El oxígeno puede cruzar la pared mientras el glóbulo permanece en el vaso."),
                TEXT("Cómo se une el O₂"),TEXT("Reconocer el capilar"),TEXT("Falta de oxígeno"),2,31,-1,54};
    if(pulmon){
        if(n==0||n==1){
            if(contiene(TEXT("vena"))||contiene(TEXT("arteria")))
                return {TEXT("El circuito pulmonar conecta el corazón con la pared alveolar. La sangre llega por una arteria y regresa oxigenada por las venas pulmonares."),
                        TEXT("Seguir la sangre"),TEXT("Ver el tabique"),TEXT("Congestión"),6,5,3,52};
            return {TEXT("Esta es la región del pulmón donde vas a buscar una cavidad aérea y su borde. La muestra ampliada procede de un estudio independiente."),
                        TEXT("Del lóbulo al tabique"),TEXT("Entrar en la micro-TC"),TEXT("Agua en el pulmón"),6,3,3,52};
        }
        if(n==2||(contiene(TEXT("Neumocito I"))&&!contiene(TEXT("Neumocito II")))||contiene(TEXT("Endotelio")))
            return {TEXT("En el tabique, el epitelio mira al aire y el endotelio al interior del vaso. El oxígeno pasa disuelto por las capas que los separan."),
                    TEXT("El cruce del oxígeno"),TEXT("Corte de pulmón humano"),TEXT("Distancia de difusión"),6,5,4,53};
        if(n==7){
            if(contiene(TEXT("Asp376"))||contiene(TEXT("Phe482"))||contiene(TEXT("Fosfato"))||contiene(TEXT("Azufre"))||contiene(TEXT("unión")))
                return {TEXT("La cabeza de la bomba acerca el análogo de ATP al aspartato 376. Podés localizar los dos átomos del modelo en la reconstrucción de ese estado."),
                        TEXT("Entrada del nucleótido"),TEXT("Señal del bolsillo"),TEXT("Bloqueo de la bomba"),6,36,37,58};
            if(contiene(TEXT("potasio"))||contiene(TEXT("K⁺")))
                return {TEXT("En el estado E2 observado, dos sitios de transporte contienen potasio. Al completarse el ciclo, ambos iones pasan al lado citoplasmático."),
                        TEXT("Acceso al potasio"),TEXT("Señal de los dos sitios"),TEXT("Bloqueo de la bomba"),6,39,40,58};
            if(contiene(TEXT("sodio"))||contiene(TEXT("Na⁺")))
                return {TEXT("En E1 se han propuesto tres sitios de unión para sodio. Su asignación considera la forma del entorno y la señal del mapa en cada posición."),
                        TEXT("Cómo se reconoce el sitio"),TEXT("Señal de los tres sitios"),TEXT("Bloqueo de la bomba"),6,34,34,58};
            return {TEXT("En tres preparaciones de la misma bomba se pueden medir las posiciones de los iones y la distancia entre dos puntos de la cabeza."),
                    TEXT("Comparar tres formas"),TEXT("Ver el mapa experimental"),TEXT("Frenar la bomba"),6,42,42,58};
        }
        if(n==4||contiene(TEXT("bomba"))||contiene(TEXT("ATP"))||contiene(TEXT("fosf"))||contiene(TEXT("K⁺"))){
            return {TEXT("En la base de la célula, la ATPasa usa energía del ATP. Alterna el acceso a sus sitios y sostiene los gradientes de sodio y potasio."),
                    TEXT("Recorrer un ciclo"),TEXT("Medir la proteína"),TEXT("Frenar la bomba"),6,33,42,58};
        }
        if(n==6||contiene(TEXT("ENaC"))||contiene(TEXT("sodio"))||contiene(TEXT("canal"))){
            return {TEXT("El canal epitelial permite el paso de sodio cuando está abierto. El sentido neto depende de la concentración y del voltaje. La bomba de la base sostiene ese gradiente."),
                    TEXT("Ampliar el canal"),TEXT("Leer la señal real"),TEXT("Bloqueo del canal"),6,24,26,58};
        }
        if(contiene(TEXT("Mitocondria")))
            return {TEXT("En esta célula, la respiración mitocondrial ayuda a regenerar el ATP. El motor de la membrana interna utiliza un gradiente de protones."),
                    TEXT("Ampliar el motor"),TEXT("Trabajo de la bomba"),TEXT("Transporte reducido"),-2,118,50,58};
        if(contiene(TEXT("Núcleo"))||contiene(TEXT("ribosoma"))||contiene(TEXT("ARN"))||contiene(TEXT("retículo"))||contiene(TEXT("cadena"))||
           contiene(TEXT("lípidos"))||contiene(TEXT("vesícula"))||contiene(TEXT("Golgi"))||contiene(TEXT("translocón"))){
            return {TEXT("La célula fabrica proteínas de membrana, pliega sus cadenas y las distribuye. El lado orientado a la luz de una vesícula queda hacia el exterior al fusionarse con la superficie."),
                    TEXT("Del gen a la membrana"),TEXT("Canales en actividad"),TEXT("Si se limita la entrada"),6,17,23,58};
        }
        if(contiene(TEXT("surfactante"))||contiene(TEXT("lamelar"))||contiene(TEXT("neumocito II")))
            return {TEXT("El neumocito de tipo II libera surfactante, que reduce la tensión superficial. El epitelio también regula el líquido sobre el que se distribuye."),
                    TEXT("Entrar en la célula"),TEXT("Cómo se midió el agua"),TEXT("Edema"),6,9,55,53};
        return {TEXT("La capa de agua facilita la disolución del oxígeno. El transporte de sal contribuye a regular el volumen del líquido junto a la superficie."),
                TEXT("Seguir el agua y la sal"),TEXT("Medir la retirada"),TEXT("Cuando se acumula"),6,9,55,53};
    }
    // Para otros territorios se respeta la ruta propia que ya da el atlas.
    return {d.Texto(TEXT("idea")),TEXT("Ver la función de la región"),TEXT("Análisis instrumental"),TEXT("Patología relacionada")};
}
bool Elegir(A& a,D& d,const FString& o){
    if(!AdmiteFoco(d))return false;
    auto& s=*d.Viaje;
    const auto trozo=o.RightChop(FString(TEXT("ver.esc.foco.")).Len());
    if(trozo==TEXT("salir")){s.Enfoque=-1;s.Seguimiento=.0;return true;}
    if(trozo.IsNumeric()){
        const int id=FCString::Atoi(*trozo);
        if(d.Puntos.IsValidIndex(id)){
            d.Pausar(a,true);
            if(s.Enfoque!=id)s.Seguimiento=.0;
            s.Enfoque=id;
        }
        return true;
    }
    if(!d.Puntos.IsValidIndex(s.Enfoque))return true;
    const auto ficha=LecturaDelGrupo(d,d.Puntos[s.Enfoque].Nombre);
    const bool func=trozo==TEXT("funcion"),est=trozo==TEXT("analisis");
    if(!func&&!est&&trozo!=TEXT("problema"))return false;
    if(est&&d.Curso>=6&&s.Actual==7){
        const auto nombre=d.Puntos[s.Enfoque].Nombre;
        const int zona=ficha.Estudio==37?3:ficha.Estudio==40?2:ficha.Estudio==34&&s.ValorRegla>.24?1:ficha.Estudio==34?0:-1;
        s.Orden(a,d,TEXT("ver.ox.bomba.abrir"),.0);
        if(zona>=0)s.Orden(a,d,TEXT("ver.ox.bomba.estado.")+FString::FromInt(zona),.0);
        const int ion=zona==3?(nombre.Contains(TEXT("Fosfato"))||nombre.Contains(TEXT("Azufre"))?1:0):
            nombre.EndsWith(TEXT(" 2"))?1:nombre.EndsWith(TEXT(" 3"))?2:0;
        s.Orden(a,d,TEXT("ver.ox.bomba.atomo.")+FString::FromInt(ion),.0);
        return true;
    }
    if(ficha.Curso==-1)return Orden(a,d,func?TEXT("ver.esc.ir.1"):est?TEXT("ver.esc.ir.3"):TEXT("ver.esc.ir.6"));
    if(func&&ficha.Curso==-2){
        auto pasos=AstraDatos::Leer(TEXT("origenes/sintesis_destinos.json"));
        if(pasos){
            int j=0;
            for(auto& m:pasos->GetArrayField(TEXT("vistas"))){
                if(m->AsObject()->GetIntegerField(TEXT("pasoBio"))==ficha.Regreso){Visitar(a,d,2,j,true);break;}
                ++j;
            }
        }
        return true;
    }
    if(est&&ficha.Estudio<0)return Orden(a,d,TEXT("ver.esc.ir.3"));
    // Los códigos documentales están numerados desde uno. Para el glóbulo
    // buscamos el ordinal de oxígeno en el montaje mixto de oxígeno y metabolismo.
    if(func&&ficha.Curso==2){
        auto pasos=AstraDatos::Leer(TEXT("origenes/sintesis_destinos.json"));
        if(pasos){
            int j=0;
            for(auto& m:pasos->GetArrayField(TEXT("vistas"))){
                if(m->AsObject()->GetIntegerField(TEXT("pasoO2"))==ficha.Regreso){Visitar(a,d,2,j,true);break;}
                ++j;
            }
        }
        return true;
    }
    Visitar(a,d,6,(func?ficha.Regreso:est?ficha.Estudio:ficha.Patologia)-1,true);
    return true;
}
bool BajoCursor(A& a,D& d,FVector2D uv){
    if(!AdmiteFoco(d))return false;
    if(d.Viaje->Enfoque>=0)return Elegir(a,d,TEXT("ver.esc.foco.funcion"));
    double distancia=51.*51.;int proximo=-1;
    for(int j=0;j<d.Puntos.Num();++j){
        const FVector q=d.Puntos[j].Centro-d.Pos;
        const double t=q|d.Frente;if(t<.1)continue;
        FVector2D en(a.Ancho*.5+d.Focal*(q|d.Derecha)/t,a.Alto*.5-d.Focal*(q|d.Arriba)/t);
        if((en-uv).SizeSquared()<distancia){distancia=(en-uv).SizeSquared();proximo=j;}
    }
    if(proximo<0)return false;
    return Elegir(a,d,TEXT("ver.esc.foco.")+FString::FromInt(proximo));
}
void Encuadrar(A& a,D& d,double dt){
    if(!AdmiteFoco(d)||d.Viaje->Enfoque<0||a.Grabador||!a.Cam.IsValid()||d.Focal<=.5)return;
    auto& s=*d.Viaje;
    if(!d.Puntos.IsValidIndex(s.Enfoque)){s.Enfoque=-1;return;}
    const auto& p=d.Puntos[s.Enfoque];
    const double prof=(p.Centro-d.Pos)|d.Frente;
    if(prof<3.)return;
    s.Seguimiento=FMath::Min(1.,s.Seguimiento+FMath::Max(.0,dt)*1.61);
    const double k=FMath::SmoothStep(.0,1.,s.Seguimiento);
    const auto destino=d.Frente+d.Derecha*((d.XMax-a.Ancho)*.5/d.Focal)+d.Arriba*(28./d.Focal);
    d.Pos=FMath::Lerp(d.Pos,p.Centro-destino*FMath::Max(3.,prof*(s.Actual>=6?.706:.605)),k);
    a.Cam->SetActorLocation(d.Pos);
}
bool Inspeccion(D& d,P& p,double x,double y,double w,double h){
    if(!AdmiteFoco(d)||!d.Puntos.IsValidIndex(d.Viaje->Enfoque))return false;
    const auto& punto=d.Puntos[d.Viaje->Enfoque];
    auto info=LecturaDelGrupo(d,punto.Nombre);
    p.Caja(x,y,w,h,Base,.95f);p.Caja(x,y,w,2.4,punto.Tinte);
    p.Txt(x+18.,y+16.,TEXT("PUNTO SELECCIONADO    /    EN PAUSA"),11.9,Menta,true,w-188.);
    p.Boton(x+w-135.,y+9.,120.,34.,TEXT("Volver   Esc"),TEXT("ver.esc.foco.salir"),false,11.7);
    p.Txt(x+18.,y+49.,punto.Nombre,22.5,Blanco,true,w-36.);
    p.Parrafo(x+18.,y+95.,w-36.,info.Que,15.1,Texto2,4);
    const double cap=FMath::Clamp((h-202.)/3.,58.,92.);
    const TCHAR* path[]={TEXT("funcion"),TEXT("analisis"),TEXT("problema")};
    const TCHAR* tit[]={TEXT("Funcionamiento"),TEXT("Cómo se midió"),TEXT("Patología")};
    FString lineas[]={info.Funcion,info.Tecnica,info.Alteracion};
    for(int j=0;j<3;++j){
        const double y1=y+188.+j*cap;
        const bool sobre=Encima(p,x+16.,y1,w-32.,cap-6.);
        const uint32 color=j==2?Coral:j?Celeste:Menta;
        p.Caja(x+16.,y1,w-32.,cap-6.,sobre?0x19435A:Hoja2);
        p.Txt(x+33.,y1+(cap-6.)*.5-11.,tit[j],13.4,color,true,164.);
        p.Txt(x+204.,y1+(cap-6.)*.5-11.,lineas[j],14.,Blanco,true,w-261.);
        p.Txt(x+w-46.,y1+(cap-6.)*.5-19.,TEXT("›"),23.,color,true,29.);
        p.Hit(x+16.,y1,w-32.,cap-6.,FString(TEXT("ver.esc.foco."))+path[j]);
    }
    return true;
}
}
