#include "AstraRed.h"
#include "AstraIndiceNativo.h"
#include "AstraRelojCine.h"
#include "AstraPantalla.h"
#include "AstraEnlaceRed.h"

namespace AstraLecturaRed {
using P=FAstraPintor;
using C=FAstraCaminos;
static constexpr uint32 Noche=0x07131E,Lado=0x0C1D2A,Sub=0x112837,Regla=0x284552,Seleccion=0x144037;
static FString Grupo(const FString& texto){return texto.Replace(TEXT("_"),TEXT(" "));}
static FString Con(const TCHAR* a,int32 j){return FString(a)+FString::FromInt(j);}
static FString BotonId(int32 j){return Con(TEXT("red.seccion."),j);}
static FString Dominio(const FString& u){
    FString R=u;R.RemoveFromStart(TEXT("https://"));R.RemoveFromStart(TEXT("http://"));R.RemoveFromStart(TEXT("www."));
    int j=0;return R.FindChar('/',j)?R.Left(j):R;
}
static FString Cortar(P& p,const FString& s,double tam,double ancho,bool fuerte=false){
    if(s.IsEmpty()||p.Mide(s,tam,fuerte)<=ancho-4)return s;
    int lo=0,hi=s.Len();
    while(lo+1<hi){const int j=(lo+hi)/2;if(p.Mide(s.Left(j)+TEXT("…"),tam,fuerte)>ancho-7)hi=j;else lo=j;}
    return s.Left(lo)+TEXT("…");
}
static FString Campo(P& p,const FString& s,double ancho){
    FString h=s;if(p.Mide(h,14)<ancho)return h;
    while(h.Len()>2&&p.Mide(h,14)>ancho-13)h.RightChopInline(1);
    return TEXT("…")+h;
}
static void Paginas(P& p,double x,double y,double w,int n,int cant,int por,bool iz=false){
    int np=FMath::Max(1,(cant+por-1)/por);
    if(np<2)return;
    if(n>0)p.Boton(x,y,48.,36.,TEXT("‹"),iz?TEXT("red.subir"):TEXT("red.menos"),false,16);
    p.Txt(x+52.,y+7.,FString::Printf(TEXT("%d    /    %d"),n+1,np),12,p.Gris,true,w-104.,1);
    if(n+1<np)p.Boton(x+w-48.,y,48.,36.,TEXT("›"),iz?TEXT("red.bajar"):TEXT("red.mas"),false,16);
}
static FString Tramo(const FAstraRedLocal::FPaso& k){
    return FString::Printf(TEXT("%02d     ·     "),k.N)+C::Tiempo(k.Inicio);
}
static void Marca(P& p,double x,double y,double u,double v,uint32 color){
    const double z=FMath::Sqrt(u*u+v*v);if(z<=1.e-4)return;
    double dx=u/z,dy=v/z;
    p.Linea2(x-8.*dx+4.*dy,y-8.*dy-4.*dx,x,y,color,2.);
    p.Linea2(x-8.*dx-4.*dy,y-8.*dy+4.*dx,x,y,color,2.);
}
static void Flecha(P& p,double x,double y,double x1,double y1,bool invertida,uint32 color){
    double x0=x,y0=y;
    if(invertida){Swap(x0,x1);Swap(y0,y1);}
    double d=x1-x0,h=y1-y0;
    FVector2D a(x0,y0);
    auto pos=[&](double t){return FVector2D(x0+t*d,y0+(t*t*(3.-2.*t))*h);};
    for(int i=1;i<=16;i++){
        FVector2D b=pos(i/16.);p.Linea2(a.X,a.Y,b.X,b.Y,color,1.65f,.78f);a=b;
    }
    FVector2D b=pos(.58),r=b-pos(.51);Marca(p,b.X,b.Y,r.X,r.Y,color);
}
}
FString FAstraCaminos::Tiempo(double t){
    int u=FMath::Max(0,FMath::FloorToInt(t));
    return u<3600?FString::Printf(TEXT("%02d:%02d"),u/60,u%60):FString::Printf(TEXT("%d:%02d:%02d"),u/3600,u/60%60,u%60);
}
FString FAstraCaminos::Rotulo(const FString& tipo){
    static const TMap<FString,FString> N={
        {TEXT("sistema"),TEXT("Sistema")},{TEXT("pieza"),TEXT("Pieza 3D")},{TEXT("tc"),TEXT("Máscara de TC")},
        {TEXT("funcion"),TEXT("Fisiología")},{TEXT("historia"),TEXT("Historia")},{TEXT("intervencion"),TEXT("Intervención")},
        {TEXT("patologia"),TEXT("Patología")},{TEXT("analisis"),TEXT("Instrumento")},{TEXT("estudio"),TEXT("Estudio")},
        {TEXT("taller"),TEXT("Taller")},{TEXT("metodo"),TEXT("Método")},{TEXT("cirugia"),TEXT("Cirugía")},
        {TEXT("molecula"),TEXT("Molécula")},{TEXT("proteina"),TEXT("Biofísica")},{TEXT("lectura"),TEXT("Gráfico clínico")},
        {TEXT("pregunta"),TEXT("Ejercicio")},{TEXT("zona"),TEXT("Región 3D")},{TEXT("ensayo"),TEXT("Experimento")},
        {TEXT("curso"),TEXT("Curso")},{TEXT("corte"),TEXT("Tres planos")},
        {TEXT("escala"),TEXT("Capítulo")},{TEXT("variable"),TEXT("Variable")},
        {TEXT("conexion"),TEXT("Conexión")},{TEXT("practica"),TEXT("Ejercicio en el modelo")},
        {TEXT("estructura"),TEXT("Estructura PDB")}};
    if(auto v=N.Find(tipo))return *v;
    return tipo;
}
uint32 FAstraCaminos::Tinta(const FString& t){
    if(t==TEXT("estructura"))return 0xC1B1ED;
    if(t==TEXT("variable")||t==TEXT("conexion"))return 0x90CDF5;
    if(t==TEXT("practica"))return 0xECCB81;
    if(t==TEXT("patologia")||t==TEXT("cirugia"))return 0xF4A67A;
    if(t==TEXT("intervencion")||t==TEXT("estudio")||t==TEXT("lectura"))return 0xECCB81;
    if(t==TEXT("tc")||t==TEXT("analisis")||t==TEXT("corte")||t==TEXT("metodo"))return 0x90CDF5;
    if(t==TEXT("historia")||t==TEXT("ensayo")||t==TEXT("molecula")||t==TEXT("proteina"))return 0xC1B1ED;
    return 0x75E0C7;
}


