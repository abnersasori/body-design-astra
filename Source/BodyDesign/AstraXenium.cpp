#include "AstraXenium.h"
#include "AstraPantalla.h"
#include "AstraVolumen.h"
#include "ImageUtils.h"

// Estas estructuras no dependen del modelo anatómico. Fuente y pruebas
// independientes en CorteHumano/LEEME.md y CorteHumano/validacion.json.
namespace AstraXeniumInterno {
using Pintor=FAstraPintor;
using Objeto=AstraDatos::FObjeto;
constexpr uint32 Fondo=0x07131F, Hoja=0x0D1E2C, Alta=0x152B3B, Regla=0x294453,
    Texto=0xEFF7FA, Tenue=0xADC2CF, Menta=0x76E8CF, Oro=0xFFCA7A, Azul=0x91C8FF,
    Lila=0xD2B9FF, Rojo=0xFF9388, Tinta=0x071927;
constexpr int32 Filas=4;
static FString Valor(double v,int32 n=1) {
    return FString::Printf(TEXT("%.*f"),n,v).Replace(TEXT("."),TEXT(","));
}
static FLinearColor Color(uint32 rgb,float alfa=1.f) {
    FLinearColor c=FLinearColor::FromSRGBColor(FColor(uint8(rgb>>16),uint8(rgb>>8),uint8(rgb)));
    c.A=alfa;
    return c;
}
struct FImagen {
    TStrongObjectPtr<UTexture2D> ObjetoUE;
    FSlateBrush Pincel;
    bool Cargar(const TCHAR* ruta,int32 ancho,int32 alto) {
        TArray<uint8> buffer;
        if(!FFileHelper::LoadFileToArray(buffer,*AstraDatos::Ruta(ruta)))return false;
        ObjetoUE.Reset(FImageUtils::ImportBufferAsTexture2D(buffer));
        if(!ObjetoUE.IsValid()||ObjetoUE->GetSizeX()!=ancho||ObjetoUE->GetSizeY()!=alto)return false;
        Pincel.SetResourceObject(ObjetoUE.Get());
        Pincel.DrawAs=ESlateBrushDrawType::Image;
        return true;
    }
    void Ver(Pintor& p,double x,double y,double w,double h) {
        FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(x,y,w,h),&Pincel,ESlateDrawEffect::None,FLinearColor::White);
    }
};
struct FGen {
    FString Nombre;
    int32 N=0;
};
struct FSegmento {
    FString Id;
    FVector2D Ancla=FVector2D::ZeroVector;
    double Area=0.,Nuclear=0.;
    int32 Total=0;
    bool Parcial=false;
    TArray<FVector2D> Borde,Nucleo;
    TArray<FGen> Expresion;
    int32 Cuenta(const FString& nombre)const {
        for(const FGen& g:Expresion)if(g.Nombre==nombre)return g.N;
        return 0;
    }
};
static TArray<FVector2D> Pares(const Objeto& r,const TCHAR* nombre) {
    TArray<FVector2D> salida;
    const auto& a=r->GetArrayField(nombre);
    salida.Reserve(a.Num()/2);
    for(int32 i=1;i<a.Num();i+=2)salida.Emplace(a[i-1]->AsNumber(),a[i]->AsNumber());
    return salida;
}
static bool Contiene(const TArray<FVector2D>& pol,const FVector2D& q) {
    bool activo=false;
    for(int32 i=0,j=pol.Num()-1;i<pol.Num();j=i++){
        const auto& a=pol[i];const auto& b=pol[j];
        if((a.Y>q.Y)!=(b.Y>q.Y) && q.X < a.X + (q.Y-a.Y)*(b.X-a.X)/(b.Y-a.Y))activo=!activo;
    }
    return activo;
}
struct FPlano {
    double X=0.,Y=0.,Esc=1.;
    FVector2D AVisor(FVector2D v)const{return {X+v.X*Esc,Y+v.Y*Esc};}
    FVector2D AImagen(FVector2D v)const{return {(v.X-X)/Esc,(v.Y-Y)/Esc};}
};
static void LineaCerrada(Pintor& p,const TArray<FVector2D>& pol,const FPlano& vista,uint32 tono,double ancho,float alfa) {
    if(pol.Num()<3)return;
    TArray<FVector2D> trazo;trazo.Reserve(pol.Num()+1);
    for(const auto& v:pol)trazo.Add(vista.AVisor(v)*p.S);
    const FVector2D primero=trazo[0];
    trazo.Add(primero);
    FSlateDrawElement::MakeLines(p.L,++p.Z,p.G.ToPaintGeometry(),trazo,ESlateDrawEffect::None,
        Color(tono,alfa),true,float(ancho*p.S));
}
static void Diana(Pintor& p,double x,double y,double w,double h,uint32 color) {
    const double d=FMath::Min(13.,w*.22);
    for(double k:{-1.,1.}) for(double l:{-1.,1.}){
        const double a=x+k*w*.5,b=y+l*h*.5;
        p.Linea2(a,b,a-k*d,b,Tinta,4.6);p.Linea2(a,b,a,b-l*d,Tinta,4.6);
        p.Linea2(a,b,a-k*d,b,color,2.3);p.Linea2(a,b,a,b-l*d,color,2.3);
    }
}
static void Marca(Pintor& p,FVector2D v,const FString& nombre,uint32 tono) {
    p.Caja(v.X-11.,v.Y-12.,23.,24.,Fondo,.96f);
    p.Caja(v.X-11.,v.Y-12.,23.,2.,tono);
    p.Txt(v.X-10.,v.Y-10.,nombre,11.5,tono,true,21.,1);
}
static void Bloque(Pintor& p,double x,double y,double w,const FString& titulo,const FString& cifra,uint32 color) {
    p.Txt(x,y,titulo,11.5,Tenue,false,w);
    p.Txt(x,y+22.,cifra,18.,color,true,w);
}
static void Aviso(Pintor& p,double x,double y,double w,double h,const FString& f) {
    p.Caja(x,y,w,h,Hoja);
    p.Txt(x+30.,y+h*.47,f,15.,Oro,true,w-60.,1);
}
static void Modo(Pintor& p,double x,double y,bool histo) {
    p.Boton(x,y,134.,35.,TEXT("Mapa celular"),TEXT("ver.xen.mapa"),!histo,12.);
    p.Boton(x+140.,y,146.,35.,TEXT("Infarto en H&E"),TEXT("ver.xen.he"),histo,12.);
}
}

