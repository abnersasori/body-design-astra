#include "AstraLibroFocal.h"
#include "AstraDorso.h"
#include "AstraEstudioCorazon.h"
#include "AstraPaseos.h"
#include "AstraRelato.h"
#include "AstraRinonFocal.h"
#include "AstraOjoFocal.h"
#include "AstraPantalla.h"
#include "AstraReferencias3D.h"

using FL=FAstraLibroFocal;
using PP=FAstraPintor;
namespace PanelFocal {
using J=AstraDatos::FObjeto;
static FString Leer(J j,const FString& campo,const FString& def=FString()){
    FString v;if(!j||!j->TryGetStringField(campo,v)||v.IsEmpty())return def;
    return v;
}
static J Parte(J j,const FString& campo){
    if(j&&j->HasTypedField<EJson::Object>(campo))return j->GetObjectField(campo);
    return J();
}
static FString Clave(const FL& f){
    const double n=f.Nivel;
    if(f.Ojo&&f.Quiasma)return TEXT("-1");
    if(f.Rinon){
        if(n<.68)return TEXT("0");
        if(n<1.015)return TEXT("1");
        if(n<1.225)return TEXT("vecinos");
        if(n<1.49)return TEXT("fascia");
        if(n<1.921)return TEXT("hilio");
        if(n<2.3)return TEXT("2");
        if(n<2.87)return TEXT("corte");
        if(n<3.57)return TEXT("3");
        if(n<4.63)return TEXT("4");
        if(n<5.65)return TEXT("5");
        if(n<6.59)return TEXT("6");
        if(n<7.37)return TEXT("7");
        if(n<7.78)return TEXT("malla");
        return TEXT("8");
    }
    return FString::FromInt(FMath::Clamp(FMath::RoundToInt32(n),0,int(f.Max)));
}
static FString Paso(double n){return FString::Printf(TEXT("ver.libro.paso.%.3f"),n);}
static bool Sobre(PP& p,double x,double y,double w,double h){
    return p.Cursor.X>=x&&p.Cursor.X<=x+w&&p.Cursor.Y>=y&&p.Cursor.Y<=y+h;
}
static void Pildora(PP& p,double x,double y,double w,const FString& nombre,const FString& destino,bool sel=false,uint32 c=PP::Gris){
    const bool sobre=Sobre(p,x,y,w,36.);
    if(sel||sobre)p.Caja(x,y,w,36,sel?0x184448:0x233749,.94f);
    p.Txt(x+5.,y+8.,nombre,11.7,sel?PP::Menta:sobre?PP::Blanco:c,sel,w-10.,1);
    if(sel)p.Caja(x+3.,y+35.,w-6.,1.6,PP::Menta);
    p.Hit(x,y,w,37.,destino);
}
static void Punto(PP& p,FVector2D c,double radio,uint32 color,double ancho=1.,float a=.99f){
    FVector2D u(c.X+radio,c.Y);
    for(int i=1;i<=24;i++){
        const double t=i*(2.*UE_DOUBLE_PI/24.);
        FVector2D v=c+FVector2D(FMath::Cos(t),FMath::Sin(t))*radio;
        p.Linea2(u.X,u.Y,v.X,v.Y,color,ancho,a);u=v;
    }
}
static void Etiqueta(PP& p,double x,double y,const FString& nombre,double size,uint32 color){
    const double w=20.+p.Mide(nombre,size,true);
    p.Caja(x,y,w,size*1.8+8,0x081622,.88f);
    p.Txt(x+10.,y+4.,nombre,size,color,true);
}
static double IzqPanel(PP& p,bool abierto){return abierto&&!p.A.Grabador?p.W-FMath::Clamp(p.W*.24,366.,440.):p.W;}
static double AnchoEscala(double campo){
    const double objetivo=.108*campo;
    double k=1.e-9;
    for(int i=0;i<16&&k*10.<objetivo;i++)k*=10.;
    if(5.*k<=objetivo)return 5.*k;
    if(2.*k<=objetivo)return 2.*k;
    return k;
}
static FString Longitud(double cm){
    double u=1.;FString suf=TEXT(" cm");
    if(cm<.0000999){u=1.e7;suf=TEXT(" nm");}
    else if(cm<.0999){u=1.e4;suf=TEXT(" µm");}
    else if(cm<.999){u=10.;suf=TEXT(" mm");}
    const double v=u*cm;
    if(v<.999)return FString::Printf(TEXT("%.1f"),v).Replace(TEXT("."),TEXT(","))+suf;
    return FString::FromInt(FMath::RoundToInt32(v))+suf;
}
}
FL::J FL::FichaNivel()const{
    using namespace PanelFocal;
    auto z=Parte(Citas,Zona);
    auto obj=Parte(Parte(z,TEXT("partes")),Objeto);
    if(!Objeto.IsEmpty()&&obj)return obj;
    auto q=Parte(z,Clave(*this));return q?q:Parte(z,TEXT("1"));
}
FString FL::Titulo()const{
    if(!Objeto.IsEmpty())return Objeto;
    if(Guia&&!Libre&&!MarcaActual.IsEmpty())return MarcaActual;
    const FString x=PanelFocal::Leer(FichaNivel(),TEXT("nombre"));
    if(!x.IsEmpty())return x;
    if(Rinon)return Nivel<1.02?TEXT("Riñones y vasos"):Izq?TEXT("Riñón izquierdo"):TEXT("Riñón derecho");
    if(Ojo)return TEXT("Ojo izquierdo");
    return PanelFocal::Leer(Contexto,TEXT("nombre"),Zona);
}
FString FL::Etapa()const{
    if(Quiasma)return TEXT("Vía visual");
    if(Nivel<.55)return TEXT("Cuerpo");
    if(Rinon){
        if(Nivel<1.49)return TEXT("Región lumbar");
        if(Nivel<2.3)return TEXT("Hilio renal");
        if(Nivel<2.87)return TEXT("Corte frontal");
        if(Nivel<3.57)return TEXT("Nefrona");
        if(Nivel<4.63)return TEXT("Corteza");
        if(Nivel<5.65)return TEXT("Corpúsculo renal");
        if(Nivel<6.59)return TEXT("Capilar");
        if(Nivel<7.37)return TEXT("Podocitos");
        if(Nivel<7.78)return TEXT("Hendidura de filtración");
        return TEXT("Anclaje de la nefrina");
    }
    if(Ojo){
        if(Nivel<1.5)return TEXT("Órbita");
        if(Nivel<2.5)return TEXT("Segmento anterior");
        if(Nivel<3.5)return TEXT("Globo ocular");
        if(Nivel<4.5)return TEXT("Corte");
        if(Nivel<5.5)return TEXT("Retina");
        return Nivel<6.5?TEXT("Fotorreceptores"):TEXT("Pigmento visual");
    }
    return Nivel<1.5?TEXT("Órgano y relaciones"):Nivel<2.52?TEXT("Región de estudio"):TEXT("Detalle");
}
FString FL::Datos()const{
    using namespace PanelFocal;
    FString fuente=Leer(FichaNivel(),TEXT("breve"));
    if(!fuente.IsEmpty())return fuente;
    if(Rinon){
        if(Nivel<1.27)return TEXT("Atlas 3D");
        if(Nivel<2.21)return TEXT("Atlas y envolturas recreadas");
        if(Nivel<7.34)return TEXT("Reconstrucción didáctica");
        if(Nivel<7.78)return TEXT("Modelo de la red humana");
        return TEXT("Rayos X   /   5ZYS   /   ratón");
    }
    if(Ojo&&Nivel>6.5)return TEXT("Rayos X   /   retina bovina");
    return Nivel<1.6?TEXT("Atlas 3D"):TEXT("Modelo de estudio");
}
FString FL::Estudio()const{
    using namespace PanelFocal;auto f=FichaNivel();
    if(Tipo==2&&f&&f->HasField(TEXT("fuente_clinica")))return Leer(f,TEXT("fuente_clinica"));
    return Leer(f,TEXT("url"),Leer(Contexto,TEXT("fuente")));
}
bool FL::Cabecera(P& p,D& d){
    if(!d.Libro||!d.Libro->Activo(d))return false;
    d.Libro->Dibujar(p,d);return true;
}

