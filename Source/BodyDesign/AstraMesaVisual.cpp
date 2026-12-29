#include "AstraRealidad.h"
#include "AstraRealidadPrivada.h"
#include "AstraPantalla.h"

namespace AstraRealidad {
static FString decimal(double v,int n=1){
    auto r=FString::Printf(TEXT("%.*f"),n,v);return r.Replace(TEXT("."),TEXT(","));
}
static void regla(FAstraPintor& p,double x,double y,double w,double a,const FString& k,const FString& titulo,const FString& valor){
    p.Txt(x,y,titulo,12,p.Blanco,true,w*.68);
    p.Txt(x+w*.68,y,valor,12,p.Menta,true,w*.32,2);
    a=FMath::Clamp(a,.0,1.);
    p.Caja(x,y+37,w,3,p.Linea);p.Caja(x,y+37,w*a,3,p.Menta);p.Caja(x+w*a-3,y+31,6,15,p.Menta);
    p.Hit(x,y+25,w,28,k);
}
bool Pintar(FAstraPintor& p){
    auto& a=p.A;
    if(!a.MesaRA||a.Panel!=TEXT("aumentada"))return false;
    auto& e=*a.MesaRA;const auto& t=a.TC;
    if(!t.Lista.IsValidIndex(e.ID))return false;
    const auto& obj=t.Lista[e.ID];
    const bool viva=bool(e.Origen),foto=e.Estado==1&&e.Textura.IsValid();
    const bool oculto=foto&&e.Localizado&&!e.Mostrar;
    const double der=FMath::Clamp(p.W*.265,395.,455.),X=p.W-der,x=X+25.,w=der-50.;
    p.Caja(0,0,p.W,p.H,0x06111B);
    p.Caja(0,0,p.W,70,0x0B1926);p.Caja(0,69,p.W,1,p.Linea);
    p.Txt(26,14,TEXT("ANATOMY    /    ASTRA"),10,p.Menta,true);
    p.Txt(25,33,TEXT("Realidad aumentada"),15,p.Blanco,true);
    p.Caja(263,17,1,36,p.Linea);
    p.Txt(288,26,viva?TEXT("CÁMARA LOCAL"):TEXT("ENSAYO     /     CÁMARA APAGADA"),12,viva?p.Oro:p.Menta,true,300);
    p.Txt(X-372,25,viva?TEXT("Solo en este equipo   ·   Sin grabación"):TEXT("Imagen de prueba   ·   Tarjeta en movimiento"),12,p.Gris,false,356,2);
    p.Boton(x,15,w*.59-4,40,viva?TEXT("Apagar cámara"):TEXT("Usar cámara"),TEXT("ra.camara"),viva,12,viva?p.Rojo:p.Menta);
    p.Boton(x+w*.59+4,15,w*.41-4,40,TEXT("Volver   ×"),TEXT("atras"),false,12);

    p.Caja(X,70,der,p.H-70,0x0C1B28);p.Caja(X,70,1,p.H-70,p.Linea);
    p.Txt(x,96,TEXT("TOMOGRAFÍA     /     ")+obj.Caso.ToUpper(),11,p.Menta,true,w-112);
    p.Txt(x+w-110,96,FString::Printf(TEXT("%d   /   %d"),e.ID+1,t.Lista.Num()),11,p.Tenue,true,110,2);
    p.Parrafo(x,122,w,obj.Nombre,21,p.Blanco,2,false,true);
    p.Boton(x,198,43,37,TEXT("‹"),TEXT("ra.anterior"),false,15);
    p.Boton(x+w-43,198,43,37,TEXT("›"),TEXT("ra.siguiente"),false,15);
    p.Boton(x+50,198,w-100,37,TEXT("Ir al corte en TC"),TEXT("ra.tc"),false,12,p.Menta);
    p.Txt(x,249,obj.Parcial?TEXT("Cobertura parcial del estudio"):TEXT("Vóxel isotrópico de 1,5 mm"),11,obj.Parcial?p.Oro:p.Gris,false,w);
    p.Caja(x,285,w,1,p.Linea);
    p.Txt(x,307,TEXT("ESTRUCTURAS"),10,p.Tenue,true);
    const double u=(w-8)*.5;
    p.Boton(x,331,u,38,TEXT("Solo la pieza"),TEXT("ra.sola"),!e.Entorno,12);
    p.Boton(x+u+8,331,u,38,TEXT("Con vecinas"),TEXT("ra.entorno"),e.Entorno,12);
    p.Boton(x,378,u,38,TEXT("Corte axial"),TEXT("ra.corte"),e.Seccion,12);
    p.Boton(x+u+8,378,u,38,TEXT("Rótulos"),TEXT("ra.marcas"),e.Rotulos,12);
    if(e.Seccion){
        regla(p,x,437,w,double(e.Corte-e.Primero)/FMath::Max(1,e.Ultimo-e.Primero),TEXT("ra.nivel"),TEXT("Altura del corte"),FString::Printf(TEXT("%d"),e.Corte+1));
        p.Txt(x,496,TEXT("Turquesa    /    máscara original del estudio"),11,p.Menta,false,w);
    }else{
        p.Parrafo(x,438,w,e.Entorno?(e.Piezas.Num()==1?FString(TEXT("Esta zona no tiene otras piezas segmentadas cercanas en la misma serie.")):FString::Printf(TEXT("%d superficies del mismo estudio. Las piezas vecinas se ven en azul grisáceo."),e.Piezas.Num())):FString(TEXT("Activá el corte axial para ver los valores de la tomografía dentro de la superficie 3D.")),13,p.Gris,3);
    }
    regla(p,x,540,w,(e.Zoom-.45)/1.35,TEXT("ra.escala"),TEXT("Tamaño de la pieza"),decimal(e.Zoom,2)+TEXT(" ×"));
    regla(p,x,606,w,(e.Campo-35.)/63.,TEXT("ra.campo"),TEXT("Campo horizontal"),decimal(e.Campo,0)+TEXT("°"));
    p.Caja(x,684,w,1,p.Linea);
    p.Txt(x,705,TEXT("PATRÓN     /     ARUCO    4 × 4    ·    23"),11,p.Oro,true,w);
    static const char* matriz[]={"000000","011010","011010","010000","000100","000000"};
    p.Caja(x,740,88,88,0xFFFFFF);
    for(int i=0;i<6;i++)for(int j=0;j<6;j++)if(matriz[j][i]=='0')p.Caja(x+11+i*11.,751+j*11.,11.15,11.15,0x000000);
    p.Parrafo(x+104,737,w-104,viva?TEXT("Mantené visibles los cuatro bordes de la tarjeta. Evitá reflejos y dobleces."):TEXT("Usá la tarjeta impresa de la guía para mover el órgano sobre tu mesa."),12,p.Blanco,4);
    p.Txt(x,p.H-43,TEXT("Escala ilustrativa    ·    Sin registro en personas"),11,p.Gris,false,w);
    const double ancho=X-48.,alto=p.H-240.;
    const double aw=FMath::Min(ancho,alto*e.W/e.H),ah=aw*e.H/e.W;
    const double l=24.+(ancho-aw)*.5,b=98.+(alto-ah)*.5;
    p.Caja(l-1,b-1,aw+2,ah+2,p.Linea);
    p.Caja(l,b,aw,ah,0x071019);
    if(foto){
        p.Imagen(e.Pincel,l,b,aw,ah,double(e.W)/e.H);
        p.Hit(l,b,aw,ah,TEXT("ra.mover"));
    }
    const double factor=aw/e.W;
    if(e.Localizado&&foto&&e.Rotulos){
        const auto& m=e.Marco;
        for(int i=0;i<4;i++){
            FVector2D v(l+factor*m.XY[2*i],b+factor*m.XY[2*i+1]);
            for(int n:{(i+1)%4,(i+3)%4}){
                FVector2D y(l+factor*m.XY[2*n],b+factor*m.XY[2*n+1]);
                y=FMath::Lerp(v,y,.094);
                p.Linea2(v.X,v.Y,y.X,y.Y,0x0C2234,4.2);
                p.Linea2(v.X,v.Y,y.X,y.Y,p.Menta,2.5);
            }
        }
        if(!oculto&&e.Ancla.X>0.&&e.Ancla.Y>0.&&e.Ancla.X<e.W&&e.Ancla.Y<e.H){
            const double ax=l+e.Ancla.X*factor,ay=b+e.Ancla.Y*factor;
            const double tw=FMath::Min(aw*.34,FMath::Clamp(p.Mide(obj.Nombre,13)+45.,150.,328.));
            const bool iz=e.Ancla.X>.425*e.W;
            const double tx=iz?l+21:l+aw-tw-21,ty=b+ah*.315;
            const double sx=iz?tx+tw:tx;
            p.Linea2(sx,ty+19.,ax,ay,0x0B2633,3.9);
            p.Linea2(sx,ty+19.,ax,ay,p.Oro,1.4);
            p.Caja(ax-3,ay-3,6,6,p.Oro);
            p.Caja(tx,ty,tw,38,0x081725,.96f);p.Caja(tx,ty,3,38,p.Oro);
            p.Txt(tx+9,ty+8,obj.Nombre,13,p.Blanco,true,tw-18,1);
        }
    }
    if(!foto||!e.Localizado){
        p.Caja(l+aw*.5-263,b+ah*.5-46,526,92,p.Fondo,.945f);
        p.Txt(l+aw*.5-245,b+ah*.5-30,!foto?(e.Estado==2?TEXT("Imagen detenida"):TEXT("Preparando la imagen")):TEXT("Se necesita una tarjeta completa"),16,p.Blanco,true,490,1);
        p.Txt(l+aw*.5-245,b+ah*.5+5,!foto?TEXT("La cámara se puede apagar desde arriba."):TEXT("Dejá un borde blanco alrededor de un único patrón 23."),12,p.Menta,false,490,1);
    }else{
        p.Caja(l+15,b+15,282,35,0x071521,.92f);p.Caja(l+29,b+28,8,8,p.Menta);
        p.Txt(l+46,b+24,TEXT("Tarjeta 23    /    ajuste ")+decimal(e.Marco.Error,2)+TEXT(" px"),11,p.Blanco,true,243);
        p.Caja(l+15,b+ah-51,330,35,0x071521,.92f);
        p.Txt(l+29,b+ah-43,oculto?TEXT("Tarjeta sin modelo"):e.Seccion?TEXT("Plano axial   /   misma serie de TC"):TEXT("Superficie 3D   /   segmentación de TC"),11,p.Blanco,true,304);
    }
    if(foto&&e.Localizado&&e.Mostrar&&e.Seccion&&e.Conteos.IsValidIndex(e.Corte-e.PrimeraCota)&&e.Maximo>0){
        const int j=e.Corte-e.PrimeraCota,cuenta=e.Conteos[j];
        const double sx=l+15.,sy=b+ah-218.,sw=FMath::Min(331.,aw*.345),cw=sw-38.;
        p.Caja(sx,sy,sw,158,p.Fondo,.959f);
        p.Txt(sx+16,sy+12,TEXT("ÁREA DE LA MÁSCARA"),10,p.Menta,true,sw-32.);
        p.Txt(sx+15,sy+34,decimal(cuenta*.0225,2)+TEXT(" cm²"),19,p.Blanco,true,sw-32.);
        p.Txt(sx+16,sy+70,FString::FromInt(cuenta)+TEXT(" píxeles  ×  2,25 mm²"),12,p.Gris,false,sw-32.);
        auto Y=[&](int32 u){return sy+137.-(37.*e.Conteos[u])/e.Maximo;};
        auto XX=[&](int32 u){return sx+19.+cw*u/FMath::Max(1,e.Conteos.Num()-1);};
        p.Caja(sx+19,sy+137,cw,1,p.Linea);
        for(int i=1;i<e.Conteos.Num();i++)p.Linea2(XX(i-1),Y(i-1),XX(i),Y(i),p.Menta,1.42);
        p.Linea2(XX(j),sy+95,XX(j),sy+142,p.Oro,1.7);
        p.Caja(XX(j)-3,Y(j)-3,6,6,p.Oro);
    }
    const double cy=p.H-112.;
    p.Boton(24,cy,166,39,e.Mostrar?TEXT("Ocultar modelo"):TEXT("Ver modelo"),TEXT("ra.limpia"),false,12);
    p.Boton(198,cy,145,39,TEXT("Girar 90°"),TEXT("ra.gira"),false,12);
    p.Boton(351,cy,143,39,TEXT("Centrar"),TEXT("ra.cara"),false,12);
    if(!viva)p.Boton(502,cy,189,39,e.Detenido?TEXT("Mover la tarjeta"):TEXT("Pausar tarjeta"),TEXT("ra.espera"),e.Detenido,12);
    if(!viva&&!a.Taller)p.Boton(701,cy,133,39,TEXT("Guía con voz"),TEXT("tutor.iniciar"),true,12);
    p.Txt(849,cy+9,TEXT("Arrastrar   /   Rueda para ampliar"),11,p.Gris,false,X-871.,2);
    p.Txt(26,p.H-45,e.Aviso.Len()?e.Aviso:TEXT("TotalSegmentator    ·    TC de referencia    /    El ajuste en píxeles compara las esquinas de la tarjeta. No mide precisión anatómica."),11,e.Aviso.Len()?p.Oro:p.Gris,false,ancho);
    if(e.Pedir){
        a.Areas.Reset();
        p.Caja(0,0,p.W,p.H,0x020A11,.81f);
        const double cx=p.W*.5-323.,y=p.H*.5-162.;
        p.Caja(cx,y,646,324,p.Tarjeta);p.Caja(cx,y,646,3,p.Menta);
        p.Txt(cx+31,y+28,TEXT("USO LOCAL     /     OPCIONAL"),11,p.Menta,true);
        p.Txt(cx+30,y+60,TEXT("Activar la cámara del equipo"),21,p.Blanco,true);
        p.Parrafo(cx+31,y+114,579,TEXT("Apuntá a la tarjeta impresa sobre una mesa. La imagen se procesa en este equipo mientras la vista está abierta. La aplicación no graba, no transmite y no usa el micrófono."),14,p.Blanco,4);
        p.Txt(cx+31,y+214,TEXT("Podés apagarla en cualquier momento o seguir con la demostración."),12,p.Gris,false,579);
        p.Boton(cx+30,y+255,259,42,TEXT("Seguir sin cámara"),TEXT("ra.cancelar"),false,13);
        p.Boton(cx+301,y+255,315,42,TEXT("Activar cámara local"),TEXT("ra.confirmar"),true,13);
    }
    return true;
}
}