void FAstraCaminos::Trazar(FAstraPintor& p){
    using namespace AstraLecturaRed;
    const auto* n=Red.Nodo(Pos.Id);
    if(!n)return;
    const double y=FMath::Max(0.,(p.H-900.)*.5),x=424.,w=p.W-x-40.;
    p.A.Areas.Reset();p.Caja(0,0,p.W,p.H,Noche);
    p.Caja(0,0,388.,p.H,Lado);p.Caja(387.,0,1.,p.H,Regla);
    p.Txt(27.,y+19.,TEXT("ANATOMY    /    ASTRA"),12,p.Menta,true,290.);
    p.Txt(27.,y+44.,TEXT("Red de fuentes"),20,p.Blanco,true,335.);
    p.Txt(x,y+17.,TEXT("UBICACIÓN DE PARTIDA"),10,p.Gris,true,192.);
    int32 pasoLocal=0;
    const FString activa=AstraIndiceNativo::Aqui(p.A,Red,pasoLocal,false);
    const bool hayEscena=activa.Len()>0&&w>862.&&(Pos.Id!=activa||Pos.Paso!=pasoLocal);
    if(auto origen=Red.Nodo(Inicio)){
        const double libre=w-508.-(hayEscena?159.:0.);
        p.Txt(x,y+39.,Cortar(p,origen->Titulo,14.,libre-10.,true),14,p.Menta,true,libre-2.);
        p.Hit(x,y+12.,libre,60.,TEXT("red.origen"));
    }
    if(hayEscena)p.Boton(x+w-658.,y+24.,150.,38.,TEXT("Escena actual"),TEXT("red.escena"),false,12,p.Azul);
    double d=x+w;
    if(Atras.Num())p.Boton(d-497.,y+24.,66.,38.,TEXT("‹"),TEXT("red.atras"),false,17);
    if(Adelante.Num())p.Boton(d-424.,y+24.,66.,38.,TEXT("›"),TEXT("red.adelante"),false,17);
    p.Boton(d-348.,y+24.,154.,38.,TEXT("Ir al origen"),TEXT("red.origen"),false,12);
    p.Boton(d-183.,y+24.,183.,38.,TEXT("Volver a la vista   Esc"),TEXT("red.cerrar"),false,12,p.Menta);
    p.Caja(x,y+82.,w,1.,Regla);
    DibujarIndice(p,24.,y+102.,340.,735.);
    const uint32 color=Tinta(n->Tipo);
    FString sig=Rotulo(n->Tipo).ToUpper();
    if(!n->Grupo.IsEmpty())sig+=TEXT("    /    ")+Grupo(n->Grupo);
    if(n->Pieza!=INDEX_NONE)sig+=TEXT("    /    ")+FString::Printf(TEXT("N.º  %d"),n->Pieza);
    p.Txt(x,y+102.,sig,12,color,true,w-245.);
    const bool abrir=AstraEnlaceRed::Admite(Red,n->Id,Pos.Paso);
    const auto* f=Red.Paso(n->Id,Pos.Paso);
    const double hueco=w-240.;
    if(p.Mide(n->Titulo,21,true)>hueco){
        p.Parrafo(x,y+128.,hueco,n->Titulo,17,p.Blanco,2,false,true);
        p.Txt(x,y+195.,Cortar(p,f?f->Texto:n->Resumen,13,hueco),13,p.Gris,false,hueco);
    }else{
        p.Txt(x,y+128.,n->Titulo,21,p.Blanco,true,hueco);
        p.Parrafo(x,y+169.,hueco,f?f->Texto:n->Resumen,13,p.Gris,2);
    }
    if(abrir){
        FString h=f?TEXT("Abrir en ")+Tiempo(f->Inicio):n->Tipo==TEXT("pieza")?TEXT("Mostrar la pieza"):n->Tipo==TEXT("tc")?TEXT("Ver los cortes"):TEXT("Abrir en el atlas");
        if(n->Tipo==TEXT("escala"))h=TEXT("Abrir en ")+Tiempo(f?f->Inicio:n->Inicio);
        if(n->Tipo==TEXT("estructura"))h=TEXT("Ver en el modelo");
        if(n->Tipo==TEXT("practica"))h=TEXT("Resolver el ejercicio");
        if(n->Tipo==TEXT("conexion")||n->Tipo==TEXT("variable"))h=TEXT("Explorar el cálculo");
        p.Boton(d-210.,y+113.,210.,47.,h,TEXT("red.ir"),true,13);
    }else p.Txt(d-210.,y+125.,TEXT("Ficha de referencia"),13,p.Gris,true,210.,1);
    p.Boton(d-210.,y+168.,210.,39.,Fijado==n->Id?TEXT("Quitar origen fijado"):TEXT("Fijar inicio de camino"),Fijado==n->Id?TEXT("red.soltar"):TEXT("red.fijar"),false,12,p.Azul);
    const FString tags[]={
        FString::Printf(TEXT("Vínculos    %d"),Vinculos.Num()),FString::Printf(TEXT("Pasos    %d"),n->Pasos.Num()),
        FString::Printf(TEXT("Fuentes    %d"),Pos.Hoja==2?CantFuentes():Referencias.Num()),Fijado.Len()?TEXT("Camino    ·    con origen"):TEXT("Camino entre fichas")};
    for(int i=0;i<4;i++){
        double ancho=(w+9.)*.25,xx=x+i*ancho;
        p.Boton(xx,y+236.,ancho-9.,43.,tags[i],BotonId(i),Pos.Hoja==i,13);
    }
    switch(Pos.Hoja){
        case 0:DibujarNodos(p,x,y+300.,w,488.);break;
        case 1:DibujarPasos(p,x,y+300.,w,488.);break;
        case 2:DibujarFuentes(p,x,y+300.,w,488.);break;
        case 3:DibujarRuta(p,x,y+300.,w,488.);break;
    }
    const int por=Pos.Hoja==0?6:Pos.Hoja==3?4:5;
    const int total=Pos.Hoja==0?Vinculos.Num():Pos.Hoja==1?n->Pasos.Num():Pos.Hoja==2?CantFuentes():Camino.Num();
    Paginas(p,x+w-226.,y+802.,226.,Pos.Pag,total,por);
    FString pie=Pos.Hoja==0?TEXT("Elegí una ficha para leer la relación. La flecha sigue el sentido del vínculo registrado."):
        Pos.Hoja==1?TEXT("Elegí una frase y abrila en el modelo. El tiempo parte del inicio de la clase."):
        Pos.Hoja==2?TEXT("Al copiar un enlace, la aplicación permanece en la misma vista."):
        TEXT("Un camino reúne referencias relacionadas. Por sí solo no demuestra causalidad.");
    if(Pos.Hoja==1&&n->Pasos.Num()){
        const FString marcas=AstraRelojCine::Pistas(n->Id,f?f->Inicio:n->Pasos[0].Inicio);
        if(marcas.Len())pie=(f?FString(TEXT("En vídeo    ")):FString(TEXT("Comienza en    ")))+marcas;
    }
    if(AstraIndiceNativo::Es(*n)){
        pie=TEXT("B    ")+AstraIndiceNativo::Clave(*n,Pos.Paso)+TEXT("    ·    Clic para copiar");
        if(n->Tipo==TEXT("escala"))pie+=TEXT("    ·    ")+(f?f->Comando:n->Comando);
        p.Hit(x,y+799.,w-248.,37.,TEXT("red.clave"));
    }
    p.Txt(x,y+809.,Cortar(p,Aviso.Len()?Aviso:pie,12.,w-248.),12,Aviso.Len()?p.Oro:(Pos.Hoja==1?p.Menta:p.Gris),false,w-248.);
    p.Caja(x,y+851.,w,1.,Regla);
    p.Txt(x,y+866.,TEXT("F2   Cerrar      F3   Escribir      Tab   Pestaña      Enter   Abrir          D   Documental     R   Recorrido     L   Laboratorio"),11,p.Tenue,true,w-218.);
    p.Txt(d-214.,y+866.,FString::Printf(TEXT("%d vínculos"),Red.Enlaces()),11,p.Gris,true,214.,2);
    p.Txt(24.,y+858.,FString::Printf(TEXT("%d fichas    ·    %d fuentes"),Red.Cantidad(),Red.Referencias()),11,p.Gris,true,340.);
    p.Txt(24.,y+878.,Red.ConVectores()?TEXT("Índice local con vectores y términos"):TEXT("Índice local por términos"),10,p.Tenue,false,340.);
}
void FAstraCaminos::DibujarIndice(FAstraPintor& p,double x,double y,double w,double h){
    using namespace AstraLecturaRed;
    p.Caja(x,y,w,48.,Teclado?0x183D46:Sub);
    p.Caja(x,y+46.,w,2.,Teclado?p.Menta:Regla);
    FString s=Consulta.IsEmpty()&&!Teclado?TEXT("Tema, fuente o tiempo    F3"):Consulta+(Teclado?TEXT(" |"):TEXT(""));
    p.Txt(x+13.,y+12.,Campo(p,s,w-67.),14,Consulta.Len()||Teclado?p.Blanco:p.Gris,false,w-67.);
    p.Hit(x,y,w-45.,48.,TEXT("red.editar"));
    p.Boton(x+w-42.,y+4.,38.,39.,TEXT("×"),TEXT("red.borrar"),false,16);
    p.Boton(x,y+58.,w,40.,TEXT("Buscar"),TEXT("red.enviar"),true,13);
    p.Boton(x,y+116.,w*.5-4.,36.,TEXT("Resultados"),TEXT("red.lista"),VerConsulta,12);
    p.Boton(x+w*.5+4.,y+116.,w*.5-4.,36.,TEXT("Recientes"),TEXT("red.historia"),!VerConsulta,12);
    const TCHAR* claves[]={TEXT(""),TEXT("pieza"),TEXT("tc"),TEXT("talleres"),TEXT("clinica"),TEXT("estructura")};
    const TCHAR* etiquetas[]={TEXT("Todo"),TEXT("Piezas"),TEXT("TC"),TEXT("Talleres"),TEXT("Clínica"),TEXT("PDB")};
    if(VerConsulta){
        for(int i=0;i<6;i++)p.Boton(x+i*(w+4.)/6.,y+166.,(w+4.)/6.-4.,32.,etiquetas[i],FString(TEXT("red.filtro."))+claves[i],Tipo==claves[i],10);
    }else p.Txt(x,y+172.,TEXT("ÚLTIMAS FICHAS CONSULTADAS"),11,p.Gris,true,w);
    const int n=VerConsulta?Lista.Num():Historia.Num();
    for(int z=0;z<6;z++){
        int j=PagBus*6+z;if(j>=n)break;
        FString id=VerConsulta?Lista[j].Id:Historia[j];auto* r=Red.Nodo(id);if(!r)continue;
        int paso=VerConsulta?Lista[j].N:0;
        double yy=y+213.+79.*z;
        bool sel=id==Pos.Id&&(!VerConsulta||Pos.Paso==paso);
        p.Caja(x,yy,w,72.,sel?Seleccion:Sub);
        if(sel)p.Caja(x,yy,2.,72.,p.Menta);
        FString etiqueta=Rotulo(r->Tipo);
        if(paso>0)etiqueta+=FString::Printf(TEXT("    /    Paso %d"),paso);
        else if(r->Pieza!=INDEX_NONE)etiqueta+=TEXT("    /    ")+FString::FromInt(r->Pieza);
        else if(r->Grupo.Len())etiqueta+=TEXT("    /    ")+Grupo(r->Grupo);
        p.Txt(x+13.,yy+8.,Cortar(p,etiqueta,10.,w-25.,true),10,Tinta(r->Tipo),true,w-25.);
        p.Parrafo(x+13.,yy+26.,w-27.,r->Titulo,12,p.Blanco,2,false,true);
        p.Hit(x,yy,w,72.,Con(VerConsulta?TEXT("red.buscar."):TEXT("red.prev."),j));
    }
    if(VerConsulta&&!n){
        p.Parrafo(x,y+222.,w,Aviso.Len()?Aviso:FString(TEXT("No encontré una coincidencia con ese filtro. Probá con un órgano, una técnica o un tiempo del vídeo como R20 02:12.")),13,p.Blanco,5);
        if(Aviso.StartsWith(TEXT("Material educativo."))){
            p.Parrafo(x,y+376.,w,TEXT("Podés buscar el mecanismo de un medicamento o comparar los resultados de un estudio."),13,p.Gris,4);
            if(Consulta.Contains(TEXT("omeprazol"),ESearchCase::IgnoreCase))
                p.Boton(x,y+484.,w,40.,TEXT("Ver la bomba de protones"),TEXT("red.ejemplo.proteina_bomba"),false,12,p.Menta);
        }
    }
    if(!VerConsulta&&n<4){
        double y0=y+230.+79.*n;
        p.Txt(x,y0,TEXT("PROBÁ ESTAS BÚSQUEDAS"),10,p.Gris,true,w);
        const TCHAR* ejemplos[]={TEXT("oxígeno en el músculo"),TEXT("pH arterial"),TEXT("losartán"),TEXT("R20 02:12")};
        for(int i=0;i<4;i++)p.Boton(x,y0+29.+43.*i,w,36.,ejemplos[i],FString(TEXT("red.ejemplo."))+ejemplos[i],false,12,p.Azul);
    }
    Paginas(p,x,y+h-37.,w,PagBus,n,6,true);
}

