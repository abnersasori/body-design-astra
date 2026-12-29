// La selección del órgano determina la ficha. Todos los datos proceden de aula.json.
// Un resultado en un grupo no se aplica al estado del modelo ni modifica la simulación.
#include "AstraEvidencia.h"
#include "AstraPantalla.h"
#include "HAL/PlatformApplicationMisc.h"
namespace AstraResultado {
using namespace AstraDatos;
using P=FAstraPintor;
static FObjeto Ficha(const FAstraAtlas& a){
    auto f=a.Medicacion.Find(a.Vinculo(TEXT("alteracion")));
    if(!f||!(*f).IsValid()||!(*f)->HasTypedField<EJson::Object>(TEXT("publicacion")))return {};
    return (*f)->GetObjectField(TEXT("publicacion"));
}
static FString Numero(double v,int d){
    const int dec=FMath::Clamp(d,0,5);
    FString res;
    switch(dec){
        case 0:res=FString::Printf(TEXT("%.0f"),v);break;
        case 1:res=FString::Printf(TEXT("%.1f"),v);break;
        case 2:res=FString::Printf(TEXT("%.2f"),v);break;
        case 3:res=FString::Printf(TEXT("%.3f"),v);break;
        case 4:res=FString::Printf(TEXT("%.4f"),v);break;
        default:res=FString::Printf(TEXT("%.5f"),v);break;
    }
    return res.Replace(TEXT("."),TEXT(","));
}
static FString Eje(double v){
    if(FMath::Abs(v)<.000001)return TEXT("0");
    FString s=Numero(v,5);
    while(s.EndsWith(TEXT("0")))s.LeftChopInline(1);
    if(s.EndsWith(TEXT(",")))s.LeftChopInline(1);
    return s;
}
static void Barras(P& p,FObjeto f,double x,double y,double w){
    auto& filas=f->GetArrayField(TEXT("filas"));if(!filas.Num())return;
    const int dec=int(f->GetNumberField(TEXT("decimales")));
    const double maximo=FMath::Max(.000001,f->GetNumberField(TEXT("maximo")));
    const double columna=FMath::Min(274.,w*.24);
    double x0=x+columna,fin=x+w-107.,an=fin-x0;
    double alto=147.,paso=alto/filas.Num();
    for(int i=0;i<=4;i++){
        const double pos=x0+an*.25*i;
        p.Linea2(pos,y,pos,y+alto,i==0?p.Menta:p.Linea,1.f);
        p.Txt(pos-46,y+alto+5,Eje(i*.25*maximo),11,p.Gris,false,92.,1);
    }
    int j=0;
    for(auto& fila:filas){
        auto& row=fila->AsArray();if(row.Num()<3)continue;
        double centro=y+(j+.5)*paso;
        uint32 color=j==0?p.Menta:j==1?p.Azul:p.Oro;
        double v=row[1]->AsNumber();FString detalle=row[2]->AsString();
        p.Txt(x,centro-(detalle.Len()?21.:11.),row[0]->AsString(),13,p.Blanco,true,columna-18.);
        if(detalle.Len())p.Txt(x,centro+1.,detalle,11,p.Gris,false,columna-18.);
        double largo=FMath::Clamp(v/maximo,0.,1.)*an;
        p.Caja(x0,centro-10.,an,20.,p.Linea,.44f);
        if(largo>0.)p.Caja(x0,centro-10.,largo,20.,color);
        p.Txt(fin+10.,centro-16.,Numero(v,dec),18,color,true,88.,2);
        ++j;
    }
}
static void Intervalo(P& p,FObjeto f,double x,double y,double w){
    auto& fila=f->GetArrayField(TEXT("razon"));if(fila.Num()!=3)return;
    const int dec=int(f->GetNumberField(TEXT("decimales")));
    const double maximo=FMath::Max(1.,f->GetNumberField(TEXT("maximo")));
    double ini=x+27.,an=w-54.,nivel=y+79.;
    auto X=[&](double v){return ini+an*FMath::Clamp(v/maximo,0.,1.);};
    double v=fila[0]->AsNumber(),lo=fila[1]->AsNumber(),hi=fila[2]->AsNumber();
    p.Caja(ini,nivel-27.,an,54.,p.Clara);
    p.Linea2(ini,nivel,X(maximo),nivel,p.Tenue);
    for(int j=0;j<=4;j++){
        const double dato=maximo*j*.25,pos=X(dato);
        p.Linea2(pos,nivel+27,pos,nivel+34,p.Tenue,1.25f);
        if(FMath::Abs(pos-X(1.))>143.)p.Txt(pos-33,nivel+36,Eje(dato),11,p.Gris,false,66,1);
    }
    p.Caja(X(1.)-1,nivel-62.,2.,96.,p.Oro);
    const double c=FMath::Clamp(X(1.),x+128.,x+w-128.);
    p.Txt(c-121,nivel+35.,TEXT("1   /   Sin diferencia"),12,p.Oro,true,242.,1);
    p.Caja(X(lo),nivel-2.,X(hi)-X(lo),4.,p.Menta);
    for(double d:{lo,hi})p.Caja(X(d)-1.5,nivel-13.,3.,26.,p.Menta);
    p.Caja(X(v)-8.,nivel-8.,16.,16.,p.Blanco);
    p.Txt(x+1.,y+8.,TEXT("Intervalo     ")+Numero(lo,dec)+TEXT("   a   ")+Numero(hi,dec),13,p.Menta,true,w*.55);
    p.Txt(x+w*.56,y+3.,TEXT("Estimación     ")+Numero(v,dec),16,p.Blanco,true,w*.435,2);
    p.Txt(x,nivel+74,TEXT("Las marcas de los extremos representan los límites del intervalo publicado."),11,p.Gris,false,w,1);
}
static void Pregunta(P& p,FObjeto f,double x,double y,double w){
    auto& a=p.A;
    const int elegida=a.PaginaRelacion-1,correcta=int(f->GetNumberField(TEXT("correcta")));
    auto& ops=f->GetArrayField(TEXT("opciones"));
    if(ops.Num()!=2)return;
    const bool activa=elegida==0||elegida==1,acierto=activa&&elegida==correcta;
    const double mitad=(w-15.)*.5;
    p.Txt(x,y,TEXT("COMPROBÁ LA LECTURA"),11,p.Menta,true,w-190.);
    if(activa){
        p.Txt(x+w-180.,y,TEXT("Intentar otra vez"),11,p.Gris,true,174.,2);
        p.Hit(x+w-181.,y-4.,179.,26.,TEXT("publicacion.reinicia"));
    }
    p.Parrafo(x,y+26.,w,Cadena(f,TEXT("pregunta")),15,p.Blanco,2,false,true);
    double top=y+87.;
    for(int j=0;j<2;j++){
        double xi=x+(mitad+15.)*j;
        const uint32 color=(activa&&correcta==j)?p.Menta:elegida==j?p.Rojo:p.Gris;
        p.Caja(xi,top,mitad,83.,activa&&correcta==j?0x123A39:p.Clara);
        p.Caja(xi,top,3.,83.,color);
        p.Txt(xi+18.,top+23.,j?TEXT("B"):TEXT("A"),16,color,true);
        double an=mitad-66.;
        FString opcion=ops[j]->AsString();
        double h=p.Mide(opcion,13.)>an?17.:28.;
        p.Parrafo(xi+50.,top+h,an,opcion,13,p.Blanco,2);
        p.Hit(xi,top,mitad,83.,j?TEXT("publicacion.b"):TEXT("publicacion.a"));
    }
    if(activa){
        p.Txt(x,y+191.,acierto?TEXT("Correcto"):TEXT("Volvé a mirar"),12,acierto?p.Menta:p.Oro,true,147.);
        p.Parrafo(x+158.,y+189.,w-158.,Cadena(f,TEXT("razonamiento")),13,p.Blanco,3);
    }else{
        p.Txt(x,y+191.,TEXT("Elegí una respuesta para ver el razonamiento. Podés volver a la clase en el mismo instante."),12,p.Gris,false,w);
    }
}
}
// El resaltado sigue al panel también en una ventana 16:10 o ultrapanorámica.
bool AstraAnclaEstudio(FAstraPintor& p,const FString& clave,FVector2D& cen,FVector2D& lado){
    const double m=FMath::Min(520.,p.W*.307),x=m+47.,w=p.W-x-43.,iz=38.,an=m-76.;
    auto zona=[&](double xx,double yy,double ww,double hh){
        cen=FVector2D(xx+ww*.5,yy+hh*.5);lado=FVector2D(ww,hh);return true;
    };
    if(clave==TEXT("titulo"))return zona(x-9.,123.,w+17.,55.);
    if(clave==TEXT("muestra"))return zona(iz-12.,271.,an+24.,221.);
    if(clave==TEXT("limite"))return zona(iz-12.,498.,an+24.,219.);
    if(clave==TEXT("medicion"))return zona(x-9.,181.,w+17.,87.);
    if(clave==TEXT("grafico"))return zona(x-9.,270.,w+17.,185.);
    if(clave==TEXT("lectura"))return zona(x-5.,462.,w+10.,121.);
    if(clave==TEXT("pregunta"))return zona(x-8.,632.,w+16.,56.);
    if(clave==TEXT("opciones"))return zona(x-8.,689.,w+16.,95.);
    if(clave==TEXT("opcionA"))return zona(x-5.,689.,(w-15.)*.5+10.,95.);
    if(clave==TEXT("opcionB"))return zona(x+(w+15.)*.5-5.,689.,(w-15.)*.5+10.,95.);
    if(clave==TEXT("razonamiento"))return zona(x-7.,789.,w+14.,99.);
    if(clave.StartsWith(TEXT("barra"))){
        auto f=AstraResultado::Ficha(p.A);
        if(f&&f->HasField(TEXT("filas"))){
            int j=FCString::Atoi(*clave.Mid(5)),n=f->GetArrayField(TEXT("filas")).Num();
            if(n>j&&j>=0)return zona(x-9.,276.+147.*j/n,w+18.,147./n);
        }
    }
    return false;
}
bool AstraTieneEstudio(const FAstraAtlas& a){return AstraResultado::Ficha(a).IsValid();}
bool AstraMandoEstudio(FAstraAtlas& a,const FString& orden){
    if(a.Panel!=TEXT("aula.publicacion")||!orden.StartsWith(TEXT("publicacion.")))return false;
    auto f=AstraResultado::Ficha(a);if(!f)return false;
    if(orden==TEXT("publicacion.copia")){
        FPlatformApplicationMisc::ClipboardCopy(*AstraDatos::Cadena(f,TEXT("url")));
        a.Estado=TEXT("Enlace copiado");
    }
    else if(orden==TEXT("publicacion.a"))a.PaginaRelacion=1;
    else if(orden==TEXT("publicacion.b"))a.PaginaRelacion=2;
    else if(orden==TEXT("publicacion.reinicia"))a.PaginaRelacion=0;
    return true;
}
void AstraPintaEstudio(FAstraPintor& p){
    using namespace AstraResultado;
    auto& a=p.A;auto f=Ficha(a);
    p.Caja(0,65,p.W,p.H-65,0x091521);
    p.Boton(p.W-184.,84.,144.,38.,TEXT("Cerrar   ×"),TEXT("atras"),false,12);
    if(!f)return;
    auto t=[&](const TCHAR* k){return AstraDatos::Cadena(f,k);};
    double m=FMath::Min(520.,p.W*.307),x=m+47.,w=p.W-x-43.,iz=38.,an=m-76.;
    auto* farm=a.Medicacion.Find(a.Vinculo(TEXT("alteracion")));
    p.Caja(0,65,m,p.H-65,0x0F2332);
    p.Caja(m-1,65,1,p.H-65,p.Linea);
    p.Txt(iz,99.,a.Cap().Grupo.ToUpper()+TEXT("    /    FARMACOLOGÍA"),11,p.Oro,true,an);
    const FString Titular=FAstraEvidencia::Titulo(a);
    if(!Titular.IsEmpty()){
        if(!a.Grabador)p.Boton(p.W-391.,84.,194.,38.,TEXT("Interpretar    I"),TEXT("evidencia.abrir"),false,12,p.Menta);
        p.Parrafo(iz,142.,an,Titular,18,p.Blanco,3,false,true);
    }else if(farm)p.Parrafo(iz,142.,an,AstraDatos::Cadena(*farm,TEXT("intervencion")),19,p.Blanco,3,false,true);
    p.Caja(iz,252.,an,1,p.Linea);
    p.Txt(iz,279.,TEXT("A QUIÉNES SE ESTUDIÓ"),11,p.Menta,true,an);
    p.Parrafo(iz,311.,an,t(TEXT("muestra")),14,p.Blanco,7);
    p.Txt(iz,506.,TEXT("ALCANCE DEL RESULTADO"),11,p.Oro,true,an);
    p.Parrafo(iz,538.,an,t(TEXT("limite")),14,p.Blanco,7);
    p.Caja(iz,733.,an,1,p.Linea);
    p.Txt(iz,752.,TEXT("PUBLICACIÓN"),10,p.Tenue,true,an);
    p.Txt(iz,777.,t(TEXT("estudio")),13,p.Blanco,true,an);
    p.Boton(iz,816.,an,42.,a.Estado==TEXT("Enlace copiado")?a.Estado:TEXT("Copiar enlace del estudio"),TEXT("publicacion.copia"),false,12,p.Menta);
    p.Txt(x,94.,TEXT("LECTURA DE DATOS     /     INVESTIGACIÓN CLÍNICA"),11,p.Menta,true,w-370.);
    p.Txt(x,130.,t(TEXT("titulo")),21,p.Blanco,true,w);
    p.Parrafo(x,184.,w,t(TEXT("medicion")),15,p.Blanco,2);
    p.Txt(x,244.,t(TEXT("unidad")),12,p.Gris,true,w);
    if(f->HasField(TEXT("razon")))Intervalo(p,f,x,276.,w);else Barras(p,f,x,276.,w);
    p.Caja(x,465.,w,115.,p.Tarjeta);
    p.Caja(x,465.,3.,115.,p.Menta);
    p.Parrafo(x+20.,482.,w-40.,t(TEXT("lectura")),14,p.Blanco,4);
    Pregunta(p,f,x,608.,w);
}