void FL::MostrarPuntos(P& p,D& d,bool film){
    using namespace PanelFocal;
    if(!Nombre)return;
    const double w=IzqPanel(p,Referir),h=p.H;
    const double tope=film?127.:169.,base=h-(film?146.:205.);
    const bool guiado=d.Relato&&!Libre&&!Motivo.IsEmpty();
    struct Ind{int i;double y;bool luz;};
    TArray<Ind> lados[2];int brillan=0;
    for(int i=0;i<Anclas.Num()&&i<Pantalla.Num();i++){
        const auto& a=Anclas[i];const auto r=Pantalla[i];
        if(!FMath::IsFinite(r.X)||!FMath::IsFinite(r.Y)||r.X<25.||r.Y<tope-48.||r.X>w-25.||r.Y>base+47.)continue;
        const bool luz=a.Texto==Objeto||(guiado&&a.Texto.Contains(Motivo,ESearchCase::IgnoreCase));
        if(luz)brillan++;
        const bool der=r.X>w*.59?true:r.X<w*.41?false:a.Lado>0;
        lados[der?1:0].Add({i,r.Y,luz});
    }
    struct Caja {int idx;double x,y,an;bool der,activa;uint32 color;};
    TArray<Caja> cajas;
    const double t=film?14.6:12.7,al=t*1.95+10.,paso=al+13.;
    for(int j=0;j<2;j++){
        auto& a=lados[j];if(a.IsEmpty())continue;
        a.StableSort([](const Ind& x,const Ind& y){return x.luz&&!y.luz;});
        int limite=film&&brillan?2:3;
        if(a.Num()>limite)a.SetNum(limite);
        a.Sort([](const Ind& x,const Ind& y){return x.y<y.y;});
        double bajo=tope;
        for(int i=0;i<a.Num();i++){
            const auto& entrada=a[i];const int index=entrada.i;
            const auto& rot=Anclas[index];const FVector2D pt=Pantalla[index];
            const double an=FMath::Min(w*.256,31.+p.Mide(rot.Texto,t,true));
            const double x=j?w-36.-an:36.;
            double sup=FMath::Max(bajo,base-al-paso*(a.Num()-i-1));
            const double y=FMath::Clamp(h*.458+1.19*(pt.Y-.458*h)-al*.5,bajo,sup);
            const bool act=entrada.luz||(!film&&(Sobre(p,x,y,an,al)||FVector2D::Distance(p.Cursor,pt)<13.));
            const uint32 color=act?P::Oro:rot.Color>0?rot.Color:P::Menta;
            if((j&&x<pt.X+12.)||(!j&&pt.X<x+an+12.)){
                if(!act)continue;
            }
            bajo=y+paso;
            const double x1=j?x:x+an,x2=j?x1-15.:x1+15.;
            p.Linea2(x1,y+al*.5,x2,y+al*.5,color,act?2.:1.15,.85f);
            p.Linea2(x2,y+al*.5,pt.X,pt.Y,0x051118,act?4.:2.4,.5f);
            p.Linea2(x2,y+al*.5,pt.X,pt.Y,color,act?2.:1.2,act?.98f:.81f);
            p.Caja(pt.X-4.5,pt.Y-4.5,9.,9.,0x06111A,.78f);
            p.Caja(pt.X-2.7,pt.Y-2.7,5.4,5.4,color);
            if(act)Punto(p,pt,10.+1.35*FMath::Sin(4.*T),color,1.55,.91f);
            cajas.Add({index,x,y,an,j==1,act,color});
        }
    }
    for(auto c:cajas){
        const auto& a=Anclas[c.idx];const FVector2D v=Pantalla[c.idx];
        p.Caja(c.x,c.y,c.an,al,c.activa?0x2B2925:0x07141F,c.activa?.98f:.91f);
        p.Caja(c.der?c.x+c.an-3.:c.x,c.y,3.,al,c.color);
        p.Txt(c.x+11.,c.y+6.,a.Texto,t,c.activa?P::Oro:P::Blanco,true,c.an-22.,1);
        if(!film){
            FString accion=TEXT("ver.libro.id.")+FString::FromInt(c.idx);
            p.Hit(c.x,c.y,c.an,al,accion);p.Hit(v.X-12.,v.Y-12.,24.,24.,accion);
        }
    }
    const bool ventana=Rinon?Nivel>2.48&&Nivel<4.07:Ojo?Nivel>3.89&&Nivel<5.49:Nivel>1.58&&Nivel<2.4;
    if(ventana&&Objeto.IsEmpty()&&Diana.X>260.&&Diana.X<w-230.&&Diana.Y>114.&&Diana.Y<base+39.){
        const double radio=FMath::Clamp(17.+1.7*FMath::Sin(3.*T),12.,24.);
        Punto(p,Diana,radio+1.,0x06111A,3.,.74f);
        Punto(p,Diana,radio,P::Oro,1.7,.94f);
        if(!film)p.Hit(Diana.X-23,Diana.Y-23.,46.,46.,TEXT("ver.libro.mas"));
    }
}