struct FAstraEstadoXenium {
    using P=FAstraPintor;
    using Segmento=AstraXeniumInterno::FSegmento;
    AstraXeniumInterno::FImagen Dapi,He;
    TArray<Segmento> Celdas;
    TMap<FString,TArray<FVector2D>> Puntos;
    int32 A=0,B=0,Tab=0,Pagina=0,Leccion=2;
    int32 Ancho=0,Alto=0,Completo=0;
    double Um=0.,Zoom=1.,Lupa=1.;
    bool Nucleos=true,Areas=true,ARN=false,Respuesta=false;
    bool Histologia=false,Intento=false,Disponible=false,IntentoHE=false,DisponibleHE=false;
    bool Marcas=true,Cicatriz=false;
    int32 Foco=0;
    FString Gen=TEXT("DES");
    // Posición de la última imagen guiada, solo para continuar al explorarla.
    struct FPosicionLeccion {
        bool Activo=false;
        FVector2D Principal=FVector2D::ZeroVector;
        FVector2D Derecha=FVector2D::ZeroVector;
    } PosicionLeccion;
    bool Cargar();
    void Preparar();
    void Cambiar(int32 indice);
    void Paso(int32 paso);
    void MoverZoom(double delta);
    void Dibujar(P& p,double x,double y,double w,double h);
    void Microscopio(P& p,double x,double y,double w,double h);
    void Datos(P& p,double x,double y,double w,double h);
    void Comparar(P& p,double x,double y,double w,double h);
    void Metodo(P& p,double x,double y,double w,double h);
    void HistologiaHE(P& p,double x,double y,double w,double h);
};

bool FAstraEstadoXenium::Cargar() {
    using namespace AstraXeniumInterno;
    Objeto raiz=AstraDatos::Leer(TEXT("origenes/corazon_xenium.json"));
    if(!raiz)return false;
    Ancho=int32(raiz->GetNumberField(TEXT("ancho")));Alto=int32(raiz->GetNumberField(TEXT("alto")));
    Um=raiz->GetNumberField(TEXT("um_px"));
    if(Ancho!=1024||Alto!=640||FMath::Abs(Um-.2125)>.000001)return false;
    for(const auto& fila:raiz->GetArrayField(TEXT("celdas"))){
        const auto o=fila->AsObject();
        if(!o)return false;
        Segmento v;
        v.Id=AstraDatos::Cadena(o,TEXT("id"));
        v.Ancla=FVector2D(o->GetNumberField(TEXT("x")),o->GetNumberField(TEXT("y")));
        v.Area=o->GetNumberField(TEXT("area"));v.Nuclear=o->GetNumberField(TEXT("area_nucleo"));
        v.Total=int32(o->GetNumberField(TEXT("transcritos")));
        v.Parcial=o->GetBoolField(TEXT("parcial"));
        v.Borde=Pares(o,TEXT("celula"));v.Nucleo=Pares(o,TEXT("nucleo"));
        if(v.Id.IsEmpty()||v.Borde.Num()<3||v.Nucleo.Num()<3||v.Area<=0.||v.Nuclear<=0.)return false;
        int32 n=0;
        for(const auto& dato:o->GetArrayField(TEXT("genes"))){
            const auto g=dato->AsObject();if(!g)return false;
            FGen valor{AstraDatos::Cadena(g,TEXT("gen")),int32(g->GetNumberField(TEXT("n")))};
            n+=valor.N;v.Expresion.Add(MoveTemp(valor));
        }
        if(n!=v.Total)return false;
        if(!v.Parcial)++Completo;
        if(v.Id==TEXT("hfohbkmp-1"))A=Celdas.Num();
        if(v.Id==TEXT("hfoggajd-1"))B=Celdas.Num();
        Celdas.Add(MoveTemp(v));
    }
    for(const auto& fila:raiz->GetArrayField(TEXT("senales"))){
        const auto o=fila->AsObject();
        if(!o)return false;
        Puntos.Add(AstraDatos::Cadena(o,TEXT("gen")),Pares(o,TEXT("xy")));
    }
    return Celdas.Num()==71&&A!=B&&Puntos.Contains(TEXT("DES"))&&
        Dapi.Cargar(TEXT("origenes/corazon_xenium.png"),Ancho,Alto);
}
void FAstraEstadoXenium::Preparar(){
    if(Histologia){
        if(!IntentoHE){IntentoHE=true;DisponibleHE=He.Cargar(TEXT("origenes/corazon_he.jpg"),1750,1603);}
    }else if(!Intento){Intento=true;Disponible=Cargar();}
}
void FAstraEstadoXenium::Cambiar(int32 indice){
    if(!Disponible||!Celdas.IsValidIndex(indice)||indice==A)return;
    PosicionLeccion.Activo=false;
    if(indice==B)B=A;
    A=indice;Pagina=0;Respuesta=false;
}
void FAstraEstadoXenium::Paso(int32 paso){
    Leccion=FMath::Clamp(paso,0,3);
    Nucleos=Leccion>=1;Areas=Leccion>=2;ARN=Leccion>=3;
}
void FAstraEstadoXenium::MoverZoom(double delta){
    if(Histologia)Lupa=FMath::Clamp(Lupa*FMath::Pow(1.28,delta),1.,PosicionLeccion.Activo?4.5:3.);
    else Zoom=FMath::Clamp(Zoom*FMath::Pow(1.28,delta),1.,6.);
}

