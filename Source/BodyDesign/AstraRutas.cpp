// La lista conserva las clases de origen. No reemplaza la selección anatómica ni guarda datos de un paciente.
#include "AstraRutas.h"
#include "AstraPantalla.h"
#include "AstraTaller.h"
#include "AstraRealidad.h"
namespace AstraRutas {
using namespace AstraDatos;
using A=FAstraAtlas;
using P=FAstraPintor;
static bool LeerTemas(A& a){
    if(a.Temas.Num())return true;
    FObjeto f=AstraDatos::Leer(TEXT("rutas.json"));
    if(!f||!f->HasField(TEXT("temas")))return false;
    for(auto& v:f->GetArrayField(TEXT("temas"))){
        auto ob=v->AsObject();if(ob)a.Temas.Add(ob);
    }
    for(auto& v:f->GetArrayField(TEXT("practicas"))){
        auto ob=v->AsObject();if(ob)a.Practicas.Add(Cadena(ob,TEXT("base")),ob);
    }
    return a.Temas.Num()>0;
}
static TArray<int32> Seleccion(A& a,int32 j){
    TArray<int32> l;
    if(a.Temas.IsValidIndex(j))for(auto& v:a.Temas[j]->GetArrayField(TEXT("clases"))){
        if(auto* i=a.Indice.Find(v->AsString()))l.Add(*i);else return {};
    }
    return l;
}
static void Quitar(A& a){
    if(a.RutaActiva>=0)a.Auto=a.ContinuoPrevio;
    a.RutaActiva=-1;a.Itinerario.Reset();a.SigueTaller=false;a.GuiaVista=false;
}
static bool Comenzar(A& a,int32 j,int pos=0){
    auto lista=Seleccion(a,j);if(!lista.IsValidIndex(pos))return false;
    Quitar(a);
    a.ContinuoPrevio=a.Auto;a.Auto=true;a.Itinerario=MoveTemp(lista);
    a.RutaActiva=a.TemaSeleccionado=j;
    a.Ver(a.Itinerario[pos]);return true;
}
bool Abrir(A& a,const FString& clave){
    if(clave!=TEXT("recorridos")&&clave!=TEXT("rutas")&&clave!=TEXT("cursos")&&clave!=TEXT("curso")&&
       clave!=TEXT("documental")&&!clave.StartsWith(TEXT("curso "))&&!clave.StartsWith(TEXT("ruta ")))return false;
    if(!LeerTemas(a))return false;
    FString resto=clave==TEXT("documental")?clave:clave.Mid(clave.StartsWith(TEXT("ruta "))?5:6).TrimStartAndEnd();
    if(resto==TEXT("completo"))resto=TEXT("documental");
    if(resto==TEXT("respiracion")||resto==TEXT("musculo y oxigeno"))resto=TEXT("oxigeno");
    if(resto==TEXT("infarto")||resto==TEXT("coagulo"))resto=TEXT("coagulacion");
    if(resto==TEXT("farmacos")||resto==TEXT("dianas"))resto=TEXT("moleculas");
    if(resto==TEXT("estudios"))resto=TEXT("farmacologia");
    if(resto==TEXT("energia"))resto=TEXT("krebs");
    if(resto==TEXT("calor")||resto==TEXT("proteina"))resto=TEXT("proteinas");
    if(resto==TEXT("rana"))resto=TEXT("historia");
    if(resto==TEXT("imagenes"))resto=TEXT("imagen");
    if(resto.Len())for(int j=0;j<a.Temas.Num();j++){
        if(Cadena(a.Temas[j],TEXT("id"))==resto)return Comenzar(a,j);
    }
    if(!a.InicioListo)a.Ver(0);
    a.Tocar(TEXT("aula.rutas"));return true;
}
bool Mando(A& a,const FString& cod){
    if(cod==TEXT("aula.rutas")){
        LeerTemas(a);
        if(a.RutaActiva>=0)a.TemaSeleccionado=a.RutaActiva;
        return false; // La mesa común conserva el instante y la pausa al abrir.
    }
    if(a.Panel!=TEXT("aula.rutas")||!cod.StartsWith(TEXT("ruta.")))return false;
    if(cod.StartsWith(TEXT("ruta.tema."))){
        int32 j=FCString::Atoi(*cod.Mid(10));if(a.Temas.IsValidIndex(j))a.TemaSeleccionado=j;
        a.PaginaRelacion=0;return true;
    }
    if(cod==TEXT("ruta.menos")||cod==TEXT("ruta.mas")){
        int32 n=Seleccion(a,a.TemaSeleccionado).Num();
        a.PaginaRelacion=FMath::Clamp(a.PaginaRelacion+(cod==TEXT("ruta.mas")?1:-1),0,FMath::Max(0,(n-1)/16));return true;
    }
    if(cod==TEXT("ruta.salir")){
        Quitar(a);a.PrepararMenu();a.Tocar(TEXT("atras"));return true;
    }
    if(cod.StartsWith(TEXT("ruta.ver.")))return Comenzar(a,a.TemaSeleccionado,FCString::Atoi(*cod.Mid(9)));
    return false;
}
bool Preparar(A& a){
    a.GuiaVista=false;a.SigueTaller=false;
    if(a.RutaActiva<0)return false;
    const int idx=a.Itinerario.Find(a.Actual);
    if(idx==INDEX_NONE){Quitar(a);return false;}
    a.Menu=a.Itinerario;a.Desplazamiento=FMath::Max(0,idx-7);return true;
}
static void Terminar(A& a){
    a.Tiempo=FMath::Max(.0,a.Cap().Duracion-.02);a.PararVoz();a.Pausa=true;
    a.Restaurando=false;a.Auto=false;
}
bool Paso(A& a,int dir,bool fin){
    if(a.RutaActiva<0||!a.Itinerario.Num()||a.Grabador)return false;
    int idx=a.Itinerario.Find(a.Actual);
    if(idx==INDEX_NONE){Quitar(a);return false;}
    if(fin&&!a.GuiaVista){
        a.GuiaVista=true;
        if(auto* t=a.Practicas.Find(a.Cap().Id)){
            const FString panel=Cadena(*t,TEXT("panel"));
            a.Tiempo=FMath::Max(.0,a.Cap().Duracion-.02);
            a.Tocar(panel==TEXT("piezas")?FString(TEXT("formas.ir.2242")):panel);
            if(AstraTaller::Iniciar(a,Cadena(*t,TEXT("id")))){
                a.SigueTaller=true;return true;
            }
            if(a.Panel.Len())a.Tocar(TEXT("atras"));
        }
    }
    if(a.Itinerario.IsValidIndex(idx+dir))a.Ver(a.Itinerario[idx+dir]);
    else if(fin)Terminar(a);
    else if(dir<0)a.Ver(a.Actual);
    return true;
}
bool EsFinal(A& a){
    if(!a.SigueTaller||a.Grabador||!a.Taller||!AstraTaller::Terminado(a))return false;
    a.SigueTaller=false;
    if(!a.Auto)return false;
    AstraTaller::Cerrar(a);AstraRealidad::Fin(a);a.Panel.Reset();
    a.Restaurando=false;return Paso(a,1,true);
}
FString Etiqueta(A& a,int32 k){
    const auto& c=a.Capitulos[k];
    if(c.Seccion==TEXT("farmacologia")){
        if(auto* obj=a.Medicacion.Find(c.Id.Mid(3)))return TEXT("Trat.   ")+Cadena(*obj,TEXT("intervencion"));
        return TEXT("Trat.   ")+c.Bajada;
    }
    return c.Titulo;
}
void Lateral(P& p){
    auto& a=p.A;
    const bool activa=a.Temas.IsValidIndex(a.RutaActiva);
    p.Txt(21,83,activa?TEXT("CAMBIAR RECORRIDO   ›"):TEXT("RECORRIDOS POR TEMA   ›"),11,p.Menta,true,242.);
    p.Hit(10,68,258.,39.,TEXT("aula.rutas"));
    p.Txt(18,111,activa?Cadena(a.Temas[a.RutaActiva],TEXT("titulo")):a.GrupoActual,22.,p.Blanco,true,248.);
}
static FString Minutos(double d){
    int32 n=FMath::RoundToInt32(d/60.);
    return n>=60?FString::Printf(TEXT("%d h %02d min"),n/60,n%60):FString::Printf(TEXT("%d min"),n);
}
void Mostrar(P& p){
    auto& a=p.A;
    const double b=FMath::Min(444.,p.W*.272),x=b+43.,w=p.W-x-45.,h=p.H;
    p.Caja(0.,65.,p.W,h-65.,0x091521);
    p.Caja(0.,65.,b,h-65.,0x0F2230);
    p.Boton(p.W-178.,87.,135.,39.,TEXT("Cerrar   ×"),TEXT("atras"),false,12);
    if(!LeerTemas(a)||!a.Temas.IsValidIndex(a.TemaSeleccionado))return;
    auto z=a.Temas[a.TemaSeleccionado];
    p.Txt(31.,98.,TEXT("RECORRIDOS POR TEMA"),11,p.Menta,true,b-69.);
    for(int i=0;i<a.Temas.Num();i++){
        double yi=141.+i*40.;
        bool sel=a.TemaSeleccionado==i;
        if(sel)p.Caja(14,yi,b-28.,40.,0x19403F);
        else if(p.Cursor.X>=14.&&p.Cursor.X<b-14.&&p.Cursor.Y>=yi&&p.Cursor.Y<yi+40.)p.Caja(14.,yi,b-28.,40.,p.Clara);
        if(sel)p.Caja(14.,yi,3.,40.,p.Menta);
        p.Txt(30.,yi+11.,FString::Printf(TEXT("%02d"),i+1),10,sel?p.Menta:p.Tenue,true,32.);
        p.Txt(69.,yi+8.,Cadena(a.Temas[i],TEXT("titulo")),13,sel?p.Blanco:p.Gris,sel,b-102.);
        p.Hit(14.,yi,b-28.,41.,TEXT("ruta.tema.")+FString::FromInt(i));
    }
    if(a.RutaActiva>=0)p.Boton(28.,h-64.,b-56.,39.,TEXT("Salir del recorrido actual"),TEXT("ruta.salir"),false,12,p.Oro);
    auto lista=Seleccion(a,a.TemaSeleccionado);
    p.Txt(x,96.,TEXT("ANATOMY ASTRA    /    RECORRIDO GUIADO"),11,p.Menta,true,w-165.);
    p.Txt(x,142.,Cadena(z,TEXT("titulo")),24,p.Blanco,true,w-241.);
    p.Boton(x+w-206.,147.,206.,44.,TEXT("Empezar   ›"),TEXT("ruta.ver.0"),true,13);
    p.Parrafo(x,203.,w-32.,Cadena(z,TEXT("pregunta")),15,p.Gris,2);
    FString info=FString::Printf(TEXT("%d clases     /     %d prácticas con voz     /     "),lista.Num(),int(z->GetNumberField(TEXT("guias"))))+Minutos(z->GetNumberField(TEXT("duracion")));
    p.Txt(x,277.,info,12,p.Oro,true,w-228.);
    const int32 np=FMath::Max(1,(lista.Num()+15)/16);
    const int32 q=FMath::Clamp(a.PaginaRelacion,0,np-1);
    if(np>1){
        if(q)p.Boton(p.W-240.,269.,53.,34.,TEXT("‹"),TEXT("ruta.menos"));
        p.Txt(p.W-184.,275.,FString::Printf(TEXT("%d / %d"),q+1,np),12,p.Gris,true,83.,1);
        if(q+1<np)p.Boton(p.W-98.,269.,53.,34.,TEXT("›"),TEXT("ruta.mas"));
    }
    double ancho=(w-23.)/2.;
    for(int j=0;j<16;j++){
        int pos=q*16+j;if(!lista.IsValidIndex(pos))break;
        int k=lista[pos];
        auto& c=a.Capitulos[k];
        const double iz=x+(j/8)*(ancho+23.),yy=325.+(j%8)*60.;
        const bool en=a.RutaActiva==a.TemaSeleccionado&&k==a.Actual;
        const bool encima=p.Cursor.X>=iz&&p.Cursor.X<iz+ancho&&p.Cursor.Y>=yy&&p.Cursor.Y<yy+57.;
        const bool ensayo=c.Seccion==TEXT("farmacologia"),pat=c.Seccion==TEXT("patologias");
        const uint32 color=ensayo?p.Oro:pat?p.Rojo:p.Menta;
        p.Caja(iz,yy,ancho,57.,en?0x19403F:encima?p.Clara:p.Tarjeta);
        p.Txt(iz+11,yy+18.,FString::Printf(TEXT("%02d"),pos+1),11,color,true,35.);
        p.Txt(iz+54.,yy+5.,Etiqueta(a,k),12,p.Blanco,true,ancho-68.);
        FString rama=ensayo?TEXT("Tratamiento y estudio"):pat?TEXT("Patología"):c.Seccion==TEXT("normal")?TEXT("Función"):c.Seccion==TEXT("analisis")?TEXT("Instrumento"):c.Seccion==TEXT("historia")?TEXT("Experimento"):TEXT("Cirugía");
        if(a.Practicas.Contains(c.Id)&&!ensayo)rama+=pat?TEXT(" y molécula 3D"):TEXT(" y práctica");
        p.Txt(iz+54.,yy+30.,c.Grupo+TEXT("     /     ")+rama,10,color,false,ancho-68.);
        p.Hit(iz,yy,ancho,57.,TEXT("ruta.ver.")+FString::FromInt(pos));
    }
    p.Parrafo(x,829.,w,TEXT("Elegí una clase para empezar desde ahí. Con Continuo activo, las prácticas se abren en esta misma ventana. Podés pausar la guía o explorar libremente."),12,p.Gris,2);
}
}
