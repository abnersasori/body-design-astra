#include "AstraSensorACT.h"
#include "AstraOperacionTinta.h"

namespace AstraSensorACT {
// El dibujo de los contactos es un índice de lectura de la estructura.
// Las coordenadas cristalográficas están en la vista de la izquierda.
static void Cristal(FAstraPintor& p,double x,double y,double w,double h,double frase){
    using namespace TintaPuente;
    constexpr uint32 azucar=0xD0BDFF,anti=0x72E9D1,trom=0xFFB574;
    const bool juntos=frase>=3.;
    Franja(p,x,y,w,TEXT("01    /    MECANISMO MOLECULAR"),TEXT("PDB   ·   1TB6"));
    p.Txt(x,y+47.,juntos?TEXT("Dos proteínas sobre una cadena"):TEXT("Buscá la cadena violeta"),22.3,papel,true,w);
    p.Parrafo(x,y+91.,w,juntos?
        TEXT("La cadena acerca la trombina a la antitrombina. Eso facilita que la antitrombina la inactive."):
        TEXT("Estos 16 azúcares imitan la heparina. La heparina de la operación contiene cadenas de varios tamaños."),16.,gris,3);
    const double t=y+181.,alto=FMath::Max(136.,h*.61-181.),k=t+alto*.35;
    p.Caja(x,t,w,alto,pizarra);
    const double a=x+w*.115,b=x+w*.885;
    const double av=FMath::SmoothStep(2.31,3.35,frase)*15.;
    for(int i=0;i<16;i++){
        const double pos=FMath::Lerp(a,b,i/15.);
        if(i!=15)p.Linea2(pos,k,pos+(b-a)/15.,k,azucar,2.2);
        Aro(p,pos,k,7.,azucar,2.);
        if(i<=av)Punto(p,pos,k,azucar,3.6);
    }
    p.Txt(x+9.,k-45.,TEXT("Imitador de heparina    ·    SR123781"),13.,azucar,true,w-18.,1);
    // Dos puntos de unión esquemáticos, sin atribuir contactos a residuos específicos.
    for(int j=0;j<2;j++){
        const double cx=x+w*(j?.752:.248);
        const uint32 col=j?trom:anti;
        p.Linea2(cx,k+11.,cx,k+alto*.22,col,2.,juntos?1.f:.48f);
        p.Txt(cx-w*.22,k+alto*.25,j?TEXT("Trombina"):TEXT("Antitrombina"),17.,col,true,w*.44,1);
        p.Txt(cx-w*.22,k+alto*.25+29.,j?TEXT("Participa en la coagulación"):TEXT("Frena la coagulación"),12.5,gris,false,w*.44,1);
    }
    const double limite=y+h*.64;
    Ficha(p,x,limite,w,h*.164,TEXT("CÓMO SE OBTUVO"),TEXT("La difracción de rayos X permitió resolver la estructura a 2,5 Å. La cámara gira alrededor del cristal."),azul,14.7);
    Ficha(p,x,y+h*.82,w,h*.18,TEXT("LÍMITE DE LA IMAGEN"),juntos?
        TEXT("El cristal contiene trombina inactiva. El factor Xa también es una diana y queda fuera de esta imagen."):
        TEXT("El cristal muestra posiciones. Medir el tiempo de coagulación de una muestra requiere otra prueba."),ambar,14.7);
}

void Panel(FAstraPintor& p,double x,double y,double w,double h,double frase){
    using namespace TintaPuente;
    if(frase<4.)return Cristal(p,x,y,w,h,frase);
    const auto m=En(frase);
    const bool previo=frase<5.,fin=!m.Detectado;
    const uint32 activo=fin?ambar:agua;
    Franja(p,x,y,w,TEXT("02    /    TIEMPO DE COAGULACIÓN ACTIVADO"),TEXT("ACT   ·   Un método"));
    p.Txt(x,y+47.,previo?TEXT("¿Qué detecta el aparato?"):fin?TEXT("El imán sale del campo de detección"):TEXT("El detector aún localiza el imán"),21.8,papel,true,w);
    p.Parrafo(x,y+91.,w,previo?TEXT("El tubo gira y el imán queda abajo. Un detector fijo reconoce el campo del imán desde fuera del tubo."):
        fin?TEXT("Al formarse el coágulo, el imán queda atrapado y sube con el tubo. Cuando el detector deja de reconocerlo, se detiene el reloj."):
        m.Fibrina>.35?TEXT("Una red de fibrina comienza a atrapar el imán. Seguí la pieza dorada a medida que el tubo la arrastra."):
        TEXT("La muestra de sangre entra en contacto con un activador. A partir de ese momento se mide el tiempo."),16.,gris,3);
    const double t=y+181.,alto=FMath::Max(145.,h*.623-181.);
    p.Caja(x,t,w,alto,pizarra);
    p.Txt(x+18.,t+16.,TEXT("LECTURA DEL DETECTOR"),11.5,gris,true,w*.48);
    p.Txt(x+w*.50,t+14.,fin?TEXT("Fuera de alcance"):TEXT("Imán presente"),14.,activo,true,w*.50-22.,2);
    // La línea muestra estados discretos del captor, sin simular un voltaje.
    const double xi=x+w*.145,xf=x+w*.819,ya=t+alto*.367,yb=t+alto*.612;
    const double mov=FMath::Lerp(xi,xf,m.Progreso);
    p.Txt(x+16.,ya-10.,TEXT("Sí"),13.,gris,true,w*.12);
    p.Txt(x+16.,yb-10.,TEXT("No"),13.,gris,true,w*.12);
    for(double nivel:{ya,yb})p.Caja(xi,nivel,x+w-19.-xi,1.,surco);
    p.Linea2(xi,ya-9.,xi,yb+12.,gris,1.3);
    p.Linea2(xi,ya,mov,ya,agua,3.);
    if(fin){
        p.Linea2(xf,ya,xf,yb,ambar,2.);
        p.Linea2(xf,yb,x+w-19.,yb,ambar,3.);
        Punto(p,xf,yb,ambar,4.7);
    }else{
        p.Caja(mov-1.,ya-9.,1.7,yb-ya+21.,agua,.78f);
        Punto(p,mov,ya,agua,4.7);
    }
    const double yg=t+alto*.771;
    p.Txt(x+12.,yg,TEXT("Activación"),12.6,agua,true,w*.31);
    p.Txt(x+w*.28,yg-1.,fin?TEXT("Intervalo en segundos"):previo?TEXT("Antes de medir"):TEXT("Tiempo en curso"),13.5,activo,true,w*.44,1);
    p.Txt(x+w*.71,yg,fin?TEXT("Fin del registro"):TEXT("Detección"),12.6,fin?ambar:gris,true,w*.29-17.,2);
    const double fondo=y+h*.646;
    Ficha(p,x,fondo,w,h*.156,TEXT("QUÉ SE MIDE"),TEXT("El ACT mide los segundos desde que se activa la muestra hasta que el aparato detecta el coágulo."),azul,14.6);
    Ficha(p,x,y+h*.82,w,h*.18,frase>=6.?TEXT("QUÉ FALTA SABER"):TEXT("DOS MEDICIONES DIFERENTES"),
        frase>=6.?TEXT("Con la misma heparina, el aparato, el activador y el estado de la muestra pueden cambiar el resultado."):
        TEXT("El ACT mide tiempo. Otra sonda mide el volumen de sangre que pasa por el injerto en un minuto."),ambar,14.6);
}
}