void FAstraEstadoXenium::Microscopio(P& p,double x,double y,double w,double h){
    using namespace AstraXeniumInterno;
    // La misma transformación, incluida la escala de UI de p, gobierna
    // píxeles, polígonos, localizaciones de ARN, selección y regla.
    const double reserva=42.;
    const double ancho=FMath::Min(w,(h-reserva)*Ancho/Alto),alto=ancho*Alto/Ancho;
    const double iz=x+(w-ancho)*.5,sup=y+(h-reserva-alto)*.5;
    const double escala=ancho*Zoom/Ancho;
    const auto& a=Celdas[A];
    FVector2D centro=a.Ancla;
    if(Tab==1){
        const FVector2D dif=Celdas[A].Ancla-Celdas[B].Ancla;
        if(FMath::Abs(dif.X)*escala<ancho*.8&&FMath::Abs(dif.Y)*escala<alto*.8)
            centro=(a.Ancla+Celdas[B].Ancla)*.5;
    }
    if(PosicionLeccion.Activo)centro=PosicionLeccion.Principal;
    const double dx=FMath::Clamp(ancho*.5-centro.X*escala,-ancho*(Zoom-1.),0.);
    const double dy=FMath::Clamp(alto*.5-centro.Y*escala,-alto*(Zoom-1.),0.);
    const FPlano cam{iz+dx,sup+dy,escala};
    const FVector2D cursor=cam.AImagen(p.Cursor);
    const bool dentro=p.Cursor.X>=iz&&p.Cursor.Y>=sup&&p.Cursor.X<iz+ancho&&p.Cursor.Y<sup+alto;
    int32 sobre=INDEX_NONE;
    if(dentro){
        for(int32 i=0;i<Celdas.Num();i++){
            if(Contiene(Celdas[i].Nucleo,cursor)){sobre=i;break;}
            if(sobre==INDEX_NONE&&Contiene(Celdas[i].Borde,cursor))sobre=i;
        }
        if(sobre!=INDEX_NONE)p.Hit(iz,sup,ancho,alto,FString::Printf(TEXT("ver.xen.sel.%d"),sobre));
    }
    p.Caja(x,y,w,h-reserva,0x040C13);
    p.L.PushClip(FSlateClippingZone(p.Geo(iz,sup,ancho,alto)));
    Dapi.Ver(p,cam.X,cam.Y,ancho*Zoom,alto*Zoom);
    if(Areas||Nucleos){
        for(int32 i=0;i<Celdas.Num();++i){
            const auto& f=Celdas[i];
            if(Areas)LineaCerrada(p,f.Borde,cam,Menta,1.1,.7f);
            if(Nucleos){
                LineaCerrada(p,f.Nucleo,cam,0x152236,2.7,.8f);
                LineaCerrada(p,f.Nucleo,cam,Azul,1.35,.98f);
            }
        }
    }
    int32 visibles=0;
    if(ARN){
        const auto* lista=Puntos.Find(Gen);
        if(lista){
            // Dos capas compartidas. Los puntos son detecciones publicadas,
            // sin QV individual aquí. Nunca se usan para inferir la tabla Q20.
            const double r=FMath::Clamp(1.5*FMath::Sqrt(Zoom),1.5,3.5);
            const auto* blanco=FCoreStyle::Get().GetBrush(TEXT("WhiteBrush"));
            for(int32 capa=0;capa<2;capa++){
                const int32 z=++p.Z;
                const double t=capa==0?r+1.:r;
                const FLinearColor tinta=capa==0?Color(0x36160A,.77f):Color(0xFFB55B,.97f);
                for(const auto& punto:*lista){
                    const FVector2D v=cam.AVisor(punto);
                    if(v.X<iz||v.Y<sup||v.X>=iz+ancho||v.Y>=sup+alto)continue;
                    if(capa==1)++visibles;
                    FSlateDrawElement::MakeBox(p.L,z,p.Geo(v.X-t,v.Y-t,t*2.,t*2.),blanco,ESlateDrawEffect::None,tinta);
                }
            }
        }
    }
    const bool marcas=Areas||Nucleos||ARN;
    if(marcas){
        auto resaltar=[&](int32 indice,uint32 tinta,const FString& letra){
            const auto& f=Celdas[indice];
            if(Areas||Nucleos){
                const auto& perimetro=Areas?f.Borde:f.Nucleo;
                LineaCerrada(p,perimetro,cam,Tinta,5.3,.94f);
                LineaCerrada(p,perimetro,cam,tinta,2.9,1.f);
            }
            if(!letra.IsEmpty()){
                FVector2D ancla=cam.AVisor(f.Ancla);
                if(ancla.X<iz||ancla.X>iz+ancho||ancla.Y<sup||ancla.Y>sup+alto)return;
                // Mantener visible el núcleo bajo el marcador.
                ancla.X=FMath::Clamp(ancla.X-20.,iz+14.,iz+ancho-14.);
                ancla.Y=FMath::Clamp(ancla.Y-18.,sup+14.,sup+alto-14.);
                Marca(p,ancla,letra,tinta);
            }
        };
        if(sobre!=INDEX_NONE&&sobre!=A&&(Tab!=1||sobre!=B))resaltar(sobre,Texto,FString());
        if(Tab==1)resaltar(B,Lila,TEXT("B"));
        resaltar(A,Oro,TEXT("A"));
    }
    p.L.PopClip();
    const double fy=y+h-reserva+7.;
    const double micras=Zoom<1.9?20.:(Zoom<3.8?10.:5.);
    const double regla=micras*escala/Um;
    p.Caja(x+6.,fy+12.,regla,2.,Texto);
    for(double extremo:{0.,regla})p.Caja(x+6.+extremo,fy+7.,2.,12.,Texto);
    p.Txt(x+regla+16.,fy+1.,Valor(micras,0)+TEXT(" µm"),12.,Texto,true,59.);
    const double inicio=x+regla+80.,fin=x+w-229.;
    FString rotulo;
    if(ARN)rotulo=FString::Printf(TEXT("%s   ·   %d puntos en vista   ·   sin filtro de calidad individual"),*Gen,visibles);
    else if(sobre!=INDEX_NONE)rotulo=TEXT("Elegir   ")+Celdas[sobre].Id+(Celdas[sobre].Parcial?TEXT("   ·   borde del recorte"):TEXT(""));
    else rotulo=marcas?TEXT("Clic para elegir un segmento   ·   rueda para acercar"):TEXT("DAPI sin marcas   ·   elegí un punto o activá una capa");
    p.Txt(inicio,fy+2.,rotulo,11.5,ARN?Oro:Tenue,false,fin-inicio,1);
    p.Boton(fin+7.,fy-1.,35.,29.,TEXT("−"),TEXT("ver.xen.menos"),false,14.);
    p.Txt(fin+47.,fy+2.,Valor(Zoom)+TEXT("×"),12.,Texto,true,54.,1);
    p.Boton(fin+105.,fy-1.,35.,29.,TEXT("+"),TEXT("ver.xen.mas"),false,14.);
    p.Boton(fin+147.,fy-1.,82.,29.,TEXT("Encuadrar"),TEXT("ver.xen.todo"),false,10.8);
}

