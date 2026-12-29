#include "AstraMapa.h"
#include "AstraPantalla.h"

// Los señaladores están expresados en coordenadas del documento original.
// Se desplazan con la cámara y se ocultan al pedir la lámina sin intervención.
namespace AstraLector {
using P2=FVector2D;
struct FGuia {double X,Y,Z;const TCHAR* Accion;const TCHAR* Pista;};
static constexpr FGuia Tejido[]={
 {.5,.5,1.,TEXT("Observá primero"),TEXT("Buscá un espacio claro y seguí su borde.")},
 {.27,.49,1.28,TEXT("01    Espacio aéreo"),TEXT("La zona clara corresponde al interior de una cavidad.")},
 {.29,.51,1.52,TEXT("Luz transmitida"),TEXT("La pared teñida deja pasar menos luz que el espacio sin tejido.")},
 {.385,.445,1.86,TEXT("02    Seguí el borde"),TEXT("Leé la línea de arriba hacia abajo.")},
 {.383,.436,1.98,TEXT("Dos espacios vecinos"),TEXT("La misma pared limita ambas cavidades.")},
 {.386,.458,2.48,TEXT("03    Contraste"),TEXT("En H&E, los núcleos suelen verse azul violáceo y otras estructuras se ven rosadas.")},
 {.369,.423,1.97,TEXT("Cómo interpretarlo"),TEXT("El protocolo de tinción de esta fotografía no está especificado.")},
 {.401,.523,2.76,TEXT("04    Núcleos"),TEXT("Un óvalo violeta puede corresponder al perfil de un núcleo.")},
 {.315,.759,2.7,TEXT("05    Buscá sangre"),TEXT("Elementos rojizos compatibles con eritrocitos en la pared.")},
 {.293,.737,2.51,TEXT("Forma y posición"),TEXT("Buscá el conjunto dentro de un tabique. Un color aislado es insuficiente.")},
 {.5,.5,1.,TEXT("Probá sin las pistas"),TEXT("Encontrá otra pared compartida antes de ver la respuesta.")},
 {.67,.607,1.61,TEXT("Una posible respuesta"),TEXT("Un espacio encima, otro debajo y una línea de tejido entre ambos.")},
 {.729,.594,2.,TEXT("Del aire a la sangre"),TEXT("La distancia entre ambos lados del tabique es pequeña.")},
 {.661,.564,1.57,TEXT("Qué falta medir"),TEXT("Una fotografía fija no registra el paso del tiempo.")},
 {.698,.671,2.09,TEXT("Escala"),TEXT("Ampliar en pantalla no proporciona una calibración en micrómetros.")},
 {.661,.709,1.17,TEXT("De dos a tres dimensiones"),TEXT("Una serie de cortes permite seguir una pared en profundidad.")},
 {.5,.5,1.,TEXT("Otra investigación"),TEXT("Los valores que siguen se obtuvieron con microscopía confocal.")},
 {.5,.5,1.,TEXT("278 µm de media"),TEXT("Entrada alveolar. Desviación estándar de 53 µm en ese estudio.")},
 {.5,.5,1.,TEXT("La medida y su límite"),TEXT("La medida de otra muestra no calibra esta fotografía.")}};
static constexpr FGuia PET[]={
 {.5,.5,1.,TEXT("Sóleo izquierdo"),TEXT("Una misma estructura anatómica en tres personas.")},
 {.5,.5,1.,TEXT("Diez participantes"),TEXT("La figura muestra tres de los casos estudiados durante la marcha.")},
 {.5,.5,1.,TEXT("FDG marcada con flúor 18"),TEXT("La señal depende de la llegada del trazador, el transporte y su retención.")},
 {.5,.5,1.,TEXT("Fotones en coincidencia"),TEXT("Cada par detectado aporta información para reconstruir la distribución.")},
 {.5,.5,1.,TEXT("Tomografía por emisión de positrones"),TEXT("La imagen combina muchas observaciones en el tiempo.")},
 {.5,.27,1.47,TEXT("A · B · C    Forma"),TEXT("Los contornos anatómicos se delimitaron con resonancia magnética.")},
 {.5,.237,1.65,TEXT("Zonas destacadas"),TEXT("El 5 % de vóxeles de mayor captación en cada sóleo se marcó en azul oscuro.")},
 {.14,.224,2.47,TEXT("Un vóxel"),TEXT("Un volumen de imagen incluye la contribución de muchas células.")},
 {.49,.641,1.78,TEXT("D · E · F    Cortes"),TEXT("Cortes a dos tercios de la altura del sóleo izquierdo. Ejes en centímetros.")},
 {.465,.648,1.82,TEXT("Leé la escala"),TEXT("Buscá la barra de color que acompaña cada panel.")},
 {.341,.637,2.03,TEXT("El mismo color cambia de valor"),TEXT("En D, el rojo llega a 6. En E, llega a 4,5. Valores de captación estandarizada.")},
 {.5,.877,1.48,TEXT("G · H · I    Distribución"),TEXT("Abajo se lee el valor de captación. A la izquierda, cuántos vóxeles lo presentan.")},
 {.5,.629,1.42,TEXT("Diferencias regionales"),TEXT("El trazador se acumula de forma desigual incluso dentro de un músculo.")},
 {.5,.5,1.,TEXT("Límites de la medida"),TEXT("La FDG no cuantifica por sí sola el oxígeno consumido ni el ATP producido.")}};
}
void AstraLectura(FAstraPintor& P,double Iz,double T,double An,double B){
    using namespace AstraLector;
    auto& A=P.A;bool foto=A.E.Id==TEXT("p_micro");const bool cine=A.VistaLimpia;
    int32 j=FMath::Clamp(A.E.Frase-(foto?A.Mapa.N:0),0,foto?18:13);
    auto* pasos=foto?Tejido:PET;const auto& paso=pasos[j];const auto& previo=pasos[FMath::Max(0,j-1)];
    double u=FMath::SmoothStep(.0,.28,A.E.Fase);
    double zx=FMath::Lerp(previo.Z,paso.Z,u),cx=FMath::Lerp(previo.X,paso.X,u),cy=FMath::Lerp(previo.Y,paso.Y,u);
    if(foto&&j==14)zx+=.99*FMath::Sin(UE_DOUBLE_PI*A.E.Fase);
    const bool marcas=A.VerCapas;
    if(!marcas){cx=cy=.5;zx=1.;}
    double arriba=T+(cine?(foto?105.:102.):(foto?107.:58.)),abajo=B-15.,alto=abajo-arriba;
    const double wit=marcas?FMath::Clamp(An*.238,272.,368.):0.;
    const double ix=Iz+(foto?125.:12.),iw=An-(ix-Iz)-wit-21.;
    P.Caja(Iz,T,An,B-T,0x061018);
    double Ra=double(A.Foto->GetSizeX())/A.Foto->GetSizeY(),w=FMath::Min(iw,alto*Ra)*zx*A.Zoom,h=w/Ra;
    // El usuario puede mover la imagen durante cualquier paso sin desregistrar las marcas.
    double panx=(.5-cx)*w+A.MoverFoto.X,pany=(.5-cy)*h+A.MoverFoto.Y;
    panx=FMath::Clamp(panx,-FMath::Max(0.,(w-iw)*.5),FMath::Max(0.,(w-iw)*.5));
    pany=FMath::Clamp(pany,-FMath::Max(0.,(h-alto)*.5),FMath::Max(0.,(h-alto)*.5));
    double x=ix+(iw-w)*.5+panx,y=arriba+(alto-h)*.5+pany;
    P.Imagen(A.PincelFoto,ix,arriba,iw,alto,Ra,zx*A.Zoom,P2(panx,pany));
    if(marcas){
        const double xx=ix+iw+12.,yy=arriba+8.;
        P.Caja(xx,yy,wit-7,alto-14.,P.Tarjeta,.98f);
        P.Caja(xx,yy,wit-7,3,P.Menta);
        P.Txt(xx+18,yy+20,foto?TEXT("LECTURA DE TEJIDO"):TEXT("LECTURA DE PET"),10.5,P.Menta,true,wit-43);
        double f=P.Parrafo(xx+18,yy+63,wit-43,paso.Accion,17,P.Blanco,3,false,true);
        P.Parrafo(xx+18,f+16,wit-43,paso.Pista,13.2,P.Gris,6);
        double pie=abajo-105.;
        P.Caja(xx+18,pie-13,wit-43,1,P.Linea);
        P.Parrafo(xx+18,pie,wit-43,foto?TEXT("Fotografía de Yale Rosen. No hay una barra de escala publicada."):TEXT("Kolk y col.   ·   PLOS ONE, 2019. Figura 3. Cada columna corresponde a una persona."),10.5,P.Gris,3);
        if(!cine)P.Txt(xx+18,abajo-40,TEXT("Rótulos    ·    Ver el original"),10,P.Menta,true,wit-45);
        P.L.PushClip(FSlateClippingZone(P.Geo(ix,arriba,iw,alto)));
        auto xy=[&](double a,double b){return P2(x+w*a/(foto?961.:735.),y+h*b/(foto?694.:884.));};
        auto contorno=[&](const TArray<P2>& q){
            TArray<P2> puntos;for(auto p:q)puntos.Add(p*P.S);
            for(int k=0;k<2;k++)FSlateDrawElement::MakeLines(P.L,++P.Z,P.G.ToPaintGeometry(),puntos,ESlateDrawEffect::None,AstraColor(k?0xFCE88B:0x0D2835),true,float((k?2.:5.)*P.S));
        };
        auto aro=[&](double a,double b,double radx,double rady){
            TArray<P2> q;for(int k=0;k<=44;k++){double z=k*2*UE_DOUBLE_PI/44.;q.Add(xy(a+radx*FMath::Cos(z),b+rady*FMath::Sin(z)));}contorno(q);
        };
        auto rec=[&](double a,double b,double rw,double rh){contorno({xy(a,b),xy(a+rw,b),xy(a+rw,b+rh),xy(a,b+rh),xy(a,b)});};
        auto rot=[&](double a,double b,const TCHAR* texto,double ancho,bool der=false){
            auto z=xy(a,b);double tx=FMath::Clamp(z.X+(der?38.:-ancho-38.),ix+13.,ix+iw-ancho-13.);
            double ty=FMath::Clamp(z.Y-59.,arriba+9.,abajo-47.);
            P.Linea2(tx+ancho*.5,ty+17.,z.X,z.Y,0x102F37,3.);
            P.Caja(tx,ty,ancho,33,0x0B2231,.98f);P.Txt(tx+6,ty+6,texto,11.7,0xFFF7C6,true,ancho-12,1);
            P.Caja(z.X-4.,z.Y-4.,8.,8.,0x0D2733);P.Caja(z.X-2.,z.Y-2.,4.,4.,0xFEE787);
        };
        if(foto&&j>=1&&j<=2){aro(214,351,104,89);rot(214,351,TEXT("Espacio aéreo"),152);}
        if(foto&&(j==3||j==4)){
            TArray<P2> v;const P2 tramos[]={{355,235},{354,251},{360,273},{362,293},{369,310},{380,334},{391,357},{403,384}};
            int32 n=j==3?FMath::Clamp(2+int32(A.E.Fase*8.),2,8):8;
            for(int i=0;i<n;i++)v.Add(xy(tramos[i].X-4.,tramos[i].Y));
            contorno(v);rot(360,277,TEXT("Tabique"),111,true);
            if(j==4){rot(266,372,TEXT("Espacio 1"),126);rot(492,358,TEXT("Espacio 2"),126,true);}
        }
        if(foto&&(j==5||j==7)){aro(403,373,13,18);rot(407,374,TEXT("Perfiles oscuros"),163,true);}
        if(foto&&(j==8||j==9)){aro(293,526,23,26);rot(296,525,TEXT("Posibles eritrocitos"),181,true);}
        if(foto&&(j==11||j==12)){
            contorno({xy(538,420),xy(570,426),xy(638,421),xy(681,420),xy(711,410),xy(746,416)});
            rot(648,426,TEXT("Tabique"),120);
            if(j==12){aro(758,414,32,20);rot(757,410,TEXT("Región capilar"),145,true);}
        }
        if(!foto&&j==6)rec(48,37,95,286);
        if(!foto&&j==7){aro(75,203,18,27);rot(80,188,TEXT("Zona de captación"),168,true);}
        if(!foto&&j==8)rec(294,501,149,147);
        if(!foto&&(j==9||j==10)){
            rec(202,489,28,166);rec(452,489,35,166);
            if(j==9)rec(697,489,36,166);
        }
        if(!foto&&j==11)rec(51,711,154,141);
        P.L.PopClip();
    }
    const double wc=FMath::Min(iw-10.,P.Mide(A.Cap().Credito,10.5)+29.);
    P.Caja(ix+4,abajo-34,wc,30,P.Fondo,.93f);P.Txt(ix+14,abajo-28,A.Cap().Credito,10.5,P.Gris,false,wc-19.);
}