void FAstraCaminos::DibujarNodos(FAstraPintor& p,double x,double y,double w,double h){
    using namespace AstraLecturaRed;
    auto* n=Red.Nodo(Pos.Id);if(!n)return;
    if(!Vinculos.Num()){
        p.Parrafo(x,y+28.,w,TEXT("Esta ficha no tiene enlaces registrados. Podés revisar su procedencia en Fuentes o elegir otra ficha."),16,p.Gris,3);
        return;
    }
    const double nodo=w*.307,mitad=w*.5,centro=w*.254,xa=x+mitad-centro*.5,cy=y+146.;
    // Los dos extremos de cada arco se orientan en función del dato de origen;
    // el orden en pantalla sólo facilita la lectura.
    for(int r=0;r<6;r++){
        int i=Pos.Pag*6+r;if(!Vinculos.IsValidIndex(i))break;
        int k=Vinculos[i];auto* v=Red.Relacion(k);if(!v)continue;
        auto* f=Red.Nodo(v->Otro(Pos.Id));if(!f)continue;
        int lado=r%2,fila=r/2;
        const double yy=y+101.*fila,xi=lado?x+w-nodo:x;
        uint32 tinta=Tinta(f->Tipo);bool sel=k==Pos.Resalte;
        bool hover=p.Cursor.X>=xi&&p.Cursor.X<=xi+nodo&&p.Cursor.Y>=yy&&p.Cursor.Y<=yy+91.;
        Flecha(p,lado?xa+centro:xa,cy+(fila-1)*30.,lado?xi:xi+nodo,yy+45.,v->Desde!=Pos.Id,sel?tinta:0x446474);
        p.Caja(xi,yy,nodo,91.,sel?0x173845:hover?0x203747:Sub);
        p.Caja(xi,yy,3.,91.,tinta,sel?1.:.66);
        FString clase=Rotulo(f->Tipo).ToUpper();
        if(f->Pieza!=INDEX_NONE)clase+=TEXT("    ")+FString::FromInt(f->Pieza);
        p.Txt(xi+16.,yy+8.,clase,10,tinta,true,nodo-59.);
        p.Parrafo(xi+16.,yy+30.,nodo-38.,f->Titulo,13,p.Blanco,2,false,true);
        p.Txt(xi+nodo-38.,yy+8.,TEXT("›"),14,p.Gris,true,26.,2);
        p.Hit(xi,yy,nodo,91.,Con(sel?TEXT("red.saltar."):TEXT("red.resaltar."),k));
    }
    const uint32 color=Tinta(n->Tipo);
    const double ancla=cy-68.;
    p.Caja(xa,ancla,centro,136.,0x0C2D32);
    p.Caja(xa,ancla,centro,3.,color);
    p.Txt(xa+14.,ancla+16.,TEXT("FICHA ACTUAL"),10,color,true,centro-28.,1);
    p.Parrafo(xa+15.,ancla+42.,centro-30.,n->Titulo,14,p.Blanco,3,true,true);
    if(Pos.Paso>0)p.Txt(xa+15.,ancla+113.,FString::Printf(TEXT("Paso %d"),Pos.Paso),11,color,true,centro-30.,1);
    else p.Txt(xa+15.,ancla+113.,Rotulo(n->Tipo),11,color,true,centro-30.,1);
    const auto* r=Red.Relacion(Pos.Resalte);if(!r)return;
    auto* otro=Red.Nodo(r->Otro(Pos.Id));auto* a=Red.Nodo(r->Desde);auto* b=Red.Nodo(r->Hasta);
    if(!otro||!a||!b)return;
    const double info=y+314.,alto=h-314.,x2=x+w-221.;
    p.Caja(x,info,w,alto,Lado);p.Caja(x,info,3.,alto,Tinta(otro->Tipo));
    p.Txt(x+21.,info+13.,Cortar(p,r->Vinculo.ToUpper(),11.,w-284.,true),11,Tinta(otro->Tipo),true,w-284.);
    const FString tit=a->Titulo+TEXT("    →    ")+b->Titulo;
    p.Parrafo(x+21.,info+39.,w-267.,tit,14,p.Blanco,2,false,true);
    p.Parrafo(x+21.,info+96.,w-267.,r->Alcance,12,p.Gris,3);
    p.Boton(x2,info+16.,199.,42.,TEXT("Seguir vínculo    ›"),Con(TEXT("red.saltar."),Pos.Resalte),true,12);
    if(r->Fuentes.Num()){
        p.Boton(x2,info+68.,199.,38.,TEXT("Fuente del vínculo"),TEXT("red.citas"),false,12,p.Menta);
        FString numero=FString::FromInt(r->Fuentes.Num())+(r->Fuentes.Num()==1?TEXT(" referencia"):TEXT(" referencias"));
        p.Txt(x2,info+120.,numero,11,p.Gris,false,199.,1);
    }else p.Parrafo(x2,info+78.,199.,TEXT("Relación del atlas sin cita propia."),12,p.Gris,3,true);
}
void FAstraCaminos::DibujarPasos(FAstraPintor& p,double x,double y,double w,double h){
    using namespace AstraLecturaRed;
    auto* n=Red.Nodo(Pos.Id);if(!n)return;
    if(!n->Pasos.Num()){
        p.Caja(x,y,w,210.,Lado);
        p.Txt(x+24.,y+22.,TEXT("CÓMO EXPLORAR ESTA FICHA"),11,p.Menta,true,w-48.);
        p.Parrafo(x+24.,y+54.,w-46.,n->Instruccion.Len()?n->Instruccion:TEXT("Consultá los vínculos para encontrar la clase o el estudio correspondiente."),16,p.Blanco,3);
        p.Parrafo(x+24.,y+137.,w-46.,n->Limite,13,p.Gris,3);
        p.Boton(x,y+234.,244.,44.,TEXT("Ver vínculos"),BotonId(0),true,13);
        p.Boton(x+258.,y+234.,244.,44.,TEXT("Consultar fuentes"),BotonId(2),false,13);
        return;
    }
    for(int j=0;j<5;j++){
        int i=Pos.Pag*5+j;if(!n->Pasos.IsValidIndex(i))break;
        const auto& f=n->Pasos[i];double yy=y+99.*j,xx=x+160.;
        bool sel=Pos.Paso==f.N;
        p.Caja(x,yy,w,91.,sel?Seleccion:Sub);p.Caja(x,yy,3.,91.,sel?p.Menta:Regla);
        p.Txt(x+17.,yy+13.,Tramo(f),13,sel?p.Menta:p.Blanco,true,131.);
        p.Txt(x+17.,yy+46.,FString::Printf(TEXT("Hasta   %s"),*Tiempo(f.Fin)),11,p.Gris,false,131.);
        p.Caja(x+143.,yy+12.,1.,67.,Regla);
        p.Parrafo(xx,yy+12.,w-294.,f.Texto,13,p.Blanco,3);
        p.Hit(x,yy,w-125.,91.,Con(TEXT("red.paso."),f.N));
        p.Boton(x+w-121.,yy+23.,104.,42.,sel?TEXT("Abrir"):TEXT("Elegir"),sel?FString(TEXT("red.ir")):Con(TEXT("red.paso."),f.N),sel,12);
    }
}
void FAstraCaminos::DibujarFuentes(FAstraPintor& p,double x,double y,double w,double h){
    using namespace AstraLecturaRed;
    auto* n=Red.Nodo(Pos.Id);if(!n)return;
    const auto* e=Red.Paso(Pos.Id,Pos.Paso);
    const auto* v=Red.Relacion(Pos.Resalte);
    bool especifica=Pos.CitasDelVinculo&&v;
    const auto& refs=especifica?v->Fuentes:Referencias;
    FString desc=especifica?TEXT("REFERENCIAS DEL VÍNCULO    /    ")+v->Vinculo.ToUpper():TEXT("REFERENCIAS DE LA FICHA");
    p.Txt(x,y+2.,Cortar(p,desc,11,w-228.,true),11,p.Menta,true,w-228.);
    if(especifica)p.Boton(x+w-209.,y-5.,209.,32.,TEXT("Todas las de la ficha"),BotonId(2),false,11);
    for(int j=0;j<5;j++){
        int i=Pos.Pag*5+j;if(!refs.IsValidIndex(i))break;
        int id=refs[i];auto* f=Red.Fuente(id);if(!f)continue;
        double yy=y+36.+79.*j;
        p.Caja(x,yy,w,72.,Sub);
        const FString claveFuente=FString::Printf(TEXT("Fuente %d"),id+1);
        const FString nombreFuente=Red.Resolver(claveFuente).IsEmpty()?f->Titulo:claveFuente+TEXT("   ·   ")+f->Titulo;
        p.Txt(x+18.,yy+8.,Cortar(p,nombreFuente,13,w-245.,true),13,p.Blanco,true,w-237.);
        FString sitio=Dominio(f->Url),rol;
        if(especifica&&v->Roles.IsValidIndex(i))rol=v->Roles[i];
        else if(!especifica&&e&&e->Fuentes.Contains(id))rol=FString::Printf(TEXT("Paso %d"),Pos.Paso);
        else rol=TEXT("Contexto general");
        p.Txt(x+18.,yy+39.,sitio+TEXT("    /    ")+rol,11,p.Azul,false,w-215.);
        p.Boton(x+w-183.,yy+15.,169.,40.,TEXT("Copiar enlace"),Con(TEXT("red.copiar."),id),false,12,p.Menta);
    }
    if(!refs.Num()){
        p.Parrafo(x,y+54.,w,TEXT("Esta entrada se refiere al inventario o a una relación del programa. No tiene una publicación asociada de forma directa."),16,p.Blanco,3);
        p.Parrafo(x,y+156.,w,n->Instruccion,14,p.Gris,4);
        p.Boton(x,y+289.,235.,42.,TEXT("Explorar vínculos"),BotonId(0),true,12);
    }
    FString nota=especifica?v->Alcance:n->Limite;
    if(nota.IsEmpty())nota=TEXT("Las referencias generales fundamentan la ficha completa. No documentan necesariamente cada frase por separado.");
    p.Parrafo(x,y+437.,w,nota,12,p.Oro,2);
}