void FAstraEstadoXenium::Datos(P& p,double x,double y,double w,double h){
    using namespace AstraXeniumInterno;
    const Segmento& a=Celdas[A];
    p.Txt(x,y,TEXT("A   ")+a.Id,17.,Oro,true,w-150.);
    p.Boton(x+w-138.,y,37.,31.,TEXT("<"),TEXT("ver.xen.ant"),false,13.);
    p.Txt(x+w-97.,y+4.,FString::Printf(TEXT("%d / %d"),A+1,Celdas.Num()),11.,Tenue,true,57.,1);
    p.Boton(x+w-36.,y,36.,31.,TEXT(">"),TEXT("ver.xen.sig"),false,13.);
    p.Txt(x,y+34.,a.Parcial?TEXT("En el borde. Las cifras son del segmento entero."):TEXT("Dentro del recorte. Áreas de la máscara 2D."),11.6,a.Parcial?Oro:Tenue,false,w);
    p.Caja(x,y+67.,w,1.,Regla);
    Bloque(p,x,y+79.,w*.33-5.,TEXT("Núcleo · µm²"),Valor(a.Nuclear,2),Azul);
    Bloque(p,x+w*.34,y+79.,w*.34-4.,TEXT("Territorio · µm²"),Valor(a.Area,2),Menta);
    Bloque(p,x+w*.7,y+79.,w*.3,TEXT("ARN · Q ≥ 20"),FString::FromInt(a.Total),Texto);
    p.Caja(x,y+143.,w,1.,Regla);
    const int32 paginas=FMath::Max(1,(a.Expresion.Num()+Filas-1)/Filas);
    p.Txt(x,y+156.,FString::Printf(TEXT("Genes con señal   ·   %d"),a.Expresion.Num()),12.4,Texto,true,w-124.);
    p.Boton(x+w-116.,y+153.,31.,28.,TEXT("<"),TEXT("ver.xen.gant"),false,11.6);
    p.Txt(x+w-84.,y+156.,FString::Printf(TEXT("%d / %d"),Pagina+1,paginas),11.,Tenue,false,52.,1);
    p.Boton(x+w-31.,y+153.,31.,28.,TEXT(">"),TEXT("ver.xen.gsig"),false,11.6);
    p.Txt(x,y+190.,TEXT("Elegí un gen para localizar sus detecciones"),11.4,Tenue,false,w);
    int32 maximo=a.Expresion.IsEmpty()?1:FMath::Max(1,a.Expresion[0].N);
    for(int32 fila=0;fila<Filas;fila++){
        const int32 j=Pagina*Filas+fila;
        if(!a.Expresion.IsValidIndex(j))break;
        const auto& g=a.Expresion[j];
        const double t=y+220.+fila*34.;
        const bool elegido=g.Nombre==Gen;
        const bool cerca=p.Cursor.X>=x&&p.Cursor.Y>=t&&p.Cursor.X<x+w&&p.Cursor.Y<t+30.;
        p.Caja(x,t,w,30.,cerca?0x234052:(elegido?0x273847:Alta));
        p.Txt(x+9.,t+4.,g.Nombre,11.8,elegido?Oro:Texto,true,w*.36-11.);
        p.Caja(x+w*.38,t+13.,w*.42,4.,Regla);
        p.Caja(x+w*.38,t+13.,w*.42*g.N/maximo,4.,elegido?Oro:Menta);
        p.Txt(x+w*.81,t+3.,FString::FromInt(g.N),12.,Texto,true,w*.19-10.,2);
        p.Hit(x,t,w,30.,FString::Printf(TEXT("ver.xen.gen.%d"),j));
    }
    const double ty=y+368.;
    p.Txt(x,ty,Gen+TEXT(" en A   ·   ")+FString::FromInt(a.Cuenta(Gen))+TEXT(" asignados"),12.5,Oro,true,w);
    const FString texto=ARN?TEXT("Los puntos incluyen señales de baja calidad. La tabla conserva solo ARN asignado con Q ≥ 20. Contar puntos a ojo da otra cifra.")
        :Gen==TEXT("DES")?TEXT("DES codifica desmina, una proteína que conecta las miofibrillas. Aquí se midió su ARN. La cifra no mide fuerza ni cantidad de proteína.")
        :TEXT("La tabla recoge ARN asignado a este territorio. Un cero significa que no hubo señal aceptada. El panel mide 377 genes.");
    p.Parrafo(x,ty+26.,w,texto,11.8,Tenue,4);
    if(h>505.)p.Txt(x,y+h-26.,TEXT("377 genes del panel   ·   sin sondas de control"),11.3,Tenue,false,w);
}