void FL::Escala(P& p,D& d,bool film){
    using namespace PanelFocal;
    if(Pixel<=0.||Campo<=0.)return;
    const double v=AnchoEscala(Campo);
    const double ancho=Pixel*v,arriba=p.H-(film?120.:171.),x=36.;
    const FString valor=Longitud(v);
    const double end=x+ancho;
    p.Caja(x-10.,arriba-10.,ancho+23.+p.Mide(valor,11.7,true),29.,0x04121D,.83f);
    p.Caja(x,arriba+4.,ancho,2.,P::Blanco);
    p.Caja(x,arriba-1.,2.,7.,P::Blanco);p.Caja(end-2.,arriba-1.,2.,7.,P::Blanco);
    p.Txt(end+7.,arriba-6.,valor,11.7,P::Blanco,true);
    if(!film){
        p.Hit(x-10.,arriba-10.,ancho+23.+p.Mide(valor,11.7,true),29.,TEXT("ver.libro.tema.1"));
    }
}
void FL::Referencia(P& p,D& d){
    using namespace PanelFocal;
    if(!Nombre||(!Rinon&&!Ojo)||Quiasma||!Objeto.IsEmpty()||(Rinon?Nivel<2.88:Nivel<4.68))return;
    const bool film=p.A.Grabador.IsValid();
    const double x=54.,y=p.H-(film?202.:254.);
    const double x0=x+27.;
    const double m=Rinon?9.25:17.5;
    p.Caja(x-26.,y-61.,119.,120.,0x06111C,.84f);
    if(Rinon){
        TArray<FVector2D> borde;FVector2D sitio;
        AstraRinonFocal::Contorno(Izq,borde,sitio);
        for(int i=0;i<borde.Num();i++){
            auto a=borde[i]*m+FVector2D(x0,y);
            auto b=borde[(i+1)%borde.Num()]*m+FVector2D(x0,y);
            p.Linea2(a.X,a.Y,b.X,b.Y,P::Gris,1.65,.94f);
        }
        const auto f=sitio*m+FVector2D(x0,y);
        p.Caja(f.X-2.,f.Y-2.,4.,4.,P::Menta);Punto(p,f,6.5,P::Menta,1.4);
        p.Txt(x+65.,y+35.,Izq?TEXT("I"):TEXT("D"),10,P::Gris,true);
    }else{
        const FVector c=AstraOjoFocal::Centro(3);
        const auto ojo=AstraOjoFocal::Retina()-c;
        const double escala=44./FMath::Max(ojo.Size(),.01);
        const FVector2D centro(x0,y),punto=centro+FVector2D(-ojo.Y,-ojo.Z)*escala;
        Punto(p,centro,44.,P::Gris,1.35);
        for(int i=-8;i<=8;i++){
            const double a=i*.126;
            const double b=a+.126;
            p.Linea2(x0+25.+9.*FMath::Cos(a*2.65),y+21.*FMath::Sin(a*2.65),x0+25.+9.*FMath::Cos(b*2.65),y+21.*FMath::Sin(b*2.65),P::Gris,1.4);
        }
        p.Caja(punto.X-2.,punto.Y-2.,4.,4.,P::Menta);Punto(p,punto,6.25,P::Menta,1.5);
    }
    if(!film)p.Hit(x-26.,y-61.,119.,120.,Paso(Rinon?2.61:4.));
}
void FL::Detalles(P& p,D& d){
    using namespace PanelFocal;
    auto f=FichaNivel();
    const double x=IzqPanel(p,true),w=p.W-x,h=p.H-163.;
    const double a=x+22.,b=w-44.;
    p.Caja(x,71.,w,h-71.,0x081722,.975f);
    p.Hit(x,71.,w,h-71.,TEXT("ver.libro.bloque"));
    p.Caja(x,71.,1.1,h-71.,P::Linea);
    p.Txt(a,96.,TEXT("EN ESTE PUNTO"),10.8,P::Menta,true);
    p.Boton(p.W-56.,86.,39.,35.,TEXT("×"),TEXT("ver.libro.fin"),false,16.);
    p.Parrafo(a,136.,b,Titulo(),17.5,P::Blanco,2,false,true);
    const TCHAR* opciones[]={TEXT("Función"),TEXT("Cómo se ve"),TEXT("Patología"),TEXT("Alrededor")};
    for(int k=0;k<4;k++)Pildora(p,a+double(k%2)*.505*b,205.+43.*(k/2),b*.495,opciones[k],TEXT("ver.libro.tema.")+FString::FromInt(k),Tipo==k);
    FString materia;
    const FString local=Leer(f,TEXT("explicacion"),Leer(Contexto,TEXT("voz")));
    FString q=Leer(f,TEXT("pregunta"),TEXT("¿Qué hace esta estructura?"));
    if(Tipo==0)materia=local;
    if(Tipo==1){materia=Leer(f,TEXT("tecnica"),Leer(f,TEXT("limite"),Datos()));q=TEXT("¿Qué permite ver la técnica?");}
    if(Tipo==2){materia=Leer(f,TEXT("clinica"),Leer(Parte(Parte(Citas,Zona),TEXT("1")),TEXT("clinica")));q=TEXT("¿Qué cambia si se altera?");}
    if(Tipo==3){materia=Leer(f,TEXT("vecinos"),Leer(Contexto,TEXT("voz")));q=TEXT("¿Qué tiene al lado?");}
    if(materia.IsEmpty()){materia=local;q=TEXT("¿Dónde estamos?");}
    p.Parrafo(a,309.,b,q,13.7,Tipo==2?P::Oro:P::Menta,2,false,true);
    const int filas=FMath::Max(4,int((h-356.-174.)/23.));
    p.Parrafo(a,364.,b,materia,13.,P::Blanco,filas);
    const FString ficha=Leer(f,TEXT("limite"),Datos());
    p.Caja(a,h-174.,b,1.,P::Linea);
    p.Parrafo(a,h-162.,b,ficha,10.9,P::Gris,3);
    const bool tiene=Estudio().StartsWith(TEXT("https://"));
    if(tiene)p.Boton(a,h-93.,b,36.,Glosa?TEXT("Enlace copiado"):TEXT("Copiar fuente   ·   ")+Leer(f,TEXT("credito"),TEXT("leer el estudio")),TEXT("ver.libro.copiar"),false,10.8,Glosa?P::Menta:P::Azul);
    if(Rinon&&Tipo==2&&Nivel>4.6)p.Boton(a,h-49.,b,37.,Lesion?TEXT("Ver barrera de referencia"):TEXT("Ver cambios en los pedicelos"),TEXT("ver.libro.lesion"),Lesion,11.4);
    else p.Boton(a,h-49.,b,37.,TEXT("Explorar relaciones"),TEXT("ver.libro.seguir"),false,11.4,P::Menta);
}


