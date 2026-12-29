#include "AstraViajeOxigeno.h"
#include "AstraEscalas.h"
#include "AstraPanelParalelo.h"

namespace AstraPanelDeOxigeno {
using namespace AstraLienzoParalelo;
using Viaje=FAstraViajeOxigeno;

static FString NombreControl(const Viaje& v,int o,int b){
    if(v.TipoPlano==TEXT("alv_canal"))return v.TieneRegla?TEXT("Plano del mapa"):TEXT("Orientación");
    if(v.TipoPlano==TEXT("alv_ciclo"))return TEXT("Tres estados");
    if(v.TipoPlano==TEXT("alv_volt"))return TEXT("Voltaje interior");
    if(v.TipoPlano==TEXT("alv_traza"))return TEXT("Concentración final");
    if(v.TipoPlano==TEXT("alv_paso"))return TEXT("Fase del proceso");
    if(v.TipoPlano==TEXT("pdb")||v.TipoPlano==TEXT("gas"))return TEXT("Acercar al sitio de unión");
    if(v.TipoPlano==TEXT("micro"))return TEXT("Recorrer la muestra");
    if(v.TipoPlano==TEXT("sonda"))return TEXT("Seguir el registro");
    if(b)return TEXT("Avance");
    if(o==7||o==8)return TEXT("Respirar más rápido");
    if(o==10||o==11)return TEXT("Reducir el radio");
    if(o>=12&&o<=16)return TEXT("Velocidad del aire");
    if(o==21)return TEXT("Presión en sangre");
    if(o==22)return TEXT("Grosor del tabique");
    if(o==23)return TEXT("Acumulación de líquido");
    if(o==52||o==53)return TEXT("Hemoglobina");
    if(o==58)return TEXT("Distancia de eyección");
    if(o==59)return TEXT("Volumen por latido");
    if(o==60)return TEXT("Gasto cardíaco");
    if(o>=54&&o<=63)return TEXT("Fase del latido");
    if(o==66)return TEXT("Extracción de oxígeno");
    if(o==68||o==104||o==171)return TEXT("Estrechar la arteria");
    if(o==69)return TEXT("Abrir la malla");
    if(o==81)return TEXT("Luz y profundidad");
    if(o==115)return TEXT("Paso del eritrocito");
    if(o>=120&&o<=122)return o==121?TEXT("Flujo arterial"):TEXT("Flujo portal");
    if(o==155)return TEXT("Reflujo venoso");
    if(o==159||o==160)return TEXT("Giro del pedículo");
    if(o==172)return TEXT("Presión en el tobillo");
    if(o==167)return TEXT("Tiempo de reparación");
    return TEXT("Avance de la escena");
}
static void Mapa(Viaje& v,D& d,P& p,double x,double y,double w,bool video,int o,int b){
    const bool micro=o>=1&&o<=30;
    const bool tc=micro||d.Texto(TEXT("tc")).Len();
    const bool pdb=Viaje::Proteina(o)>=0;
    const bool bomba=b==136||b==137||b==138||b==141;
    TArray<int> niveles={0,1};
    if(tc)niveles.Add(2);
    niveles.Add(3);
    if(pdb)niveles.Add(4);
    const bool alv=d.Curso>=6;
    if(alv)niveles={0,1,2,3,5,6,7,4,8};
    const double gap=alv?3.:7.;
    const double ancho=(w-gap*(niveles.Num()-1))/niveles.Num();
    const TCHAR* palabras[]={TEXT("Cuerpo"),TEXT("Región"),micro?TEXT("Micro-TC"):TEXT("TC"),bomba?TEXT("Bomba"):o>=54&&o<=61?TEXT("Latido"):micro?TEXT("Función"):TEXT("Tejido"),TEXT("Proteína")};
    const TCHAR* rutas[]={TEXT("Cuerpo"),TEXT("Lóbulo"),TEXT("µTC"),TEXT("Pared"),TEXT("Sitio"),TEXT("Célula"),TEXT("ENaC"),TEXT("Bomba"),TEXT("Datos")};
    for(int j=0;j<niveles.Num();++j){
        const int k=niveles[j];const double xx=x+j*(ancho+gap);
        const TCHAR* nombre=alv?rutas[k]:palabras[k];
        if(video){
            p.Caja(xx,y+9.,ancho,2.5,k==v.Actual?Menta:Trazo);
            Punto(p,xx+ancho*.5,y+10.,k==v.Actual?5.7:3.6,k==v.Actual?Menta:Suave);
            p.Txt(xx,y+20.,nombre,alv?11.7:12.9,k==v.Actual?Menta:Texto2,true,ancho,1);
        }else{
            p.Boton(xx,y,ancho,38.,nombre,TEXT("ver.ox.nivel.")+FString::FromInt(k),k==v.Actual,alv?10.9:12.4,k==v.Actual?Menta:Texto2);
        }
    }
}
static void Mandos(Viaje& v,P& p,double x,double y,double w,bool video,int o,int b){
    const bool mol=v.TipoPlano==TEXT("pdb"),gas=v.TipoPlano==TEXT("gas"),sonda=v.TipoPlano==TEXT("sonda")&&b>143;
    const bool corte=mol||gas||v.TipoPlano==TEXT("micro");
    const bool canal=v.TipoPlano==TEXT("alv_canal"),ciclo=v.TipoPlano==TEXT("alv_ciclo");
    const bool comp=(mol&&v.Proteina(o)!=7)||gas||sonda||canal||ciclo;
    if(video)return;
    const double lado=comp?FMath::Clamp(w*.236,111.,162.):.0;
    if(comp)p.Boton(x+w-lado-83.,y+2.,lado,36.,canal?(v.TieneRegla?TEXT("Estructura"):TEXT("Ver señal")):
       ciclo?(v.Comparar?TEXT("Vista inicial"):TEXT("Otro plano")):gas?v.Comparar?TEXT("Ver 6JXH"):TEXT("Ver 5YLU"):
       sonda?TEXT("Cambiar acidez"):v.Comparar?TEXT("Superficie"):TEXT("Ver cadenas"),TEXT("ver.ox.comparar"),v.Comparar,11.4,Ambar);
    p.Boton(x+w-76.,y+2.,76.,36.,TEXT("Guiado"),TEXT("ver.ox.auto"),v.Manual<0&&v.Ajuste<0.&&v.Corte<0.&&!v.Comparar,11.8,Menta);
    double espacio=w-87.-(comp?lado+7.:.0);
    if(v.TieneRegla){
        auto texto=NombreControl(v,o,b);
        const double caja=FMath::Min(.47*espacio,p.Mide(texto,12.3,true)+16.);
        p.Txt(x,y+10.,texto,12.3,Menta,true,caja-9.);
        const double x0=x+caja,an=espacio-caja-12.;
        const double u=FMath::Clamp(v.ValorRegla,.0,1.);
        p.Caja(x0,y+18.,an,3.,Trazo);p.Caja(x0,y+18.,an*u,3.,Menta);
        for(int k=0;k<=4;++k)p.Caja(x0+an*k/4.,y+15.,1.,9.,Texto2,.71f);
        Punto(p,x0+an*u,y+19.,6.6,Menta);
        p.Hit(x0,y,an,40.,corte?TEXT("ver.ox.corte"):TEXT("ver.ox.prueba"));
    }else{
        p.Boton(x,y+2.,FMath::Min(193.,.51*espacio),36.,TEXT("Otras miradas   E"),TEXT("ver.esc.local"),false,12.6,Celeste);
        p.Txt(x+FMath::Min(201.,.53*espacio),y+10.,TEXT("Girá el modelo o usá la rueda"),11.9,Texto2,false,espacio*.46,2);
    }
}
}
void FAstraViajeOxigeno::Pintar(FAstraParalelo& d,FAstraPintor& p,double x,double y,double w,double h){
    using namespace AstraPanelDeOxigeno;
    const int o=d.Valor(TEXT("pasoO2")),b=d.Valor(TEXT("pasoBio"));
    const bool cine=p.A.Grabador.IsValid()&&!Revision;
    const uint32 c=d.Texto(TEXT("fase"))==TEXT("problema")?Coral:Actual==4?Ambar:Actual==2?Celeste:Menta;
    const bool alv=d.Curso>=6;
    const bool ajeno=alv&&Manual>=0&&Manual!=d.Valor(TEXT("nivelAlv"));
    const FString region=ajeno?TEXT("Alvéolo   /   ")+Titulo:d.Curso==7&&MapaBomba>=0?TEXT("Bomba de sodio y potasio"):d.Texto(TEXT("territorioNom"));
    p.Txt(x,y+1.,region.Len()?region:d.Texto(TEXT("principal")),17.,Blanco,true,w-137.);
    p.Txt(x+w-126.,y+4.,FString::Printf(TEXT("%03d    /    %03d"),d.N+1,d.Fichas.Num()),12.2,Suave,true,126.,2);
    Mapa(*this,d,p,x,y+37.,w,cine,o,b);
    if(MapaBomba>=0&&Actual==7){PanelNube(p,x,y+90.,w,h-90.);return;}
    if(!cine&&Enfoque>=0&&AstraEscalas::Inspeccion(d,p,x,y+90.,w,h-90.))return;
    if(!cine&&Evidencia&&Estudio(d,p,x,y+90.,w,h-90.))return;
    const double borde=y+94.,cuerpo=w-32.;
    const auto idea=d.Texto(TEXT("idea"));
    const double alto=cine?202.:179.;
    p.Caja(x,borde,w,alto,Base,.89f);
    p.Caja(x,borde,3.3,alto,c);
    if(Medida.Len()){
        p.Txt(x+18.,borde+11.,Medida,13.3,c,true,cuerpo);
        const double mx=FMath::Min(cuerpo*.66,p.Mide(Numero,25.,true)+4.);
        p.Txt(x+18.,borde+38.,Numero,25.,Blanco,true,mx);
        p.Txt(x+32.+mx,borde+51.,Unidad,13.3,Texto2,true,cuerpo-16.-mx);
        p.Parrafo(x+18.,borde+88.,cuerpo-5.,Observacion.Len()?Observacion:idea,15.1,Texto2,cine?4:3);
    }else{
        p.Txt(x+18.,borde+12.,Actual==0?TEXT("DÓNDE ESTAMOS"):Actual==1?TEXT("SEGUÍ EL RECORRIDO"):TEXT("QUÉ CAMBIA"),12.3,c,true,cuerpo);
        p.Parrafo(x+18.,borde+45.,cuerpo-5.,idea,16.6,Blanco,4);
        const auto nota=d.Texto(TEXT("aviso"));
        if(nota.Len())p.Txt(x+18.,borde+alto-33.,nota,12.6,Suave,false,cuerpo-4.);
    }
    const TCHAR* keys[]={TEXT("entrada"),TEXT("proceso"),TEXT("salida")};
    const TCHAR* etiquetas[]={TEXT("ENTRADA"),TEXT("PROCESO"),TEXT("SALIDA")};
    const double abajo=y+h-(cine?39.:85.);
    const double desde=borde+alto+12.;
    const double delta=(abajo-desde)/3.;
    static const TCHAR* contexto[][3]={
        {TEXT("Aire inspirado"),TEXT("Expansión del tórax"),TEXT("Ventilación del pulmón")},
        {TEXT("Bronquio del lóbulo"),TEXT("Ramificación del árbol"),TEXT("Región de intercambio")},
        {TEXT("Muestra de otra persona"),TEXT("Microtomografía de rayos X"),TEXT("Volumen de referencia CTR2")},
        {TEXT("Oxígeno disuelto"),TEXT("Difusión hacia la sangre"),TEXT("Oxígeno en el eritrocito")},
        {TEXT("Proteína humana aislada"),TEXT("Sitios de la ATPasa"),TEXT("Modelo 7E21 y mapa experimental")},
        {TEXT("Sodio del líquido alveolar"),TEXT("Canal, bomba y transporte de sal"),TEXT("El agua sigue por ósmosis")},
        {TEXT("Canal epitelial ENaC"),TEXT("Reconstrucción de crio-ME"),TEXT("Modelo 6BQN y mapa EMD-7130")},
        {TEXT("Un ATP por ciclo ordinario"),TEXT("Acceso alternante"),TEXT("Salen tres Na⁺ y entran dos K⁺")},
        {TEXT("Na⁺ interior/exterior = 0,1"),TEXT("Trabajo químico y eléctrico"),TEXT("El signo indica el sentido favorable")}
    };
    for(int i=0;i<3;++i){
        double top=desde+i*delta;
        if(i<2)p.Caja(x+6.,top+delta*.5,1.3,delta,Trazo);
        Punto(p,x+6.,top+delta*.5,4.2,Tintas[i]);
        p.Txt(x+22.,top+delta*.5-9.,etiquetas[i],11.9,Tintas[i],true,89.);
        const double ancho=w-122.;
        const auto dato=ajeno?FString(contexto[FMath::Clamp(Actual,0,8)][i]):d.Texto(keys[i]);
        if(delta>=46.&&p.Mide(dato,14.7)>ancho)p.Parrafo(x+119.,top+1.,ancho,dato,13.6,Blanco,2);
        else p.Txt(x+119.,top+delta*.5-12.,dato,14.7,Blanco,false,ancho);
    }
    p.Caja(x,abajo,w,1.,Trazo);
    const bool registro=!cine&&!Deposito(d).IsEmpty();
    const bool capas=!cine&&alv&&Actual==6&&TieneRegla;
    const bool nube=!cine&&alv&&Actual==7;
    if(nube)p.Boton(x+w-282.,abajo+4.,186.,32.,TEXT("Medir la señal real"),TEXT("ver.ox.bomba.abrir"),false,11.8,Ambar);
    if(capas){
        const int capa=CapasCanal>=0?CapasCanal:TemaAlveolo==2?0:2;
        const TCHAR* botones[]={TEXT("Añadir contorno"),TEXT("Añadir Cα"),TEXT("Ver solo la señal")};
        p.Boton(x+w-282.,abajo+4.,186.,32.,botones[capa],TEXT("ver.ox.capas"),false,11.8,Ambar);
    }
    const bool entrada=!cine&&d.Curso==2&&o>=17&&o<=24&&!registro;
    if(entrada)p.Boton(x+w-282.,abajo+4.,186.,32.,TEXT("Máquinas del alvéolo"),TEXT("ver.esc.alveolo"),false,11.8,Ambar);
    p.Txt(x,abajo+11.,ajeno?Fuente:d.Texto(TEXT("fuente")),12.1,Suave,false,w-(cine?4.:registro||entrada||capas||nube?296.:103.));
    if(registro)p.Boton(x+w-282.,abajo+4.,186.,32.,TEXT("Cómo se midió"),TEXT("ver.ox.evidencia"),false,12.,Celeste);
    if(!cine)p.Txt(x+w-96.,abajo+11.,TEXT("Fuentes    F"),11.8,Celeste,true,96.,2);
    Mandos(*this,p,x,abajo+43.,w,cine,o,b);
}