void FAstraEstadoXenium::Comparar(P& p,double x,double y,double w,double h){
    using namespace AstraXeniumInterno;
    const auto& a=Celdas[A];const auto& b=Celdas[B];
    p.Txt(x,y,TEXT("Dos territorios"),16.,Texto,true,w-138.);
    p.Boton(x+w-129.,y,129.,31.,TEXT("Intercambiar A y B"),TEXT("ver.xen.swap"),false,10.8);
    p.Txt(x,y+39.,TEXT("B queda fijo. Elegí otro contorno para cambiar A."),11.5,Tenue,false,w);
    const double iz=x+w*.42;
    auto fila=[&](double dy,const FString& k,const FString& u,const FString& v,bool fuerte=false){
        const double t=y+dy;
        p.Txt(x,t,k,11.5,Tenue,fuerte,w*.405);
        p.Txt(iz,t,u,11.8,Oro,fuerte,w*.275,2);
        p.Txt(iz+w*.29,t,v,11.8,Lila,fuerte,w*.29,2);
        p.Caja(x,t+28.,w,1.,Regla);
    };
    fila(78.,TEXT("Segmento"),TEXT("A  ")+a.Id,TEXT("B  ")+b.Id,true);
    fila(115.,TEXT("Núcleo · µm²"),Valor(a.Nuclear,2),Valor(b.Nuclear,2));
    fila(152.,TEXT("Territorio · µm²"),Valor(a.Area,2),Valor(b.Area,2));
    fila(189.,TEXT("ARN · Q ≥ 20"),FString::FromInt(a.Total),FString::FromInt(b.Total));
    fila(226.,TEXT("ARN de ")+Gen,FString::FromInt(a.Cuenta(Gen)),FString::FromInt(b.Cuenta(Gen)));
    p.Txt(x,y+269.,a.Parcial||b.Parcial?TEXT("Hay un recorte parcial. Se informa el total original."):TEXT("Datos por máscara completa, incluidas sus dos áreas."),11.,a.Parcial||b.Parcial?Oro:Tenue,false,w);
    p.Txt(x,y+310.,TEXT("¿Más ARN implica más ARN por área?"),13.3,Texto,true,w);
    p.Boton(x,y+344.,w,32.,Respuesta?TEXT("Ocultar el cálculo"):TEXT("Comparar por 100 µm²"),TEXT("ver.xen.calculo"),Respuesta,11.8);
    if(Respuesta){
        const double va=a.Total*100./a.Area,vb=b.Total*100./b.Area;
        p.Txt(x,y+392.,TEXT("A    ")+Valor(va,2)+TEXT("       B    ")+Valor(vb,2),14.5,Texto,true,w);
        p.Parrafo(x,y+424.,w,TEXT("Dividí el total de ARN por el área del territorio y multiplicá por 100. Es una densidad de detecciones en el corte, no una concentración celular."),11.6,Tenue,4);
    }else{
        p.Parrafo(x,y+393.,w,TEXT("Antes de calcular, fijate si los dos segmentos ocupan la misma superficie. Un área mayor puede incluir más señales."),11.7,Tenue,4);
    }
    if(h>515.)p.Txt(x,y+h-22.,TEXT("Elegí B para invertir los papeles."),11.,Tenue,false,w);
}

void FAstraEstadoXenium::Metodo(P& p,double x,double y,double w,double h){
    using namespace AstraXeniumInterno;
    p.Txt(x,y,TEXT("¿Cómo se trazó el límite?"),15.5,Texto,true,w);
    p.Txt(x,y+32.,TEXT("Seguí las capas sobre el mismo campo de tejido."),11.4,Tenue,false,w);
    const TCHAR* acciones[]={TEXT("1   ADN"),TEXT("2   Núcleo"),TEXT("3   Región"),TEXT("4   ARN")};
    const TCHAR* titulos[]={TEXT("Fluorescencia nuclear"),TEXT("Del brillo a la máscara"),
        TEXT("La célula se estima"),TEXT("Cómo se cuenta el ARN")};
    const TCHAR* cambios[]={
        TEXT("El DAPI se une al ADN. Los focos claros señalan sobre todo núcleos. Su brillo por sí solo no identifica el tipo celular ni dibuja la membrana."),
        TEXT("Xenium usa imágenes de distintas profundidades y una red neuronal para localizar núcleos. El contorno azul resume cada máscara en dos dimensiones."),
        TEXT("En XOA 1.9, la expansión por defecto llegaba hasta 15 µm desde el núcleo o hasta otro territorio. El trazo verde aproxima la máscara. Una fibra muscular puede continuar más allá."),
        TEXT("El instrumento localiza ARN de genes del panel. Se asigna cada detección por su posición en la máscara. La tabla solo suma señales asignadas con calidad Q ≥ 20. Los puntos visibles carecen de ese filtro.")
    };
    const double ancho=(w-15.)*.25;
    for(int32 i=0;i<4;i++)p.Boton(x+(ancho+5.)*i,y+66.,ancho,31.,acciones[i],
        FString::Printf(TEXT("ver.xen.paso.%d"),i),Leccion==i,11.);
    p.Txt(x,y+119.,titulos[Leccion],13.5,Menta,true,w);
    p.Parrafo(x,y+150.,w,cambios[Leccion],11.8,Texto,6);
    p.Caja(x,y+282.,w,1.,Regla);
    p.Txt(x,y+302.,TEXT("Qué representa esta muestra"),13.2,Texto,true,w);
    p.Parrafo(x,y+334.,w,TEXT("Corte independiente de corazón humano adulto sin enfermedad declarada. La fuente no identifica una cavidad. Las áreas proceden de las máscaras originales."),11.8,Tenue,5);
    p.Txt(x,y+446.,TEXT("10x Genomics   ·   Xenium Onboard Analysis 1.9"),11.5,Texto,true,w);
    p.Txt(x,y+471.,TEXT("0,2125 µm por píxel   ·   26.366 segmentos en el corte"),11.1,Tenue,false,w);
    if(h>519.)p.Txt(x,y+h-23.,TEXT("La sección de infarto usa otras muestras."),11.,Oro,false,w);
}