void FAstraCaminos::DibujarRuta(FAstraPintor& p,double x,double y,double w,double h){
    using namespace AstraLecturaRed;
    auto* a=Red.Nodo(Fijado);auto* b=Red.Nodo(Pos.Id);if(!b)return;
    p.Caja(x,y,w,76.,Lado);
    const double m=(w-275.)*.5;
    p.Txt(x+16.,y+10.,TEXT("DESDE"),10,p.Menta,true,m-20.);
    p.Txt(x+16.,y+35.,Cortar(p,a?a->Titulo:TEXT("Elegí el origen"),14,m-30.,true),14,p.Blanco,true,m-24.);
    p.Hit(x,y,m,76.,TEXT("red.desde"));
    p.Txt(x+m+4.,y+25.,TEXT("›"),18,p.Menta,true,25.,1);
    p.Txt(x+m+43.,y+10.,TEXT("HASTA"),10,p.Azul,true,m-2.);
    p.Txt(x+m+43.,y+35.,Cortar(p,b->Titulo,14,m-34.,true),14,p.Blanco,true,m-28.);
    p.Boton(x+w-221.,y+16.,204.,41.,a?TEXT("Quitar origen"):TEXT("Fijar origen aquí"),a?TEXT("red.soltar"):TEXT("red.fijar"),false,12);
    p.Boton(x,y+90.,248.,36.,TEXT("Respetar las flechas"),TEXT("red.direccion"),Ordenada,12);
    p.Boton(x+260.,y+90.,216.,36.,TEXT("Solo anatomía"),TEXT("red.anatomia"),SoloEstructuras,12);
    if(Camino.Num())p.Txt(x+493.,y+97.,FString::Printf(TEXT("%d %s    /    hasta 8 por consulta"),Camino.Num(),Camino.Num()==1?TEXT("vínculo"):TEXT("vínculos")),12,p.Gris,false,w-499.,2);
    if(!a||a==b||!Camino.Num()){
        FString ext=!a?TEXT("Elegí una ficha y pulsá «Fijar inicio de camino». Buscá después el destino en el panel izquierdo."):
            a==b?TEXT("El origen y el destino coinciden. Elegí otra ficha en la columna izquierda y regresá a Camino."):
            TEXT("No encontré un camino de hasta ocho vínculos con estos filtros. Podés ampliar la búsqueda cambiando las opciones de arriba.");
        p.Parrafo(x+7.,y+183.,w-24.,ext,17,p.Blanco,3);
        p.Parrafo(x+7.,y+313.,w-24.,TEXT("Para relacionar una estructura y un medicamento, probá con «bronquio» y «salbutamol». Las flechas muestran la dirección registrada en el atlas."),14,p.Gris,3);
        return;
    }
    for(int j=0;j<4;j++){
        int i=Pos.Pag*4+j;
        if(!Camino.IsValidIndex(i)||!Trayecto.IsValidIndex(i+1))break;
        auto* r=Red.Relacion(Camino[i]);auto* nx=Red.Nodo(Trayecto[i]);auto* fin=Red.Nodo(Trayecto[i+1]);
        if(!r||!nx||!fin)continue;
        bool frente=nx->Id==r->Desde;double yy=y+145.+87.*j,ww=(w-100.)*.36,central=w-ww*2.-79.;
        p.Caja(x,yy,w,79.,Sub);
        p.Txt(x+14.,yy+27.,FString::Printf(TEXT("%02d"),i+1),12,p.Gris,true,37.);
        p.Parrafo(x+53.,yy+15.,ww-30.,nx->Titulo,13,Tinta(nx->Tipo),2,false,true);
        p.Hit(x+47.,yy,ww-12.,79.,Con(TEXT("red.ruta."),i));
        const double c=x+ww+43.;
        p.Txt(c,yy+14.,frente?TEXT("→"):TEXT("←"),15,p.Menta,true,central,1);
        p.Txt(c,yy+43.,Cortar(p,r->Vinculo,11,central-8.),11,p.Gris,false,central,1);
        p.Parrafo(x+w-ww+4.,yy+15.,ww-23.,fin->Titulo,13,Tinta(fin->Tipo),2,false,true);
        p.Hit(x+w-ww,yy,ww,79.,Con(TEXT("red.ruta."),i+1));
    }
}