FString FAstraViajeOxigeno::Deposito(const FAstraParalelo& d)const {
    if(TipoPlano==TEXT("gas"))return Comparar?TEXT("5YLU"):TEXT("6JXH");
    if(TipoPlano!=TEXT("pdb"))return {};
    const int i=Proteina(d.Valor(TEXT("pasoO2")));
    static const TCHAR* ids[]={TEXT("7E21"),TEXT("7UV0"),TEXT("3G04"),TEXT("7YNI"),TEXT("6BAA"),TEXT("1N45"),TEXT("3N9Y"),TEXT("1V7H"),TEXT("1A6M")};
    return i>=0&&i<int(UE_ARRAY_COUNT(ids))?FString(ids[i]):FString();
}
bool FAstraViajeOxigeno::Estudio(FAstraParalelo& d,FAstraPintor& p,double x,double y,double w,double h)const{
    using namespace AstraLienzoParalelo;
    static const auto catalogo=AstraDatos::Leer(TEXT("origenes/midiendo_proteinas.json"));
    const auto id=Deposito(d);
    if(!catalogo||id.IsEmpty()||!catalogo->HasField(id))return false;
    auto ficha=catalogo->GetObjectField(id);
    auto leer=[&](const TCHAR* k){return AstraDatos::Cadena(ficha,k);};
    const bool tiene=ficha->HasField(TEXT("curso"));
    p.Txt(x,y,leer(TEXT("pregunta")),18.1,Blanco,true,w-(tiene?142.:0.));
    if(tiene)p.Boton(x+w-134.,y-3.,134.,30.,TEXT("Clase narrada"),TEXT("ver.esc.instrumento"),false,11.8,Menta);
    auto clase=leer(TEXT("metodo"))+TEXT("     /     ")+Num(ficha->GetNumberField(TEXT("resolucion")),2)+TEXT(" Å");
    p.Txt(x,y+32.,TEXT("PDB ")+id+TEXT("    ·    ")+leer(TEXT("autor")),12.8,Ambar,true,w*.51);
    p.Txt(x+w*.51,y+32.,clase,12.8,Menta,true,.49*w,2);
    p.Caja(x,y+62.,w,1.,Trazo);
    const TCHAR* campos[]={TEXT("toma"),TEXT("lectura"),TEXT("ensayo"),TEXT("limite")};
    const TCHAR* temas[]={TEXT("OBTENCIÓN"),TEXT("LECTURA"),TEXT("FUNCIÓN"),TEXT("LÍMITE")};
    const bool mapa=!(leer(TEXT("archivo")).IsEmpty());
    const double fila=(h-(mapa?169.:121.))*.25,et=FMath::Min(96.,.19*w);
    const uint32 tonos[]={Celeste,Menta,Ambar,Coral};
    for(int j=0;j<4;++j){
        const double arriba=y+71.+j*fila;
        p.Txt(x,arriba+3.,temas[j],11.76,tonos[j],true,et-8.);
        const double tam=FMath::Clamp((fila-8.)/4.44,11.4,14.16);
        p.Parrafo(x+et,arriba,w-et-4.,leer(campos[j]),tam,Texto2,3);
    }
    double ancho=(w-16.)/3.;
    if(mapa){
        const double nivel=y+h-88.;
        static const TCHAR* vistas[]={TEXT("Solo modelo   ›"),TEXT("Mapa + modelo   ›"),TEXT("Solo mapa   ›"),TEXT("Relieve 3D   ›"),TEXT("Corte + modelo   ›")};
        FString s=vistas[FMath::Clamp(Senal,0,4)];
        FString um=leer(Umbral==0?TEXT("nivel0"):Umbral==1?TEXT("nivel1"):TEXT("nivel2"));
        p.Boton(x,nivel,ancho,38.,s,TEXT("ver.ox.senal"),Senal!=0,12.1,Menta);
        p.Boton(x+ancho+8.,nivel,ancho,38.,TEXT("Umbral ")+um,TEXT("ver.ox.umbral"),Umbral>0,11.8,Celeste);
        p.Boton(x+w-ancho,nivel,ancho,38.,TEXT("Copiar ")+leer(TEXT("mapa")),TEXT("ver.ox.mapa"),false,11.8,Celeste);
    }
    p.Boton(x,y+h-41.,ancho,39.,TEXT("Copiar artículo"),TEXT("ver.ox.cita"),false,12.1,Celeste);
    p.Boton(x+ancho+8.,y+h-41.,ancho,39.,TEXT("Copiar depósito"),TEXT("ver.ox.modelo"),false,12.1,Ambar);
    p.Boton(x+w-ancho,y+h-41.,ancho,39.,TEXT("Volver al modelo"),TEXT("ver.ox.evidencia"),true,12.1,Menta);
    return true;
}