void FAstraEstadoXenium::Dibujar(P& p,double x,double y,double w,double h){
    using namespace AstraXeniumInterno;
    Preparar();
    p.Caja(x,y,w,h,Fondo);
    Modo(p,x+4.,y+6.,Histologia);
    if(Histologia){
        if(!DisponibleHE){Aviso(p,x,y+50.,w,h-50.,TEXT("No se pudo cargar la figura 2 de Barman y colaboradores."));return;}
        HistologiaHE(p,x,y,w,h);
        return;
    }
    if(!Disponible){Aviso(p,x,y+50.,w,h-50.,TEXT("No se pudo validar el campo Xenium del corazón."));return;}
    const double lateral=FMath::Clamp(w*.302,418.,476.);
    const double campo=w-lateral-14.;
    const double fx=x+campo+14.,fy=y+50.,fh=h-82.;
    const double barra=x+campo-506.;
    p.Txt(x+306.,y+12.,TEXT("CORAZÓN   /   DAPI"),11.5,Texto,true,barra-(x+318.));
    p.Boton(barra,y+6.,101.,35.,TEXT("Sin marcas"),TEXT("ver.xen.original"),!Nucleos&&!Areas&&!ARN,11.6);
    p.Boton(barra+107.,y+6.,107.,35.,TEXT("Núcleos"),TEXT("ver.xen.nucleos"),Nucleos,11.6);
    p.Boton(barra+220.,y+6.,113.,35.,TEXT("Territorios"),TEXT("ver.xen.areas"),Areas,11.6);
    p.Boton(barra+339.,y+6.,167.,35.,TEXT("ARN · ")+Gen,TEXT("ver.xen.arn"),ARN,11.6);
    if(Nucleos)p.Caja(barra+107.,y+41.,107.,3.,Azul);
    if(Areas)p.Caja(barra+220.,y+41.,113.,3.,Menta);
    if(ARN)p.Caja(barra+339.,y+41.,167.,3.,Oro);
    p.Txt(fx+12.,y+5.,TEXT("Corazón humano adulto"),13.1,Texto,true,lateral-24.);
    p.Txt(fx+12.,y+26.,TEXT("Sin enfermedad declarada   ·   región sin especificar"),10.8,Tenue,false,lateral-24.);
    Microscopio(p,x,fy,campo,fh);
    p.Caja(fx,fy,lateral,fh,Hoja);
    const double tx=fx+16.,ty=fy+58.,tw=lateral-32.,th=fh-65.;
    const double col=(tw-12.)/3.;
    p.Boton(tx,fy+10.,col,32.,TEXT("Lectura"),TEXT("ver.xen.leer"),Tab==0,11.8);
    p.Boton(tx+col+6.,fy+10.,col,32.,TEXT("Comparar"),TEXT("ver.xen.comparar"),Tab==1,11.8);
    p.Boton(tx+2.*col+12.,fy+10.,col,32.,TEXT("Método"),TEXT("ver.xen.metodo"),Tab==2,11.8);
    if(Tab==0)Datos(p,tx,ty,tw,th);
    else if(Tab==1)Comparar(p,tx,ty,tw,th);
    else Metodo(p,tx,ty,tw,th);
    p.Caja(x,y+h-30.,w,1.,Regla);
    p.Txt(x+5.,y+h-24.,TEXT("10x Genomics   ·   Human Heart Data with Xenium Human Multi-Tissue and Cancer Panel   ·   2024   ·   muDM Data   ·   CC BY 4.0"),10.4,Tenue,false,campo-2.);
    p.Txt(fx+4.,y+h-24.,FString::Printf(TEXT("Recorte de Astra   ·   %d segmentos completos y %d parciales"),
        Completo,Celdas.Num()-Completo),10.7,Tenue,false,lateral-8.,2);
}