void FL::Dibujar(P& p,D& d){
    if(Corazon){Corazon->Dibujar(p,d);return;}
    if(Dorso){Dorso->Dibujar(p,d);return;}
    using namespace PanelFocal;
    const double w=p.W,h=p.H;
    const bool film=p.A.Grabador.IsValid(),conVoz=d.Relato&&!Libre;
    const bool micro=Ojo&&!Quiasma&&Nivel>6.9999;
    const FString tema=Rinon?(Nivel<1.02?TEXT("Riñones"):Izq?TEXT("Riñón izquierdo"):TEXT("Riñón derecho")):Ojo?TEXT("Ojo izquierdo"):Leer(d.Zona,TEXT("titulo"),Leer(d.Zona,TEXT("nombre"),Zona));
    const FString titulo=micro&&!conVoz?AstraOjoFocal::TituloFase(RelojLocal):Titulo();
    const auto* r=d.Relato.Get();
    FString frase=conVoz&&r->Frases.IsValidIndex(r->Frase)?r->Frases[r->Frase]:FString();
    if(!film)p.Hit(0.,70.,w,h-232.,TEXT("ver.girar"));
    if(film){
        const double ancho=FMath::Min(.60*w,FMath::Max(245.,p.Mide(titulo,21.,true)+53.));
        p.Caja(24.,22.,ancho,79.,0x071420,.89f);
        p.Caja(24.,22.,3.,79.,P::Menta);
        p.Txt(43.,31.,tema.ToUpper()+TEXT("     /     ")+Etapa().ToUpper(),10.6,P::Menta,true,ancho-26.);
        p.Txt(43.,55.,titulo,21.,P::Blanco,true,ancho-23.);
        p.Txt(w-380.,30.,TEXT("ANATOMY   /   ASTRA"),11.7,P::Blanco,true,343.,2);
        const double let=p.Mide(Datos(),11.6,true);
        Etiqueta(p,w-let-52.,h-130.,Datos(),11.6,P::Gris);
    }else{
        p.Caja(0.,0.,w,71.,0x07131E,.977f);p.Caja(0.,70.,w,1.,P::Linea);
        p.Txt(30.,12.,TEXT("ANATOMY  /  ASTRA      ·      ")+tema.ToUpper(),10.2,P::Menta,true,w-801.);
        p.Txt(30.,31.,titulo,18.7,P::Blanco,true,w-800.);
        Pildora(p,w-774.,17.,148.,TEXT("Ficha de lectura"),TEXT("ver.libro.ver"),Referir);
        Pildora(p,w-620.,17.,131.,TEXT("En esta clase"),TEXT("ver.libro.indice"));
        Pildora(p,w-482.,17.,137.,TEXT("Relaciones"),TEXT("ver.libro.seguir"));
        Pildora(p,w-338.,17.,169.,TEXT("Comparar    D"),TEXT("ver.comparar"),false,P::Azul);
        p.Boton(w-151.,15.,124.,40.,TEXT("Cerrar   Esc"),TEXT("ver.cerrar"),false,11.7);
        double x=28.;double m=IzqPanel(p,Referir);
        auto nivel=[&](FString s,double n,double q){
            double u=FMath::Clamp(p.Mide(s,11.7,true)+29.,72.,151.);
            if(x+u>m-19.)return;
            Pildora(p,x,88.,u,s,Paso(n),!Quiasma&&Nivel>=q&&Nivel<(Rinon?(n==0.?.62:n==1.?1.48:n==1.7?2.33:n==2.61?2.94:n==3.1?4.48:n==5.?5.57:n==6.?6.66:n==7.?7.42:10.):q+(n==0.?.5:1.)));
            x+=u+7.;
        };
        nivel(TEXT("Cuerpo"),0.,0.);
        if(Rinon){
            nivel(TEXT("Entorno"),1.,.62);nivel(TEXT("Hilio"),1.7,1.48);
            nivel(TEXT("Corte"),2.61,2.33);nivel(TEXT("Nefrona"),3.1,2.94);nivel(TEXT("Glomérulo"),5.,4.48);
            nivel(TEXT("Capilar"),6.,5.57);nivel(TEXT("Podocitos"),7.,6.66);nivel(TEXT("Proteínas"),7.58,7.42);
        }else if(Ojo){
            nivel(TEXT("Órbita"),1.,.5);nivel(TEXT("Iris"),2.,1.5);nivel(TEXT("Ojo"),3.,2.5);
            nivel(TEXT("Corte"),4.,3.5);nivel(TEXT("Retina"),5.,4.5);nivel(TEXT("Bastón"),6.,5.5);
            if(Max>6.)nivel(TEXT("Rodopsina"),7.,6.5);
        }else{
            nivel(TEXT("Entorno"),1.,.5);nivel(TEXT("Acercamiento"),2.,1.5);nivel(TEXT("Interior"),3.,2.5);
        }
        if(Rinon&&Nivel<2.25&&x+168.<m)p.Boton(m-177.,87.,150.,37.,Izq?TEXT("Ver derecho"):TEXT("Ver izquierdo"),TEXT("ver.libro.lado"),false,11.2);
        if(Rinon&&Nivel>5.38&&x+168.<m)p.Boton(m-179.,87.,153.,37.,Lesion?TEXT("Ver referencia"):TEXT("Ver alteración"),TEXT("ver.libro.lesion"),Lesion,11.2,P::Oro);
        if(Ojo&&x+172.<m)p.Boton(m-184.,87.,155.,37.,Quiasma?TEXT("Volver al ojo"):TEXT("Quiasma óptico"),TEXT("ver.libro.via"),Quiasma,11.2,P::Azul);
    }
    Referencia(p,d);
    MostrarPuntos(p,d,film);
    Escala(p,d,film);
    if(film){
        if(!frase.IsEmpty()){
            double tam=17.8;
            while(tam>13.4&&p.Mide(frase,tam,false)>1.78*w)tam-=.55;
            const bool dos=p.Mide(frase,tam,false)>w*.918;
            p.Caja(0.,h-96.,w,96.,0x05111B,.957f);
            p.Parrafo(.04*w,h-(dos?82.:65.),w*.92,frase,tam,P::Blanco,2,true);
        }
        if(conVoz&&r->Total>.1)p.Caja(0.,h-2.,w*r->T/r->Total,2.,P::Menta);
        return;
    }
    p.Caja(0.,h-152.,w,152.,0x071520,.986f);p.Caja(0.,h-152.,w,1.,P::Linea);
    const double ancho=IzqPanel(p,Referir);
    if(!Referir){
        Pildora(p,w-472.,h-204.,112.,TEXT("Rótulos   N"),TEXT("ver.nombres"),Nombre);
        Pildora(p,w-352.,h-204.,111.,TEXT("Centrar   R"),TEXT("ver.libro.centro"));
        if(Nivel<1.41)Pildora(p,w-234.,h-204.,124.,TEXT("Contexto"),TEXT("ver.aislar"),d.Contexto);
        else Pildora(p,w-234.,h-204.,124.,Congelado?TEXT("Animar    P"):TEXT("Pausa    P"),TEXT("ver.libro.reloj"),Congelado);
        p.Boton(w-106.,h-203.,35.,35.,TEXT("−"),TEXT("ver.libro.lejos"),false,14.);
        p.Boton(w-65.,h-203.,35.,35.,TEXT("+"),TEXT("ver.libro.zoom"),false,14.);
    }else Detalles(p,d);
    if(micro&&!conVoz){
        for(int j=0;j<4;j++)p.Boton(ancho*.5-135.+j*67.,h-215.,60.,34.,FString::FromInt(j+1),TEXT("ver.libro.estado.")+FString::FromInt(j),AstraOjoFocal::Fase(RelojLocal)==j,11.2);
    }
    if(conVoz){
        p.Boton(28.,h-132.,161.,44.,r->Fin?TEXT("Repetir"):r->Pausa?TEXT("Continuar"):TEXT("Pausar clase"),TEXT("ver.libro.voz"),true,12.2);
        p.Boton(199.,h-131.,40.,42.,TEXT("‹"),TEXT("paseo.menos"),false,16.);
        p.Boton(246.,h-131.,40.,42.,TEXT("›"),TEXT("paseo.mas"),false,16.);
        p.Txt(301.,h-120.,p.Minutos(r->T)+TEXT(" / ")+p.Minutos(r->Total),11.,P::Gris,true,124.);
        p.Parrafo(425.,h-133.,w-658.,frase,13.4,P::Blanco,2);
        p.Boton(w-216.,h-131.,73.,42.,r->Voz?TEXT("Voz"):TEXT("Mudo"),TEXT("paseo.voz"),false,11.4,r->Voz?P::Menta:P::Oro);
        p.Boton(w-134.,h-131.,106.,42.,TEXT("Explorar"),TEXT("ver.libro.manual"),false,11.6);
    }else{
        p.Boton(28.,h-132.,200.,44.,r&&!r->Fin?TEXT("Retomar clase"):TEXT("Escuchar clase"),TEXT("ver.libro.voz"),true,12.1);
        p.Txt(251.,h-134.,Etapa()+TEXT("    ·    ")+Datos(),11.4,P::Menta,true,w-499.);
        FString pregunta=Leer(FichaNivel(),TEXT("pregunta"),TEXT("Elegí un rótulo o acercate con la rueda para reconocer las estructuras."));
        if(micro)pregunta=AstraOjoFocal::LeyendaFase(RelojLocal);
        p.Parrafo(251.,h-113.,w-488.,pregunta,micro?11.8:13.,P::Blanco,2);
        p.Boton(w-221.,h-131.,193.,42.,TEXT("Pieza  ")+FString::FromInt(d.IdPieza),TEXT("ver.ficha"),false,11.6,P::Azul);
    }
    p.Boton(28.,h-62.,46.,38.,TEXT("‹"),TEXT("ver.libro.menos"),false,16.);
    p.Boton(81.,h-62.,92.,38.,TEXT("Cuerpo"),TEXT("ver.primero"),false,11.6);
    const FString destinoTC=AstraPerspectiva::EnlaceTC(d);
    const bool conTC=!destinoTC.IsEmpty()&&p.A.TC.PorId.Contains(destinoTC);
    const double iz=197.,der=w-338.-(conTC?155.:0.),longitud=der-iz;
    p.Caja(iz,h-45.,longitud,4.,P::Linea);
    p.Caja(iz,h-45.,longitud*FMath::Clamp(Nivel/Max,0.,1.),4.,P::Menta);
    for(int n=0;n<=int(Max);n++)p.Caja(iz+longitud*n/Max-1.2,h-49.,2.4,12.,n<=Nivel?P::Menta:P::Gris);
    p.Caja(iz+longitud*Nivel/Max-4.8,h-52.,9.6,18.,P::Menta);
    p.Hit(iz,h-64.,longitud*Region()/Max,41.,TEXT("ver.nivel"));
    p.Hit(iz,h-64.,longitud,41.,TEXT("ver.libro.nivel"));
    p.Boton(der+23.,h-62.,109.,38.,TEXT("Acercar  ›"),TEXT("ver.libro.mas"),false,11.6,P::Menta);
    if(conTC){
        const FString rotulo=Rinon?(destinoTC==TEXT("kidney_left")?TEXT("TC · Izquierdo"):TEXT("TC · Derecho")):TEXT("TC de referencia");
        p.Boton(der+143.,h-62.,142.,38.,rotulo,TEXT("ver.mpr"),false,11.3,P::Menta);
    }
    p.Boton(w-190.,h-62.,162.,38.,TEXT("Ir a la frase"),TEXT("ver.frase"),false,11.5);
}