void FAstraEstadoXenium::HistologiaHE(P& p,double x,double y,double w,double h){
    using namespace AstraXeniumInterno;
    p.Txt(x+310.,y+10.,TEXT("Hematoxilina y eosina   ·   H&E"),12.4,Texto,true,w-1075.);
    const double op=x+w-741.;
    p.Boton(op,y+6.,170.,35.,TEXT("Agudo / subagudo"),TEXT("ver.xen.agudo"),!Cicatriz,11.8);
    p.Boton(op+176.,y+6.,126.,35.,TEXT("Reinfarto"),TEXT("ver.xen.reinfarto"),Cicatriz,11.8);
    p.Boton(op+308.,y+6.,135.,35.,TEXT("Ver marcas"),TEXT("ver.xen.marcas"),Marcas,11.8);
    p.Boton(op+460.,y+6.,39.,35.,TEXT("−"),TEXT("ver.xen.menos"),false,14.);
    p.Txt(op+503.,y+12.,TEXT("Lupa  ")+Valor(Lupa)+TEXT("×"),11.6,Texto,true,90.,1);
    p.Boton(op+597.,y+6.,39.,35.,TEXT("+"),TEXT("ver.xen.mas"),false,14.);
    p.Boton(op+643.,y+6.,94.,35.,TEXT("Encuadrar"),TEXT("ver.xen.todo"),false,11.2);
    const double cw=(w-14.)*.5,cy=y+53.,ch=h-284.;
    const double lectura=cy+ch+45.;
    auto ventana=[&](bool lesion){
        const double cx=x+(lesion?cw+14.:0.);
        const uint32 tono=lesion?Oro:Menta;
        const double fw=860.,fh=481.;
        // Coordenadas de la figura original del PDF, sin modificar el JPEG.
        // El visor recorta cada campo con una máscara de Slate.
        const double u0=lesion&&Cicatriz?883.:4.,v0=lesion?615.:1118.;
        const FVector2D objetivos[]={
           lesion?(Cicatriz?FVector2D(1506.,885.):FVector2D(485.,771.)):FVector2D(511.,1367.),
           lesion?(Cicatriz?FVector2D(1249.,881.):FVector2D(192.,838.)):FVector2D(240.,1474.)
        };
        const FString titulo=lesion?(Cicatriz?TEXT("2d    Reinfarto sobre lesión previa"):TEXT("2c    Infarto agudo o subagudo")):TEXT("2e    Control sin evidencia de infarto");
        p.Caja(cx,cy,cw,ch+34.,Hoja);
        p.Txt(cx+12.,cy+4.,titulo,13.5,tono,true,cw-174.);
        p.Txt(cx+cw-152.,cy+6.,TEXT("H&E   ·   100× original"),11.2,Tenue,false,140.,2);
        const double dw=FMath::Min(cw,ch*fw/fh),dh=dw*fh/fw;
        const double ax=cx+(cw-dw)*.5,ay=cy+34.+(ch-dh)*.5;
        const double escala=dw/fw*Lupa;
        const FVector2D centroObjetivo=PosicionLeccion.Activo?
            (lesion?PosicionLeccion.Derecha:PosicionLeccion.Principal):objetivos[Foco];
        const double u=FMath::Clamp(centroObjetivo.X,u0+.5*fw/Lupa,u0+fw-.5*fw/Lupa);
        const double v=FMath::Clamp(centroObjetivo.Y,v0+.5*fh/Lupa,v0+fh-.5*fh/Lupa);
        const FPlano cam{ax+dw*.5-u*escala,ay+dh*.5-v*escala,escala};
        p.L.PushClip(FSlateClippingZone(p.Geo(ax,ay,dw,dh)));
        He.Ver(p,cam.X,cam.Y,1750.*escala,1603.*escala);
        if(Marcas)for(int32 j=0;j<2;++j){
            const FVector2D m=cam.AVisor(objetivos[j]);
            if(m.X<ax+18.||m.X>ax+dw-18.||m.Y<ay+18.||m.Y>ay+dh-18.)continue;
            const double ancho=FMath::Clamp(escala*(j==1?132.:90.),48.,130.);
            const double alto=ancho*.65;
            Diana(p,m.X,m.Y,ancho,alto,j==Foco?tono:Texto);
            const double mx=FMath::Clamp(m.X-ancho*.5-15.,ax+12.,ax+dw-12.);
            Marca(p,{mx,m.Y},FString::FromInt(j+1),j==Foco?tono:Texto);
            const double iz=FMath::Max(ax,mx-13.),sup=FMath::Max(ay,m.Y-alto*.5-3.);
            p.Hit(iz,sup,FMath::Min(ax+dw,m.X+ancho*.5+3.)-iz,FMath::Min(ay+dh,m.Y+alto*.5+3.)-sup,
                FString::Printf(TEXT("ver.xen.hef.%d"),j));
        }
        p.L.PopClip();
        FString frase;
        if(!lesion)frase=Foco==0?TEXT("Los óvalos violetas se distinguen dentro de fibras rosadas. La hematoxilina resalta núcleos y la eosina da color al citoplasma.")
           :TEXT("Seguí una banda muscular rosada. En este campo se reconocen fibras relativamente ordenadas y núcleos conservados.");
        else if(!Cicatriz)frase=Foco==0?TEXT("Entre las fibras hay muchos núcleos pequeños. El estudio describe infiltrado de neutrófilos y pérdida de núcleos de las fibras.")
           :TEXT("El estudio describe fibras onduladas, más afines a la eosina y con pérdida de estrías. Buscá ese patrón en el conjunto del campo.");
        else frase=Foco==0?TEXT("Junto a fibras dañadas se agrupan numerosas células inflamatorias. Los autores describen lesión reciente sobre daño más antiguo.")
           :TEXT("La flecha negra de la publicación señala fibrosis. Esta cicatriz y la lesión aguda coexisten en el campo de reinfarto.");
        p.Parrafo(cx+12.,lectura,cw-24.,frase,12.,Texto,3);
    };
    ventana(false);ventana(true);
    const double by=y+h-113.;
    p.Boton(x+2.,by,228.,32.,TEXT("1   Núcleos e infiltrado"),TEXT("ver.xen.hef.0"),Foco==0,11.7);
    p.Boton(x+238.,by,232.,32.,Cicatriz?TEXT("2   Fibras y cicatriz"):TEXT("2   Forma de las fibras"),TEXT("ver.xen.hef.1"),Foco==1,11.7);
    p.Txt(x+491.,by+5.,TEXT("Tocá una marca para ampliar ambos ejemplos. Las marcas son guías visuales y las muestras son independientes."),11.5,Tenue,false,w-500.);
    p.Txt(x+4.,by+44.,TEXT("El corte muestra lesión miocárdica. Por sí solo no demuestra trombosis coronaria, la causa del infarto ni un efecto de la aspirina."),12.,Oro,true,w-8.);
    p.Caja(x,y+h-31.,w,1.,Regla);
    p.Txt(x+4.,y+h-25.,TEXT("Barman y cols.   ·   European Radiology Experimental 10, 130 (2026)   ·   Fig. 2   ·   DOI 10.1186/s41747-026-00800-4   ·   CC BY 4.0   ·   Encuadres y marcas de Anatomy Astra"),10.7,Tenue,false,w-8.);
}

#include "AstraTejidoGuiado.inl"

FAstraEstadoXenium& FAstraXenium::Abrir(){
    if(!Estado)Estado=MakeShared<FAstraEstadoXenium>();
    return *Estado;
}
void FAstraXenium::Pintar(FAstraPintor& p,double x,double y,double ancho,double alto){
    auto& e=Abrir();
    if(!AstraTejidoGuiado::Ver(*this,e,p,x,y,ancho,alto))e.Dibujar(p,x,y,ancho,alto);
}
FString FAstraXenium::Seleccion()const{
    if(!Estado)return FString();
    if(Estado->Histologia)return Estado->Cicatriz?TEXT("H&E · reinfarto"):TEXT("H&E · infarto agudo o subagudo");
    if(!Estado->Disponible||!Estado->Celdas.IsValidIndex(Estado->A))return FString();
    return Estado->Celdas[Estado->A].Id;
}
void FAstraXenium::Muestra(const FString& tipo){
    if(Estado)Estado->PosicionLeccion.Activo=false;
    if(tipo==TEXT("corazon"))Abrir().Histologia=false;
    else if(tipo==TEXT("histologia"))Abrir().Histologia=true;
}
bool FAstraXenium::Rueda(double delta){
    if(!FMath::IsFinite(delta))return false;
    Abrir().MoverZoom(FMath::Clamp(delta,-5.,5.));
    return true;
}
bool FAstraXenium::Orden(const FString& codigo,double /*fraccion*/){
    if(!codigo.StartsWith(TEXT("ver.xen.")))return false;
    auto& d=Abrir();
    const FString k=codigo.Mid(8);
    if(d.PosicionLeccion.Activo&&(k==TEXT("mapa")||k==TEXT("he")||k==TEXT("agudo")||
         k==TEXT("reinfarto")||k==TEXT("todo")||k==TEXT("comparar")||k.StartsWith(TEXT("hef.")))){
        d.PosicionLeccion.Activo=false;
        if(d.Histologia)d.Lupa=FMath::Min(d.Lupa,3.);
    }
    if(k==TEXT("mapa")){d.Histologia=false;return true;}
    if(k==TEXT("he")){d.Histologia=true;return true;}
    if(k==TEXT("mas"))return Rueda(1.);
    if(k==TEXT("menos"))return Rueda(-1.);
    if(k==TEXT("todo")){if(d.Histologia)d.Lupa=1.;else d.Zoom=1.;return true;}
    if(k==TEXT("agudo")||k==TEXT("reinfarto")){
        d.Histologia=true;d.Cicatriz=k==TEXT("reinfarto");return true;
    }
    if(k==TEXT("marcas")){d.Marcas=!d.Marcas;return true;}
    if(k==TEXT("hef.0")||k==TEXT("hef.1")){
        d.Foco=k==TEXT("hef.1")?1:0;d.Marcas=true;
        d.Lupa=FMath::Max(d.Lupa,1.85);return true;
    }
    if(d.Histologia)return false;
    d.Preparar();
    if(!d.Disponible)return false;
    if(k==TEXT("leer"))d.Tab=0;
    else if(k==TEXT("comparar")){d.Tab=1;d.Areas=true;d.Respuesta=false;d.Zoom=1.;}
    else if(k==TEXT("metodo")){d.Tab=2;d.Paso(0);}
    else if(k==TEXT("calculo"))d.Respuesta=!d.Respuesta;
    else if(k==TEXT("swap"))d.Cambiar(d.B);
    else if(k==TEXT("original"))d.Paso(0);
    else if(k==TEXT("nucleos"))d.Nucleos=!d.Nucleos;
    else if(k==TEXT("areas"))d.Areas=!d.Areas;
    else if(k==TEXT("arn"))d.ARN=!d.ARN;
    else if(k.StartsWith(TEXT("paso."))){d.Tab=2;d.Paso(FCString::Atoi(*k.Mid(5)));}
    else if(k.StartsWith(TEXT("sel."))){
        const int32 indice=FCString::Atoi(*k.Mid(4));
        if(!d.Celdas.IsValidIndex(indice))return false;
        d.Cambiar(indice);
        if(d.Tab==2)d.Tab=0;
        if(!d.Areas&&!d.Nucleos)d.Areas=true;
    }
    else if(k==TEXT("ant")||k==TEXT("sig")){
        const int32 n=d.Celdas.Num();
        d.Cambiar((d.A+n+(k==TEXT("sig")?1:-1))%n);
        if(!d.Areas&&!d.Nucleos)d.Areas=true;
    }
    else if(k==TEXT("gant")||k==TEXT("gsig")){
        const int32 filas=AstraXeniumInterno::Filas;
        const int32 n=FMath::Max(1,(d.Celdas[d.A].Expresion.Num()+filas-1)/filas);
        d.Pagina=(d.Pagina+n+(k==TEXT("gsig")?1:-1))%n;
    }
    else if(k.StartsWith(TEXT("gen."))){
        const int32 indice=FCString::Atoi(*k.Mid(4));
        const auto& lista=d.Celdas[d.A].Expresion;
        if(!lista.IsValidIndex(indice))return false;
        d.Gen=lista[indice].Nombre;d.ARN=true;
    }
    else return false;
    return true;
}

// Conservar las selecciones y la escala sin duplicar señales, mallas ni mapas.
TFunction<void(FAstraXenium&)> FAstraXenium::MemoriaDeLectura()const{
    if(!Estado)return {};
    const auto& previo=*Estado;
    return [
        valorA=previo.A,
        valorB=previo.B,
        valorTab=previo.Tab,
        valorPagina=previo.Pagina,
        valorLeccion=previo.Leccion,
        valorZoom=previo.Zoom,
        valorLupa=previo.Lupa,
        valorNucleos=previo.Nucleos,
        valorAreas=previo.Areas,
        valorARN=previo.ARN,
        valorRespuesta=previo.Respuesta,
        valorHistologia=previo.Histologia,
        valorMarcas=previo.Marcas,
        valorCicatriz=previo.Cicatriz,
        valorFoco=previo.Foco,
        valorRecorte=previo.PosicionLeccion,
        valorGen=previo.Gen
    ](FAstraXenium& destino){
        auto& receptor=destino.Abrir();
        receptor.A=valorA;
        receptor.B=valorB;
        receptor.Tab=valorTab;
        receptor.Pagina=valorPagina;
        receptor.Leccion=valorLeccion;
        receptor.Zoom=valorZoom;
        receptor.Lupa=valorLupa;
        receptor.Nucleos=valorNucleos;
        receptor.Areas=valorAreas;
        receptor.ARN=valorARN;
        receptor.Respuesta=valorRespuesta;
        receptor.Histologia=valorHistologia;
        receptor.Marcas=valorMarcas;
        receptor.Cicatriz=valorCicatriz;
        receptor.Foco=valorFoco;
        receptor.PosicionLeccion=valorRecorte;
        receptor.Gen=valorGen;
    };
}
