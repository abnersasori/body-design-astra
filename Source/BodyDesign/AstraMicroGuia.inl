// Microscopía de miocardio. Este archivo se incluye una sola vez en AstraMicroscopio.cpp.
// Los tiempos son posiciones locales de frase del lector. No corre otro reloj.
// Plano es el número que lee el estudiante (desde 1). U,V son índices en el recorte
// original (desde 0). El ajuste de cámara se calcula sobre la geometría de la serie.
namespace MicroGuia {
using namespace MicroAstra;
using P=FAstraPintor;
using M=FAstraMicroscopio;
using A=FAstraConfocalDatos;
using Q=FVector2D;
constexpr uint32 Naranja=0xFF974C,Turquesa=0x63DECC,Violeta=0xBF99FF,Salmon=0xF59D88;
enum class Fila : uint8 {
    Ninguna,GrisW,Anotacion,Perfil,Plano,Escala,PasoZ,Area,Volumen,Medidas,Comun,Falta,Sobra,
    Errores,Referencia,Estimada,Par,Dice,Campo,Media,Detectadas,SinPar,Umbral,Restan,Contraste
};
struct Toma {
    int Paso=-1,J=-1,Plano=0;
    double F=0.,Giro=-70.,Elev=12.,Uso=.94,Cerca=0.,AumentoMalla=0.;
    double Zoom=1.,U=335.5,W=335.5;
    bool Mascara=true,Caja3D=false,Facetas=false;
    Fila Dato=Fila::Ninguna;
    const TCHAR* Pie=TEXT("");
    const TCHAR* Marca=TEXT("");
    const TCHAR* Marca3D=TEXT("");
    uint32 Color=Blanco,Color3D=Salmon;
    int X=0,Y=0;
    V Lugar=V::ZeroVector;
    // Las verificaciones se hacen de nuevo sobre los píxeles cargados. 0 = sin prueba,
    // 1 = anotación, 2 = solo anotación, 3 = solo estimación, 4 = intersección,
    // 5 = borde anotado. El punto más próximo ha de estar dentro de Radio.
    int Clase=0,Radio=8;
    void Foto(double z,double u,double v){Zoom=z;U=u;W=v;}
    void Punto(int u,int v,const TCHAR* texto,int clase,uint32 c,int radio=8){
        X=u;Y=v;Marca=texto;Clase=clase;Color=c;Radio=radio;
    }
    void Malla(V q,const TCHAR* texto,uint32 color=Salmon){
        Lugar=q;Marca3D=texto;Color3D=color;
    }
    void Mira(double g,double e,double uso=.94){Giro=g;Elev=e;Uso=uso;}
};
struct Clave {double Frase,Valor;};
template<int N> static double Curva(double f,const Clave (&p)[N]){
    for(int i=1;i<N;i++)if(f<=p[i].Frase){
        const double a=FMath::SmoothStep(p[i-1].Frase,p[i].Frase,f);
        return FMath::Lerp(p[i-1].Valor,p[i].Valor,a);
    }
    return p[N-1].Valor;
}
static double Tramo(double f,double a,double b){return FMath::SmoothStep(a,b,f);}
static double Durante(double f,double a,double b,double c,double d){return Tramo(f,a,b)*(1.-Tramo(f,c,d));}
static Toma Secuencia(int paso,double f){
    Toma t;
    if(paso<0||paso>15||f<0.)return t;
    t.Paso=paso;t.F=f;
    const int j=FMath::FloorToInt32(f);t.J=j;
    const bool b=paso>=8;
    t.Plano=b?176:153;
    switch(paso){
    case 0:{
        const Clave giro[]={{0.,-53.},{5.5,-70.},{9.3,-84.},{16.,-71.}};
        const double acerca=Durante(f,2.6,6.5,7.2,8.8);
        t.Mira(Curva(f,giro),15.-10.*Tramo(f,3.,10.),.70+.17*acerca);
        if(j>=2&&j<=7)t.Malla(V(0.,7.,9.),TEXT("Célula 315"));
        t.Pie=j<5?TEXT("Campo A  ·  Músculo del ventrículo izquierdo. La ubicación exacta en el atlas se desconoce."):
            j<9?TEXT("Salmón  ·  célula 315. El corte de las vecinas deja ver su superficie."):
            j<11?TEXT("El borde ámbar del plano 153 corresponde a la célula en salmón."):
            j<15?TEXT("El gris representa la señal registrada. El trazo ámbar procede de la anotación."):
            TEXT("El contorno se oculta para seguir la señal de la muestra.");
        if(j==9||j==10){
            t.Dato=Fila::Anotacion;
            t.Punto(240,105,TEXT("Borde de la 315"),5,Ambar);
        }
        if(j>=11)t.Dato=Fila::GrisW;
        t.Foto(1.+.69*Tramo(f,8.9,10.6),321.,172.);
        if(j>=15)t.Mascara=false;
        break;
    }
    case 1:{
        const Clave giro[]={{0.,-71.},{2.8,-105.},{5.4,-128.},{10.,-91.},{14.,-55.}};
        const double detalle=Durante(f,1.7,2.6,4.3,5.5);
        t.Mira(Curva(f,giro),9.+14.*detalle,.88+.10*detalle);
        if(j==2){
            if(f<2.30)t.Malla(V(-7.,5.,50.),TEXT("Extremo superior"));
            else if(f<2.64)t.Malla(V(-6.,7.,-.5),TEXT("Tramo angosto"));
            else t.Malla(V(12.,4.,-36.),TEXT("Curva inferior"));
        }
        if(j==3)t.Malla(V(12.,5.,36.),TEXT("Relieve del borde"));
        t.AumentoMalla=Durante(f,10.62,11.27,11.68,12.11);
        if(j==11){t.Facetas=true;t.Malla(V(-8.,7.,9.),TEXT("Triángulos"),Acua);}
        if(j==9||j==10)t.Punto(330,285,TEXT("Máscara 315"),1,Ambar,24);
        if(j>=12)t.Dato=j==12?Fila::Plano:Fila::Area;
        t.Pie=j<5?TEXT("La superficie en salmón representa la célula 315 sin las vecinas."):
            j<10?TEXT("La superficie se obtiene de las anotaciones revisadas en las sucesivas imágenes."):
            j==10?TEXT("Una misma etiqueta reúne los puntos de la célula a distintas profundidades."):
            j==11?TEXT("Se muestran aristas reales de la malla en una zona de la superficie."):
            TEXT("El modelo gira. La imagen y el área corresponden al plano 153.");
        break;
    }
    case 2:case 10:{
        const Clave planosA[]={{0.,89.},{1.82,89.},{6.6,116.},{8.95,135.},{9.35,136.},{10.1,136.},{13.93,188.}};
        const Clave planosB[]={{0.,112.},{2.46,112.},{4.45,134.},{5.45,149.},{6.7,155.},{8.7,188.},{10.74,211.}};
        t.Plano=FMath::RoundToInt32(b?Curva(f,planosB):Curva(f,planosA));
        const double abre=Tramo(f,b?7.7:11.8,b?11.8:14.95);
        t.Mira(-62.-28.*abre,28.*(1.-abre),.96);
        t.Dato=Fila::Plano;
        if(!b){
            if(j==12)t.Dato=Fila::Medidas;
            else if(j>=8&&j<=11)t.Dato=Fila::PasoZ;
            if(j==14)t.Dato=Fila::Perfil;
            if(j==6||j==7)t.Punto(286,319,TEXT("Sección óptica"),1,Ambar,42);
            t.Pie=j<3?TEXT("Lámina azul  ·  profundidad de la imagen central. El borde naranja sigue la malla."):
                j<8?TEXT("La lámina sitúa la sección óptica. La señal medida se ve en la imagen central."):
                j<12?TEXT("La separación entre planos indica el paso de muestreo. La resolución depende de la óptica."):
                j<14?TEXT("El área depende de la profundidad. El volumen usa toda la anotación."):
                TEXT("Plano 188  ·  dos perfiles con la misma etiqueta.");
        }else{
            if(j==2)t.Punto(188,312,TEXT("Perfil izquierdo"),1,Ambar,25);
            if(j==5||j==6)t.Dato=Fila::Perfil;
            if(j==7||j==8)t.Punto(471,343,TEXT("Hacia la derecha"),1,Ambar,47);
            if(j>=10)t.Dato=Fila::PasoZ;
            t.Pie=j<4?TEXT("El plano 112 corta la rama izquierda de la 517. La vista central mantiene la orientación."):
                j<7?TEXT("Dos perfiles separados en este plano pueden ser partes de la misma célula."):
                j<10?TEXT("La lámina avanza con la barra. La rama derecha ocupa ahora más espacio en el corte."):
                TEXT("Desde el primer plano, cada intervalo suma 0,2 µm de profundidad.");
        }
        break;
    }
    case 3:{
        // En la anotación A siguen separados a 167. El puente ya es continuo a 166.
        const Clave planos[]={{0.,188.},{2.0,188.},{3.65,179.},{6.65,172.},{7.20,168.},{7.55,166.},{8.2,162.},{9.12,153.}};
        t.Plano=FMath::RoundToInt32(Curva(f,planos));t.Mira(-90.,0.,.96);
        if(j<=1)t.Dato=Fila::Perfil;
        if(j==2)t.Punto(333,257,TEXT("Entre perfiles"),0,Blanco);
        if(j==4||j==5)t.Dato=Fila::Escala;
        if(j==7||j==8){
            t.Foto(1.+1.35*Durante(f,7.,7.62,8.36,9.),335.,265.);
            if(t.Plano<=166)t.Punto(336,268,TEXT("Unión del perfil"),1,Ambar,13);
        }
        if(j==9)t.Dato=Fila::Plano;
        if(j==10)t.Punto(260,255,TEXT("Borde continuo"),5,Ambar,14);
        if(j>=11)t.Mascara=false;
        t.Pie=j<3?TEXT("Las dos regiones llevan el número 315. El espacio entre ellas cambia con la profundidad."):
            j<7?TEXT("Izquierda  ·  intersección de la malla. Centro  ·  anotación del mismo plano."):
            j<9?TEXT("El detalle del centro sigue la zona donde los perfiles se unen."):
            j<11?TEXT("En el plano 153 se puede seguir el contorno de un extremo al otro."):
            TEXT("La opción Contorno permite volver a ver la señal sin las marcas.");
        break;
    }
    case 4:{
        const Clave giro[]={{0.,-76.},{6.,-90.},{9.,-67.},{12.,-52.},{15.,-78.}};
        t.Mira(Curva(f,giro),6.+15.*Durante(f,6.8,9.,11.,14.),.92);
        if(j<=1)t.Dato=Fila::Medidas;
        else if(j<7)t.Dato=Fila::Area;
        else if(j>=10)t.Dato=Fila::Volumen;
        t.Pie=j<2?TEXT("El área corresponde a una sección. El volumen incluye todas las capas anotadas."):
            j<7?TEXT("Los cuadrados del detalle son muestras de la imagen original del plano 153."):
            j<10?TEXT("Al añadir la separación entre planos, cada cuadrado representa la base de un vóxel."):
            j<14?TEXT("Para pasar de micrómetros cúbicos a picolitros se divide por mil."):
            TEXT("El volumen procede de los vóxeles de la anotación completa.");
        t.AumentoMalla=Durante(f,13.69,14.28,14.63,14.98);
        if(j==14)t.Facetas=true;
        break;
    }
    case 5:{
        const Clave giro[]={{0.,-76.},{3.,-50.},{8.,-79.},{12.,-96.},{16.,-73.},{21.,-48.}};
        t.Mira(Curva(f,giro),11.+8.*Durante(f,2.,5.,7.,10.),.93);
        const Clave planos[]={{0.,153.},{3.,153.},{3.44,149.},{4.,154.},{4.62,153.}};
        t.Plano=FMath::RoundToInt32(Curva(f,planos));
        t.Mascara=j>=8;
        if(j==1)t.Malla(V(-5.,4.,10.),TEXT("Región calculada"),Azul);
        if(j==3)t.Dato=Fila::Plano;
        if(j==8)t.Dato=Fila::Errores;
        if(j==9){t.Punto(319,328,TEXT("En ambas"),4,Turquesa);t.Dato=Fila::Comun;}
        if(j==10||j==11||j==12){
            const bool sobra=j==12||(j==10&&f>=10.50);
            if(sobra){t.Punto(444,475,TEXT("Solo cálculo"),3,Violeta);t.Dato=Fila::Sobra;}
            else{t.Punto(285,227,TEXT("Solo anotación"),2,Naranja);t.Dato=Fila::Falta;}
        }
        if(j==13)t.Dato=Fila::Errores;
        const double subir=Durante(f,10.84,11.29,11.68,12.07),bajar=Durante(f,11.83,12.27,12.74,13.24);
        t.Foto(1.+1.27*subir+1.23*bajar,302.+120.*bajar,230.+236.*bajar);
        if(j>=15&&j<=18)t.Dato=Fila::Dice;
        if(j==19)t.Dato=Fila::Estimada;
        if(j==20)t.Dato=Fila::Par;
        t.Pie=j<2?TEXT("Forma calculada con el método clásico. En el centro se ve primero la señal original."):
            j<5?TEXT("El método compara la intensidad y la continuidad entre capas vecinas."):
            j<8?TEXT("Un bloque completo agrupa cuatro muestras por eje. La anotación conserva su retícula original."):
            j<14?TEXT("Los colores del plano 153 distinguen zonas comunes, omitidas y añadidas."):
            j<19?TEXT("Dice compara la superposición en toda la pila, incluidas las capas que no vemos aquí."):
            TEXT("Volúmenes parecidos pueden incluir puntos diferentes.");
        break;
    }
    case 6:{
        const Clave giro[]={{0.,-71.},{4.8,-48.},{9.4,-89.},{13.,-104.},{18.,-72.}};
        t.Mira(Curva(f,giro),9.+9.*Durante(f,2.,6.,8.,11.),.94);
        const double sube=Durante(f,.1,.9,1.45,2.49)+Durante(f,7.75,8.27,8.59,9.);
        t.Foto(1.+.89*sube,345.,161.);
        if(j==0||j==1||j==8){t.Punto(349,130,TEXT("Extremo omitido"),2,Naranja);t.Dato=Fila::Falta;}
        if(j==1)t.Malla(V(10.,3.,31.),TEXT("Extremo del cálculo"),Azul);
        if(j==9){t.Punto(316,413,TEXT("Parte conservada"),4,Turquesa);t.Dato=Fila::Comun;}
        if(j==10)t.Dato=Fila::Par;
        if(j==12||j==13)t.Dato=Fila::Errores;
        if(j>=14&&j<=16)t.Dato=Fila::Detectadas;
        if(j==17)t.Dato=Fila::Dice;
        t.Pie=j<2?TEXT("El extremo superior de la anotación queda fuera de la región azul."):
            j<6?TEXT("La superficie es el resultado de separar regiones con dos redes entrenadas."):
            j<10?TEXT("A la izquierda se conserva una sola región, la asignada a la célula 315."):
            j<12?TEXT("El volumen estimado corresponde únicamente a la región asignada."):
            j<17?TEXT("La detección compara la intersección con la unión en las tres dimensiones."):
            TEXT("Dice usa el doble de la intersección y la suma de los dos volúmenes.");
        break;
    }
    case 7:{
        const Clave giro[]={{0.,-72.},{3.1,-92.},{7.,-55.},{12.,-73.},{17.,-98.},{20.,-76.}};
        t.Mira(Curva(f,giro),11.+9.*Durante(f,3.5,6.4,12.,17.),.94);
        t.Foto(1.+1.45*Durante(f,.55,1.33,2.65,3.4),341.,175.);
        if(j==1){t.Punto(348,122,TEXT("Falta en la estimación"),2,Naranja);t.Dato=Fila::Falta;}
        if(j==2){t.Punto(357,176,TEXT("Zona recuperada"),4,Turquesa);t.Dato=Fila::Comun;}
        if(j==3)t.Dato=Fila::Estimada;
        if(j>=4&&j<=6)t.Dato=Fila::Dice;
        if(j==7)t.Dato=Fila::Campo;
        if(j==8||j==9)t.Dato=Fila::Umbral;
        if(j>=10&&j<=13)t.Dato=Fila::Campo;
        if(j>=14&&j<=16)t.Dato=Fila::Media;
        if(j==17)t.Dato=Fila::Contraste;
        t.Pie=j<4?TEXT("Método mixto  ·  la región superior sigue incompleta en el plano 153."):
            j<7?TEXT("Primero se compara el resultado de los tres métodos para la célula 315."):
            j<10?TEXT("En el campo A también cuentan las referencias que tocan un borde de la muestra."):
            j<14?TEXT("Cada región puede asignarse a una sola referencia. Las parejas se eligen en conjunto."):
            j<18?TEXT("Una célula y el promedio del campo pueden favorecer métodos diferentes."):
            TEXT("El campo A se usó para ajustar el cálculo. Las reglas se mantienen al pasar al B.");
        break;
    }
    case 8:{
        const Clave giro[]={{0.,-72.},{3.7,-86.},{6.6,-58.},{12.,-76.}};
        t.Mira(Curva(f,giro),11.+9.*Durante(f,3.6,5.7,6.8,9.3),.79+.13*Durante(f,2.1,3.9,5.3,6.9));
        if(j>=3&&j<=5)t.Malla(V(2.,1.,-19.),TEXT("Célula 517"));
        if(j==6||j==7){t.Punto(434,354,TEXT("Borde de la 517"),5,Ambar,14);t.Dato=Fila::Anotacion;}
        t.Foto(1.+.87*Durante(f,5.85,6.71,7.8,8.64),448.,369.);
        if(j==11)t.Dato=Fila::Escala;
        t.Pie=j<3?TEXT("Campo B  ·  otra muestra humana del músculo del ventrículo izquierdo."):
            j<6?TEXT("Salmón  ·  célula 517. Las superficies azuladas corresponden a células vecinas."):
            j<8?TEXT("Las señales de dos superficies cercanas se distinguen mejor al recorrer varios planos."):
            TEXT("En el campo B se comprueba el cálculo con las reglas fijadas en el A.");
        break;
    }
    case 9:{
        const Clave giro[]={{0.,-76.},{1.6,-100.},{3.18,-54.},{5.4,-90.},{7.6,-90.},{11.,-62.}};
        const Clave alto[]={{0.,12.},{3.94,26.},{5.35,0.},{7.61,0.},{11.,17.}};
        t.Mira(Curva(f,giro),Curva(f,alto),.93);
        if(j==0||j==3)t.Malla(V(-5.,1.,-14.),TEXT("Unión de las ramas"));
        if(j==1)t.Malla(V(-47.,4.,25.),TEXT("Extremo izquierdo"));
        if(j==2)t.Malla(V(56.,-10.,16.),TEXT("Extremo derecho"));
        if(j==4)t.Punto(92,199,TEXT("Perfil pequeño"),1,Ambar);
        t.Caja3D=j>=5&&j<=7;
        t.Pie=j<4?TEXT("Las dos prolongaciones pertenecen a la misma célula anotada."):
            j<5?TEXT("La sección central muestra solo las partes que cruzan ese plano."):
            j<8?TEXT("La caja sigue los ejes de la muestra y se ajusta a los extremos de la malla."):
            TEXT("El hueco entre las dos ramas ocupa parte de la caja y queda fuera de la célula.");
        break;
    }
    case 11:{
        const Clave planos[]={{0.,211.},{.82,206.},{1.82,200.},{4.39,199.},{6.15,198.},{7.0,193.},{8.35,176.}};
        t.Plano=FMath::RoundToInt32(Curva(f,planos));t.Mira(-90.,0.,.96);
        if(j==2)t.Malla(V(34.3,-11.6,10.7),TEXT("Borde de la malla"),Naranja);
        if(j==3){t.Punto(507,282,TEXT("Borde anotado"),5,Ambar);t.Dato=Fila::Anotacion;}
        if(j==4)t.Punto(504,367,TEXT("Rama alargada"),1,Ambar,36);
        if(j==5)t.Dato=Fila::Perfil;
        if(j>=7&&j<=9)t.Dato=j==8?Fila::Plano:Fila::PasoZ;
        if(j==10)t.Punto(469,332,TEXT("Curva derecha"),1,Ambar);
        if(j==11)t.Punto(92,199,TEXT("También es la 517"),1,Ambar);
        t.Foto(1.+.84*Durante(f,10.84,11.38,11.92,12.66),183.,272.);
        t.Pie=j<4?TEXT("Naranja  ·  borde de la malla. Ámbar  ·  anotación original en la misma orientación."):
            j<7?TEXT("La etiqueta se conserva al cambiar de profundidad, aunque el perfil se divida."):
            j<10?TEXT("El plano inicial está a profundidad cero. Hasta el 176 hay 175 intervalos."):
            TEXT("El número 517 identifica tanto el perfil largo como la pequeña región superior izquierda.");
        break;
    }
    case 12:{
        const Clave giro[]={{0.,-84.},{4.5,-66.},{7.8,-52.},{10.3,-90.},{14.,-74.}};
        t.Mira(Curva(f,giro),9.+11.*Durante(f,3.5,7.,8.,10.),.93);
        if(j<=6)t.Dato=Fila::Area;
        else if(j<=11)t.Dato=Fila::Volumen;
        if(j==1||j==2)t.Punto(321,467,TEXT("Área del plano 176"),1,Ambar);
        if(j==8)t.Malla(V(55.,-10.,15.),TEXT("Una punta"));
        if(j==11)t.Caja3D=true;
        t.Pie=j<3?TEXT("Este perfil corresponde al plano 176. El área reúne todos los puntos de la etiqueta 517."):
            j<7?TEXT("El aporte de la capa se obtiene multiplicando su área por el paso de muestreo."):
            j<10?TEXT("La suma incluye los perfiles grandes y los cortes que apenas alcanzan una punta."):
            j<12?TEXT("La 517 se extiende más de izquierda a derecha y ocupa menos volumen que la 315."):
            TEXT("Las dos células elegidas están completas. Otras pueden continuar fuera de la imagen.");
        break;
    }
    case 13:{
        const Clave giro[]={{0.,-76.},{4.,-88.},{7.2,-42.},{10.,-61.},{15.,-99.},{18.,-78.}};
        t.Mira(Curva(f,giro),11.+19.*Durante(f,3.3,5.9,7.,10.2),.94);
        const double baja=Durante(f,2.73,3.52,4.37,5.12);
        t.Foto(1.+.36*Durante(f,.08,.86,2.53,3.03)+.98*baja,327.,440.+117.*baja);
        if(j<=1){t.Punto(327,468,TEXT("En ambas"),4,Turquesa);t.Dato=Fila::Comun;}
        if(j==3||j==4){t.Punto(303,585,TEXT("Solo cálculo"),3,Violeta);t.Dato=Fila::Sobra;}
        if(j>=4&&j<=7)t.Malla(V(-8.,-8.,-52.),TEXT("Región fusionada"),Azul);
        if(j==8||j==9)t.Dato=Fila::Par;
        if(j==10)t.Dato=Fila::Estimada;
        if(j==11)t.Dato=Fila::Dice;
        if(j>=13&&j<=17)t.Dato=Fila::Detectadas;
        t.Pie=j<3?TEXT("La coincidencia en un corte no describe por sí sola el volumen completo."):
            j<8?TEXT("La forma azul agrupa partes de células distintas. La fusión se produce en el cálculo."):
            j<12?TEXT("Una parte de la estimación queda fuera de la referencia. El exceso se ve en violeta."):
            j<17?TEXT("La asignación para comparar formas y el recuento de detecciones son pasos distintos."):
            TEXT("El recuento inferior abarca las referencias del campo B.");
        break;
    }
    case 14:{
        const Clave giro[]={{0.,-78.},{3.7,-65.},{7.6,-97.},{11.,-74.},{16.,-66.}};
        t.Mira(Curva(f,giro),10.+9.*Durante(f,3.,7.,9.,12.),.91);
        if(j<=1)t.Malla(V(6.,0.,-24.),TEXT("Anotación 517"));
        if(j==2||j==3||j==10)t.Dato=Fila::Estimada;
        if(j==8||j==9)t.Dato=Fila::Campo;
        if(j==11||j==12){t.Punto(257,447,TEXT("Sin pareja propia"),2,Naranja);t.Dato=Fila::Falta;}
        if(j==13)t.Dato=Fila::Dice;
        if(j==14)t.Dato=Fila::Par;
        if(j==15)t.Dato=Fila::Detectadas;
        t.Foto(1.+.52*Durante(f,10.55,11.3,12.68,13.43),341.,448.);
        t.Pie=j<4?TEXT("Salmón  ·  anotación de la 517. La red no tiene una región individual asignada a esta célula."):
            j<8?TEXT("Varias regiones abarcan partes de la 517 y de sus vecinas. Aquí solo se muestra la referencia."):
            j<11?TEXT("Las regiones elegidas para otras células no se vuelven a asignar a la 517."):
            j<13?TEXT("Naranja  ·  puntos de la referencia que quedan sin cubrir en esta comparación."):
            TEXT("El resultado de la célula 517 y el recuento de todo el campo se leen por separado.");
        break;
    }
    case 15:{
        // La máscara 109 está entre los planos 101 y 164. La 517 y la 109
        // comparten 153 vóxeles, repartidos entre los planos 155 y 162.
        // Abrir el ángulo al entrar en la 109. Desde el frente el plano 159
        // queda rasante a su silueta y sólo se percibe el trazo de la 517.
        const Clave giro[]={{0.,-66.},{2.5,-84.},{4.25,-60.},{6.35,25.},{7.65,40.},{9.95,-69.},{11.1,-95.},
                            {13.,-80.},{16.8,-53.},{19.3,-67.},{21.,-86.},{24.,-71.}};
        const Clave elev[]={{0.,10.},{2.3,6.},{4.2,23.},{6.34,10.},{7.57,1.},{8.91,7.},{11.,18.},
                            {13.,11.},{16.7,20.},{19.45,15.},{21.3,7.},{24.,11.}};
        const Clave planos[]={{0.,176.},{5.,176.},{5.44,149.},{7.,149.},{7.38,159.},{8.12,159.},
                              {9.14,149.},{11.25,149.},{12.13,176.},{16.93,176.},{17.44,149.},
                              {20.69,149.},{21.84,176.}};
        const Clave cerca[]={{0.,0.},{.91,.0},{1.82,.88},{2.56,.88},{3.35,.15},{4.6,.08},{6.3,.74},
                             {7.51,.83},{8.8,0.},{9.46,.03},{10.46,.84},{11.77,.0},{16.74,.0},
                             {17.64,.62},{18.41,.0},{19.86,.0},{20.41,.46},{21.36,.0},{24.,.0}};
        t.Mira(Curva(f,giro),Curva(f,elev),.94);
        t.Plano=FMath::RoundToInt32(Curva(f,planos));
        t.Cerca=Curva(f,cerca);
        const double z149=Durante(f,5.38,6.16,6.85,7.41)+Durante(f,8.41,9.37,10.76,11.7)
                         +.55*Durante(f,17.07,17.66,20.4,21.3);
        const double z159=Durante(f,7.12,7.56,7.97,8.71);
        t.Foto(1.+1.09*z149+5.20*z159,293.+10.*z159,495.+74.*z159);
        if(j==0||j==3){t.Punto(257,447,TEXT("Solo anotación"),2,Naranja);t.Dato=Fila::Falta;}
        if(j==1||j==2||j==4||j==6||j==10||j==17||j==20)
            t.Malla(j==6?V(-17.6,2.3,-54.8):V(-10.,10.,-51.),TEXT("Fragmento 109"),Violeta);
        if(j==1||j==2||j==10)t.Dato=Fila::Estimada;
        if(j==4||j==5)t.Dato=Fila::Plano;
        if((j==6||j==10||j==17)&&t.Plano==149){
            t.Punto(284,592,TEXT("Fragmento 109"),3,Violeta);t.Dato=j==17?Fila::SinPar:Fila::Sobra;
        }
        if(j==7&&t.Plano==159){
            t.Punto(303,569,TEXT("En ambas"),4,Turquesa,3);t.Dato=Fila::Comun;
        }
        if(j==8||j==11){t.Malla(V(12.,-4.,-17.),TEXT("Célula 517"));t.Dato=Fila::Referencia;}
        if(j==9)t.Dato=Fila::Dice;
        if(j==12)t.Dato=Fila::Campo;
        if(j==13)t.Dato=Fila::Media;
        if(j==14)t.Dato=Fila::Detectadas;
        if(j==15)t.Dato=Fila::SinPar;
        if(j==16)t.Dato=Fila::Umbral;
        if(j==18||j==19)t.Dato=Fila::Restan;
        if(j==20)t.Dato=Fila::Contraste;
        if(j==23){t.Punto(437,350,TEXT("Límite anotado"),5,Naranja,12);t.Dato=Fila::Falta;}
        t.Pie=j<3?TEXT("Salmón  ·  célula 517 anotada. Violeta  ·  pequeño fragmento asignado por el método mixto."):
            j<5?TEXT("El trazo claro sitúa el plano 176 sobre la malla. Este plano no cruza el fragmento."):
            j==5?TEXT("La marca de la barra retrocede hacia el plano 149. La franja violeta sitúa el fragmento."):
            j==6?TEXT("En el plano 149 el fragmento está debajo del perfil largo. Los colores siguen separados."):
            j==7?TEXT("El detalle del plano 159 muestra parte de los puntos compartidos en la pila."):
            j<10?TEXT("El índice de Dice compara los volúmenes completos, no solo la sección ampliada."):
            j<12?TEXT("El volumen violeta pertenece al fragmento. La superficie en salmón sitúa la referencia."):
            j<16?TEXT("Arriba se lee la célula 517. Abajo se resume el conjunto de referencias del campo B."):
            j<18?TEXT("El límite de tamaño se aplica a las referencias. El recuento de predicciones incluye fragmentos."):
            j<20?TEXT("Las referencias sin detectar se cuentan aparte de las regiones calculadas sin pareja."):
            j==20?TEXT("La mejora del promedio del campo no evita el error individual de la célula 517."):
            j<23?TEXT("Esta relación se observó en el campo B. El mapa de ARN procede de otra muestra."):
            TEXT("El borde determina qué señales de la imagen se atribuyen a la célula.");
        break;
    }
    default:break;
    }
    return t;
}
static bool HayGuia(const M& m){
    const int paso=m.PasoActual;
    return paso>=0&&paso<=15&&m.FraseMicro>=0.&&m.Tipo==FMath::Max(0,paso%8-4)&&!m.Regiones;
}
static Toma Leer(const M& m){
    return HayGuia(m)?Secuencia(m.PasoActual,m.FraseMicro):Toma();
}
static bool Par517(const M& m,const A& a){
    return m.Modo==0&&!m.Regiones&&m.Serie==160130&&m.Tipo==3&&!m.NoDisponible&&
        a.Id==517&&a.Pred[2].Leida&&a.Pred[2].Pred==109&&!a.Pred[2].Objeto.P.IsEmpty();
}
static const Celula& Modelo(const M& m,const A& a){
    if(!m.Regiones&&!m.NoDisponible&&m.Tipo>0&&m.Tipo<=4){
        const auto& pred=a.Pred[m.Tipo-1];
        if(pred.Leida&&pred.Pred&&!pred.Objeto.P.IsEmpty())return pred.Objeto;
    }
    return a.Mallas[0];
}
} // MicroGuia

void FAstraMicroscopio::Dirigir(double frase){
    // Un arrastre pausa el relato y mantiene la última pose. Una orden de corte
    // o de modo ya pone PasoActual a -1 y entrega el visor al usuario.
    if(frase<0.||!Datos||PasoActual<0||PasoActual>15)return;
    FraseMicro=frase;
    const MicroGuia::Toma t=MicroGuia::Leer(*this);
    if(t.Paso<0)return;
    GiroMicro=t.Giro;ElevMicro=t.Elev;
    Z=FMath::Clamp(t.Plano-1,0,Datos->N-1);
    Contorno=t.Mascara;
    Automatico=false;
    if(t.Paso==7||t.Paso==15){
        // Una entrada directa al capítulo también permite comparar los métodos.
        // Las dos estimaciones se leen una sola vez por campo.
        if(!Datos->Comparadas){
            Datos->CargarEstimacion(1);
            Datos->CargarEstimacion(2);
            Datos->Comparadas=true;
        }
    }
}

namespace MicroGuia {
// En esta pantalla se ve el lado izquierdo de una cámara de perspectiva más
// ancha. Restar el desplazamiento lateral por la profundidad evita encuadrar
// el centro geométrico y perder la silueta bajo la columna del microscopio.
struct Pose {
    V Centro=V::ZeroVector;
    double Distancia=1.;
};
struct Optica {
    V Eje,Der,Arr;
    double KX,KY,Focal,PX,PY;
    Q Pantalla(V pos,const Pose& ojo)const{
        const V d=pos-ojo.Centro;
        const double z=d|Eje,dist=ojo.Distancia+z;
        if(dist<.001)return Q(-1.e5,-1.e5);
        return Q(PX+Focal*((d|Der)-KX*z)/dist,PY-Focal*((d|Arr)-KY*z)/dist);
    }
};
struct Ajuste {
    const Optica& Cam;
    double AX,AY;
    double Iz=1.e20,De=-1.e20,Inf=1.e20,Sup=-1.e20,Prox=1.e20,Lejos=-1.e20;
    Ajuste(const Optica& c,double ancho,double alto,double ocupacion):Cam(c),
        AX(FMath::Max(.001,ancho*ocupacion/c.Focal)),AY(FMath::Max(.001,alto*ocupacion/c.Focal)){}
    void Vertice(const V& pos){
        const double z=pos|Cam.Eje,x=(pos|Cam.Der)-z*Cam.KX,y=(pos|Cam.Arr)-z*Cam.KY;
        Iz=FMath::Min(Iz,x+AX*z);De=FMath::Max(De,x-AX*z);
        Inf=FMath::Min(Inf,y+AY*z);Sup=FMath::Max(Sup,y-AY*z);
        Prox=FMath::Min(Prox,z);Lejos=FMath::Max(Lejos,z);
    }
    void Puntos(const Celula& m){for(const V& p:m.P)Vertice(p);}
    Pose Resolver()const{
        if(Lejos<Prox)return Pose();
        const double z=.5*(Prox+Lejos);
        // Para cada eje, la distancia mínima es el semiancho entre los dos
        // soportes del frustum, dividido por la apertura de ese eje.
        const double lejos=FMath::Max((De-Iz)*.5/AX,(Sup-Inf)*.5/AY);
        const V centro=Cam.Eje*z+Cam.Der*(.5*(Iz+De)+z*Cam.KX)+Cam.Arr*(.5*(Inf+Sup)+z*Cam.KY);
        return {centro,z+FMath::Max(lejos,1.-Prox)};
    }
};
static V Elegir(const Celula& m,V punto){
    double mejor=1.e20;
    V destino=punto;
    for(const V& p:m.P){
        const double valor=V::DistSquared(p,punto);
        if(valor<mejor){destino=p;mejor=valor;}
    }
    return destino;
}
static FBox Limites(const Celula& c){
    FBox caja(ForceInit);for(const V& p:c.P)caja+=p;return caja;
}
static V Esquina(const FBox& b,int i){
    return V((i&1)?b.Max.X:b.Min.X,(i&2)?b.Max.Y:b.Min.Y,(i&4)?b.Max.Z:b.Min.Z);
}
static void BordesCaja(FAstraDibujo& e,const Celula& c){
    const FBox b=Limites(c);
    for(int i=0;i<8;i++)for(int k:{1,2,4})if(!(i&k)){
        const bool frente=k==1&&i==6;
        e.Tubo({Esquina(b,i),Esquina(b,i|k)},frente?.32:.145,frente?Acua:0x7396AD,6);
    }
}
// Hexágono alrededor de cada arista. Grosor acotado también en las caras casi
// paralelas al plano, donde una franja de profundidad parecería una mancha.
static void Trazo(FAstraPiel& g,V a,V b,double radio,FColor color){
    V eje=b-a;
    if(!eje.Normalize())return;
    V x=FMath::Abs(eje.Y)<.95?V(0.,1.,0.):V(0.,0.,1.);
    x=(x-eje*(x|eje)).GetSafeNormal();
    const V y=V::CrossProduct(eje,x),ext=eje*(.21*radio);
    constexpr double co[]={1.,.5,-.5,-1.,-.5,.5};
    constexpr double si[]={0.,.8660254,.8660254,0.,-.8660254,-.8660254};
    const int base=g.V.Num();
    for(int k=0;k<6;++k){
        const V n=x*co[k]+y*si[k];
        g.Vertice(a-ext+n*radio,n,color);
        g.Vertice(b+ext+n*radio,n,color);
    }
    for(int k=0;k<6;++k){
        const int i=base+2*k,j=base+2*((k+1)%6);
        g.Cara(i,j,j+1);g.Cara(i,j+1,i+1);
    }
}
static V CentroFacetas(const Celula& c){return Elegir(c,V(-8.,7.,9.));}
static void MostrarFacetas(FAstraDibujo& e,const Celula& c){
    const V centro=CentroFacetas(c);
    // Conservar los tres lados de cada cara visible en el parche. Seleccionar
    // sólo por el punto medio dejaba aristas aisladas en su periferia.
    TSet<uint64> trazadas;
    trazadas.Reserve(420);
    for(int i=0;i+2<c.Caras.Num();i+=3){
        if(V::DistSquared(c.P[c.Caras[i]],centro)>31.36||
           V::DistSquared(c.P[c.Caras[i+1]],centro)>31.36||
           V::DistSquared(c.P[c.Caras[i+2]],centro)>31.36)continue;
        for(int j=0;j<3;++j){
            const int n=c.Caras[i+j],m=c.Caras[i+(j+1)%3];
            const uint64 clave=(uint64(FMath::Min(n,m))<<32)|uint64(FMath::Max(n,m));
            if(trazadas.Contains(clave))continue;
            trazadas.Add(clave);
            const V u=c.P[n]+.074*c.N[n],v=c.P[m]+.074*c.N[m];
            Trazo(e.Piel[0],u,v,.063,FColor(246,215,165,249));
        }
    }
}
static bool VerSeccion(const Toma& t){
    return (t.Paso==1&&t.J>=12)||(t.Paso==4&&t.J<=6)||(t.Paso==12&&t.J<=7)||
           (t.Paso==15&&t.J>=3&&t.J<=7);
}
template<class Funcion> static void PorSeccion(const Celula& c,double capa,const Funcion& visitar){
    for(int i=0;i+2<c.Caras.Num();i+=3){
        V puntos[3];int n=0;
        for(int j=0;j<3;++j){
            const V& a=c.P[c.Caras[i+j]];
            const V& b=c.P[c.Caras[i+(j+1)%3]];
            if((a.Y<capa)==(b.Y<capa))continue;
            puntos[n++]=FMath::Lerp(a,b,(capa-a.Y)/(b.Y-a.Y));
        }
        if(n==2&&V::DistSquared(puntos[0],puntos[1])>.00004)visitar(puntos[0],puntos[1]);
    }
}
static void MostrarSeccion(FAstraDibujo& e,const Celula& c,double capa,double radio){
    PorSeccion(c,capa,[&](V a,V b){
        Trazo(e.Piel[0],a,b,radio,FColor(237,249,255,249));
    });
}
static bool BordeMasCercano(const Celula& c,double capa,V punto,V& ancla){
    double mejor=1.e20;
    PorSeccion(c,capa,[&](V a,V b){
        const V d=b-a;
        const V pie=a+d*FMath::Clamp(((punto-a)|d)/d.SizeSquared(),0.,1.);
        const double distancia=V::DistSquared(pie,punto);
        if(distancia<mejor){mejor=distancia;ancla=pie;}
    });
    return mejor<1.e20;
}
static void CompletarModelo(FAstraDibujo& e,const M& m,const A& a){
    // Solo la pareja real de la 517, en sus coordenadas originales. El modo
    // manual Corte 3D sigue mostrando la intersección de la región elegida.
    if(Par517(m,a))Superficie(e,a.Mallas[0],0.,false);
    if(!HayGuia(m))return;
    const auto t=Leer(m);
    if(t.Caja3D)BordesCaja(e,a.Mallas[0]);
    if(t.Facetas)MostrarFacetas(e,a.Mallas[0]);
    if(m.Modo==0&&VerSeccion(t)){
        const double capa=.1*(a.N-1)-.2*m.Z;
        const double radio=.21-.108*t.Cerca;
        MostrarSeccion(e,a.Mallas[0],capa,radio);
        if(Par517(m,a))MostrarSeccion(e,a.Pred[2].Objeto,capa,radio*1.26);
    }
}
} // MicroGuia

void FAstraMicroscopio::Enmarcar(const FVector& eje,const FVector& der,const FVector& arr,
    double focal,double w,double h,double px,double py,double ancho,double alto,double aumento,
    FVector& centro,double& campo){
    using namespace MicroGuia;
    PuntoMicro=Q(-1.e5,-1.e5);
    if(!Datos||Datos->Mallas.IsEmpty()||focal<=0.||ancho<100.||alto<120.)return;
    const A& a=*Datos;const Celula& objeto=Modelo(*this,a);
    const Toma t=Leer(*this);
    const bool guiado=t.Paso>=0,par=Par517(*this,a);
    const Optica cam{eje,der,arr,(px-.5*w)/focal,(.5*h-py)/focal,focal,px,py};
    const double ax=FMath::Max(14.,ancho*.2025-22.),ay=FMath::Max(14.,.5*alto-109.);
    const double uso=guiado?t.Uso:Modo>0?.96:Vecindad?.76:.92;
    Ajuste limites(cam,ax,ay,uso);
    if(Modo==1||Modo==2){
        const double z=.1*(a.N-1)-.2*Z;
        for(double x:{-67.1,67.1})for(double y:{-67.1,67.1})limites.Vertice(V(x,z,y));
        if(Modo==1&&!Enfocar)limites.Puntos(objeto);
        if(Enfocar&&Modo==1){
            Ajuste local(cam,ax,ay,.86);local.Puntos(objeto);
            Pose ojo=local.Resolver();
            centro=ojo.Centro;campo=ojo.Distancia*alto/(focal*FMath::Max(.1,Ampliacion));
            return;
        }
    }else{
        limites.Puntos(objeto);
        if(par)limites.Puntos(a.Mallas[0]);
        if(t.Caja3D){
            const FBox caja=Limites(objeto);
            for(int i=0;i<8;++i)limites.Vertice(Esquina(caja,i));
        }
    }
    Pose ojo=limites.Resolver();
    if(guiado&&Modo==0&&t.AumentoMalla>.0001){
        // Mantener el punto seleccionado dentro del campo durante la entrada.
        // Al volver a la vista completa se recupera la misma cámara de partida.
        const V detalle=CentroFacetas(objeto);
        const double z=FMath::Pow(.32,t.AumentoMalla);
        ojo.Centro=detalle+(ojo.Centro-detalle)*(z*(1.-t.AumentoMalla));
        ojo.Distancia*=z;
    }
    if(par){
        // Conservar una franja de la 517 en el acercamiento. Interpolar dos
        // ajustes válidos para la 109 impide que el detalle salga de cuadro.
        const double f=guiado?t.Cerca:Enfocar?.86:.0;
        if(f>.0001){
            Ajuste local(cam,ax,ay,.79);local.Puntos(objeto);
            const Pose cerca=local.Resolver();
            ojo.Centro=FMath::Lerp(ojo.Centro,cerca.Centro,f);
            ojo.Distancia=FMath::Lerp(ojo.Distancia,cerca.Distancia,f);
        }
    }
    centro=ojo.Centro;
    ojo.Distancia/=FMath::Max(.1,Ampliacion);
    campo=ojo.Distancia*alto/focal;
    ojo.Distancia/=FMath::Max(.1,aumento);
    if(guiado&&!NoDisponible&&t.Marca3D[0]){
        const Celula& destino=par&&t.Color3D==Salmon?a.Mallas[0]:objeto;
        if(Modo==2){
            V ancla=V::ZeroVector;
            if(BordeMasCercano(destino,.1*(a.N-1)-.2*Z,t.Lugar,ancla))
                PuntoMicro=cam.Pantalla(ancla+V(0.,.27,0.),ojo);
        }else PuntoMicro=cam.Pantalla(Elegir(destino,t.Lugar),ojo);
    }
}

namespace MicroGuia {
static void Recuadro(P& p,double x,double y,double w,double h,uint32 c,double esp=1.5){
    p.Caja(x,y,w,esp,c);p.Caja(x,y+h-esp,w,esp,c);
    p.Caja(x,y,esp,h,c);p.Caja(x+w-esp,y,esp,h,c);
}
static void Senalar(P& p,double x,double y,double ancho,double alto,Q q,const TCHAR* texto,uint32 color,bool derecha=false){
    if(!texto[0]||q.X<x+7.||q.Y<y+7.||q.X>x+ancho-7.||q.Y>y+alto-7.)return;
    const double signo=derecha||q.X<x+ancho*.5?1.:-1.;
    const double w=FMath::Min(.452*ancho,p.Mide(texto,12.5,true)+24.);
    const double lx=FMath::Clamp(q.X+(derecha?51.:signo>0.?24.:-24.-w),x+4.,x+ancho-w-4.);
    const double ly=FMath::Clamp(q.Y+(q.Y>y+alto*.49?-54.:27.),y+3.,y+alto-31.);
    const Q base(signo>0.?lx:lx+w,ly+14.);
    const Q dir=(base-q).GetSafeNormal();
    p.Linea2(q.X+dir.X*11.,q.Y+dir.Y*11.,base.X,base.Y,Tinta,4.,.98f);
    p.Linea2(q.X+dir.X*11.,q.Y+dir.Y*11.,base.X,base.Y,color,1.8);
    // El marcador deja libre el punto, incluso al señalar una coincidencia mínima.
    for(double sx:{-1.,1.})for(double sy:{-1.,1.}){
        const double u=q.X+sx*9.,v=q.Y+sy*9.;
        p.Linea2(u,v,u-sx*6.,v,Tinta,4.5);p.Linea2(u,v,u,v-sy*6.,Tinta,4.5);
        p.Linea2(u,v,u-sx*6.,v,color,2.2);p.Linea2(u,v,u,v-sy*6.,color,2.2);
    }
    p.Caja(lx,ly,w,28.,Tinta,.96f);
    p.Caja(lx+(signo>0.?0.:w-3.),ly,3.,28.,color);
    p.Txt(lx+7.,ly+4.5,texto,12.5,Blanco,true,w-14.,1);
}
static void ModeloEnPantalla(P& p,const M& m,const A& a,const Toma& t,
    double x,double y,double ancho,double h){
    if(t.Paso>=0&&!m.NoDisponible)Senalar(p,x+6.,y+75.,ancho-12.,h-173.,m.PuntoMicro,t.Marca3D,t.Color3D,t.Paso==15&&t.J==6);
    if(Par517(m,a)){
        const double w=FMath::Min(292.,ancho-21.);
        p.Caja(x+10.,y+72.,w,28.,Tinta,.91f);
        p.Caja(x+24.,y+80.,10.,10.,Salmon);p.Txt(x+40.,y+76.,TEXT("Anotación"),11.6,Blanco,true,.41*w);
        p.Caja(x+14.+w*.45,y+80.,10.,10.,Violeta);p.Txt(x+30.+w*.45,y+76.,TEXT("Fragmento 109"),11.6,Blanco,true,w*.55-32.);
    }else if(t.Paso>=0&&t.Caja3D){
        const FBox b=Limites(a.Mallas[0]);
        p.Caja(x+10.,y+72.,229.,28.,Tinta,.92f);
        p.Txt(x+24.,y+76.,TEXT("Ancho en B  ·  ≈ ")+Num(b.GetSize().X,0)+TEXT(" µm"),11.7,Acua,true,201.);
    }
    if(m.Modo==0&&VerSeccion(t)&&ancho>505.){
        p.Caja(x+ancho-181.,y+13.,165.,33.,Tinta,.92f);
        p.Caja(x+ancho-167.,y+28.,22.,2.,Blanco);
        p.Txt(x+ancho-135.,y+19.,FString::Printf(TEXT("Plano %d"),m.Z+1),12.,Blanco,true,104.);
    }
}
static bool PuntoReal(const M& m,const A& a,const Toma& t,int& x,int& y){
    if(t.Clase==0)return true;
    if(!m.Contorno||a.Plano!=m.Z||a.Memoria.Num()!=L*L*3)return false;
    const uint8* id=a.Memoria.GetData()+2*L*L;
    const auto* pred=m.Tipo>0&&m.Tipo<5&&a.Pred[m.Tipo-1].Leida?&a.Pred[m.Tipo-1]:nullptr;
    int mejor=t.Radio*t.Radio+1;
    for(int v=FMath::Max(2,t.Y-t.Radio);v<=FMath::Min(L-3,t.Y+t.Radio);v++)
    for(int u=FMath::Max(2,t.X-t.Radio);u<=FMath::Min(L-3,t.X+t.Radio);u++){
        const int dist=(u-t.X)*(u-t.X)+(v-t.Y)*(v-t.Y);
        if(dist>=mejor)continue;
        const int i=v*L+u;
        const bool ref=id[i]==a.Resalte;
        const bool cal=pred&&pred->Dentro(a.X0+u,a.Y0+v,m.Z);
        const bool borde=ref&&(id[i-1]!=a.Resalte||id[i+1]!=a.Resalte||id[i-L]!=a.Resalte||id[i+L]!=a.Resalte);
        const bool ok=t.Clase==1?ref:t.Clase==2?ref&&!cal:t.Clase==3?cal&&!ref:t.Clase==4?ref&&cal:borde;
        if(ok){x=u;y=v;mejor=dist;if(!dist)return true;}
    }
    return mejor<=t.Radio*t.Radio;
}
struct Foto {
    double X,Y,Lado,Zoom;
    Q Pan;
    Foto(const Toma& t,double x,double y,double lado):X(x),Y(y),Lado(lado),Zoom(t.Zoom){
        const double margen=.5*lado*(Zoom-1.);
        Pan=Q(FMath::Clamp((335.5-t.U)*lado*Zoom/L,-margen,margen),
              FMath::Clamp((335.5-t.W)*lado*Zoom/L,-margen,margen));
    }
    Q Pixel(double u,double v)const{
        return Q(X+.5*Lado+(u-335.5)*Lado*Zoom/L,Y+.5*Lado+(v-335.5)*Lado*Zoom/L)+Pan;
    }
    int Regla()const{return Zoom>4.?5:Zoom>2.?10:20;}
    double Barra()const{return double(Regla())*Lado*Zoom/(Paso*L);}
};
static void DetallePixel(P& p,const A& a,const Toma& t,const Foto& im){
    if(a.Tintes.Num()!=L*L||a.Plano!=152)return;
    const bool grupo=t.Paso==5,vol=t.Paso==4&&t.J>=7;
    const double lado=FMath::Min(140.,im.Lado*.267);
    const double x=im.X+11.,y=im.Y+13.,s=lado/12.;
    // El bloque se registra en la retícula global. El campo A empieza en X=250,
    // por lo que usar múltiplos de cuatro dentro del recorte desplazaría la marca.
    const int u0=((a.X0+270)/4)*4-a.X0-4,v0=((a.Y0+192)/4)*4-a.Y0-4;
    const Q q=im.Pixel(u0+5.5,v0+5.5);
    const double ancho=FMath::Max(12.,12.*im.Lado/L);
    p.Linea2(x+lado,y+lado*.64,q.X-ancho*.5,q.Y,Tinta,3.6);
    p.Linea2(x+lado,y+lado*.64,q.X-ancho*.5,q.Y,Acua,1.6);
    Recuadro(p,q.X-ancho*.5,q.Y-ancho*.5,ancho,ancho,Acua);
    p.Caja(x-5.,y-5.,lado+10.,lado+37.,Tinta,.98f);
    if(!vol){
        for(int v=0;v<12;++v)for(int u=0;u<12;++u){
            const FColor c=a.Tintes[u0+u+(v+v0)*L];
            const uint32 rgb=(uint32(c.R)<<16)|(uint32(c.G)<<8)|uint32(c.B);
            p.Caja(x+u*s,y+v*s,s-.75,s-.75,rgb);
        }
        for(int i=0;i<=12;i++){
            p.Caja(x,y+i*s,lado,.8,Gris,.42f);
            p.Caja(x+i*s,y,.8,lado,Gris,.42f);
        }
        const double pos=grupo?4.:6.,n=grupo?4.:1.;
        Recuadro(p,x+pos*s,y+pos*s,n*s,n*s,Acua,2.3);
    }else{
        // Esquema geométrico aislado, sin simular señal de planos no leídos.
        const Q o(x+lado*.5,y+lado*.07),dx(.345*lado,.165*lado),dy(-.345*lado,.165*lado),dz(0.,.425*lado);
        const auto linea=[&](Q a0,Q b0,uint32 c){p.Linea2(a0.X,a0.Y,b0.X,b0.Y,c,2.3);};
        for(int i=0;i<2;i++){
            const Q a0=o+dz*double(i);
            linea(a0,a0+dx,i?Gris:Acua);linea(a0,a0+dy,i?Gris:Acua);
            linea(a0+dx,a0+dx+dy,Acua);linea(a0+dy,a0+dx+dy,Acua);
        }
        linea(o+dx,o+dx+dz,Blanco);linea(o+dy,o+dy+dz,Blanco);linea(o+dx+dy,o+dx+dy+dz,Blanco);
    }
    const TCHAR* titulo=grupo?TEXT("4 × 4 por plano"):vol?TEXT("Vóxel  ·  esquema"):TEXT("Píxel  ·  0,2 µm de lado");
    p.Txt(x,y+lado+4.,titulo,11.8,Blanco,true,lado,1);
}
static void Imagen(P& p,const M& m,A& a,const Toma& t,const Foto& im){
    p.Imagen(a.Pincel,im.X,im.Y,im.Lado,im.Lado,1.,im.Zoom,im.Pan);
    if(t.Paso<0||m.NoDisponible)return;
    if(t.Marca[0]){
        int u=t.X,v=t.Y;
        if(PuntoReal(m,a,t,u,v))Senalar(p,im.X,im.Y,im.Lado,im.Lado,im.Pixel(u,v),t.Marca,t.Color);
    }
    if(t.Dato==Fila::Perfil&&m.Contorno){
        for(int i=0;i<2;i++){
            Toma q=t;
            if(t.Paso==10)q.Punto(i?275:151,i?439:229,TEXT("517"),1,Ambar,42);
            else if(t.Paso==11)q.Punto(i?438:478,i?487:370,TEXT("517"),1,Ambar,18);
            else q.Punto(i?376:310,i?446:126,TEXT("315"),1,Ambar,26);
            int u=q.X,v=q.Y;
            if(PuntoReal(m,a,q,u,v))
                Senalar(p,im.X,im.Y,im.Lado,im.Lado,im.Pixel(u,v),q.Marca,q.Color);
        }
    }
    if((t.Paso==4&&t.J>=2&&t.J<=9)||(t.Paso==5&&t.J>=5&&t.J<=7))DetallePixel(p,a,t,im);
}
static void Resaltar(P& p,const Toma& t,double x,double ancho,double y,Fila fila){
    if(fila==Fila::Ninguna)return;
    const Fila f=t.Dato;
    const bool activo=fila==f||
        (f==Fila::Errores&&(fila==Fila::Comun||fila==Fila::Falta||fila==Fila::Sobra))||
        (f==Fila::Medidas&&(fila==Fila::Area||fila==Fila::Volumen))||
        (f==Fila::Par&&(fila==Fila::Referencia||fila==Fila::Estimada))||
        (f==Fila::Contraste&&(fila==Fila::Media||fila==Fila::Dice))||
        ((f==Fila::Restan||f==Fila::Umbral)&&fila==Fila::Detectadas);
    if(!activo)return;
    const uint32 color=fila==Fila::Falta?Naranja:fila==Fila::Sobra?Violeta:fila==Fila::Anotacion?Ambar:Acua;
    p.Caja(x-7.,y-3.,ancho+13.,23.,0x223D50,.96f);
    p.Caja(x-7.,y-3.,3.,23.,color);
}
static void FocoPlano(P& p,const Toma& t,const A& a,double iz,double yy,double lado,double xi,double barra,double longitud){
    if(t.Dato==Fila::Plano||t.Dato==Fila::PasoZ){
        const double x=t.Dato==Fila::Plano?iz:iz+lado*.5;
        p.Caja(x-3.,yy-3.,lado*.5+6.,24.,0x224059);
        p.Caja(x-3.,yy+21.,lado*.5+6.,2.,Acua);
    }
    if(t.Paso==15&&t.J>=3&&t.J<=7&&a.Pred[2].Leida&&a.Pred[2].Pred==109){
        // Rango real de ocupación en la pila. Los bits están agrupados en 4 × 4 × 4.
        const int desde=a.Pred[2].Desde,hasta=a.Pred[2].Hasta;
        if(desde>=0&&hasta>=desde){
            const double dx=longitud/FMath::Max(1,a.N-1);
            p.Caja(xi+dx*desde,barra+10.,FMath::Max(2.,dx*(hasta-desde)),4.,Violeta);
        }
    }
}

static FString Cuenta(int64 valor){
    FString s=FString::Printf(TEXT("%lld"),static_cast<long long>(valor));
    for(int n=s.Len()-3;n>0;n-=3)s=s.Left(n)+TEXT(" ")+s.Mid(n);
    return s;
}
static void Bloque(P& p,double x,double y,double ancho,const FString& titulo,const FString& cifra,
                   const FString& detalle,uint32 color=Acua){
    p.Txt(x,y,titulo,11.4,Gris,true,ancho);
    p.Txt(x,y+20.,cifra,15.,color,true,ancho);
    p.Parrafo(x,y+47.,ancho,detalle,11.5,Blanco,2);
}
static bool Comparativa(P& p,const A& a,double x,double y,double ancho,bool media){
    for(int n=0;n<3;n++)if(!a.Pred[n].Leida)return false;
    const TCHAR* metodos[]={TEXT("Clásico"),TEXT("Red 3D"),TEXT("Mixto")};
    int mejor=0;
    const auto valor=[&](int k){return double(media?a.Pred[k].Media:a.Pred[k].Dice);};
    for(int n=1;n<3;n++)if(valor(n)>valor(mejor))mejor=n;
    p.Txt(x,y,media?TEXT("DICE MEDIO DEL CAMPO"):TEXT("DICE DE LA CÉLULA"),10.7,Gris,true,ancho);
    for(int n=0;n<3;n++){
        const double yy=y+18.+n*19.,w=ancho*.47;
        const uint32 color=n==mejor?Acua:Azul;
        p.Txt(x,yy,metodos[n],11.1,Blanco,true,ancho*.267);
        p.Caja(x+ancho*.278,yy+6.,w,6.,0x223946);
        const double u=FMath::Clamp(valor(n),0.,1.);
        if(u>0.)p.Caja(x+ancho*.278,yy+6.,w*u,6.,color);
        p.Txt(x+ancho*.75,yy,Num(u,u>0.&&u<.0005?5:3),11.2,color,true,ancho*.25,2);
    }
    return true;
}
static bool DetalleCelula(P& p,const Toma& t,const A& a,const Estimacion& s,double x,double y,double w){
    if(t.Paso<0)return false;
    const int j=t.J;
    const int64 v=a.Voxeles,calc=s.Nvox,ambas=s.Coinciden,union3=v+calc-ambas;
    const int falta=a.Area-a.Ambas,sobra=a.AreaPred-a.Ambas;
    const FString plano=FString::Printf(TEXT("PLANO %d"),a.Plano+1);
    const auto relacion=[&](const FString& titulo,int64 num,int64 den,const FString& texto){
        if(!den)return;
        const double ratio=double(num)/double(den);
        p.Txt(x,y,titulo,11.4,Gris,true,w*.76);
        p.Txt(x+.76*w,y-1.,Num(100.*ratio,1)+TEXT(" %"),12.4,Acua,true,w*.24,2);
        p.Caja(x,y+25.,w,7.,0x284054);
        p.Caja(x,y+25.,w*FMath::Clamp(ratio,0.,1.),7.,Acua);
        p.Parrafo(x,y+40.,w,texto,11.7,Blanco,2);
    };
    if(t.Paso==5){
        if(j>=5&&j<=7){
            Bloque(p,x,y,w,TEXT("BLOQUE COMPLETO"),TEXT("4 × 4 × 4 muestras"),
                TEXT("Cada eje abarca 4 pasos de 0,2 µm. El lado mide 0,8 µm."));return true;
        }
        if(j==8||j==9){
            Bloque(p,x,y,w,plano+TEXT("   /   EN AMBAS"),Cuenta(a.Ambas)+TEXT(" píxeles"),
                TEXT("El turquesa identifica los puntos que comparten ambas máscaras."));return true;
        }
        if(j>=10&&j<=13){
            p.Txt(x,y,plano+TEXT("   /   PÍXELES"),11.3,Gris,true,w);
            p.Txt(x,y+19.,TEXT("Faltan ")+Cuenta(falta),12.7,Naranja,true,w*.5);
            p.Txt(x+w*.5,y+19.,TEXT("Sobran ")+Cuenta(sobra),12.7,Violeta,true,w*.5,2);
            p.Parrafo(x,y+44.,w,j==13?TEXT("Diferencia entre áreas en píxeles  ·  ")+Cuenta(FMath::Abs(falta-sobra)):
                TEXT("Se comparan los mismos puntos del plano 153."),11.9,Blanco,2);
            return true;
        }
        if(j>=15&&j<=18){
            Bloque(p,x,y,w,TEXT("DICE   /   TODA LA PILA"),
                TEXT("2 × ")+Cuenta(ambas)+TEXT(" / ")+Cuenta(v+calc),
                TEXT("El denominador suma los vóxeles de la referencia y del cálculo."));return true;
        }
    }
    if((t.Paso==6&&j>=12&&j<=16)||(t.Paso==13&&j>=13&&j<=16)){
        relacion(TEXT("INTERSECCIÓN / UNIÓN"),ambas,union3,
            2*ambas>=union3?TEXT("Esta pareja supera la mitad de la unión."):
                            TEXT("Esta pareja no alcanza la mitad de la unión."));return true;
    }
    if(t.Paso==7){
        if(j>=4&&j<=6)return Comparativa(p,a,x,y,w,false);
        if(j>=10&&j<=13){
            const TCHAR* frases[]={TEXT("Se buscan parejas en todo el campo al mismo tiempo."),
                TEXT("Cada región se puede asignar a lo sumo a una referencia."),
                TEXT("Para cada pareja se divide la intersección por la unión."),
                TEXT("Se eligen las parejas con la mayor suma de esos cocientes.")};
            p.Parrafo(x,y,w,frases[j-10],12.4,Blanco,4);return true;
        }
        if(j>=14&&j<=17)return Comparativa(p,a,x,y,w,true);
    }
    if(t.Paso==13&&j<=2){
        relacion(plano+TEXT("  /  COBERTURA"),a.Ambas,a.Area,TEXT("Fracción del perfil anotado que también aparece en la región calculada."));return true;
    }
    if(t.Paso==13&&j>=8&&j<=11){
        relacion(TEXT("CÁLCULO   /   TODA LA PILA"),ambas,calc,TEXT("Fracción del volumen calculado que pertenece a la célula anotada."));return true;
    }
    if(t.Paso==14&&!s.Pred){
        if(j==11||j==12){
            Bloque(p,x,y,w,plano+TEXT("   /   SIN PAREJA"),Cuenta(a.Area)+TEXT(" píxeles anotados"),
                TEXT("En esta comparación no hay otra máscara asignada a la 517."),Naranja);
        }else{
            const TCHAR* texto=j<4?TEXT("La anotación se conserva. La 517 no tiene una estimación individual."):
                j<8?TEXT("Varias regiones incluyen puntos de la 517. También abarcan partes de sus vecinas."):
                j<11?TEXT("El cálculo asignó esas regiones a otras referencias del campo. No se reutilizan."):
                TEXT("La referencia sin pareja aporta un cero al promedio de Dice del campo.");
            p.Parrafo(x,y,w,texto,12.4,Blanco,4);
        }
        return true;
    }
    if(t.Paso==15&&s.Pred==109){
        if(j<=6){
            const bool aqui=a.AreaPred!=0;
            Bloque(p,x,y,w,plano+TEXT("   /   FRAGMENTO 109"),
                aqui?Cuenta(a.AreaPred)+TEXT(" píxeles"):FString(TEXT("Fuera del corte")),
                aqui?(a.Ambas?TEXT("El plano incluye puntos compartidos."):TEXT("Los perfiles no comparten puntos en este corte.")):
                TEXT("La región existe a otra profundidad en la misma pila."),aqui?Violeta:Blanco);
            return true;
        }
        if(j==7){
            Bloque(p,x,y,w,plano+TEXT("   /   EN AMBAS"),Cuenta(a.Ambas)+TEXT(" píxeles"),
                TEXT("En toda la pila se comparten ")+Cuenta(ambas)+TEXT(" vóxeles."));return true;
        }
        if(j==8||j==9){
            Bloque(p,x,y,w,TEXT("PILA COMPLETA   /   VÓXELES"),Cuenta(v)+TEXT(" en la referencia"),
                Cuenta(ambas)+TEXT(" compartidos con los ")+Cuenta(calc)+TEXT(" del fragmento."));return true;
        }
        if(j==13||j==20)return Comparativa(p,a,x,y,w,true);
        if(j>=14&&j<=19){
            const bool impares=j==15||j==17;
            if(impares){
                Bloque(p,x,y,w,TEXT("REGIONES CALCULADAS"),Cuenta(s.FP)+TEXT(" sin emparejar"),
                    TEXT("Se incluyen las predicciones pequeñas sin detección válida."),Violeta);
            }else if(j>=18){
                Bloque(p,x,y,w,TEXT("REFERENCIAS SIN DETECTAR"),
                    Cuenta(s.Casos)+TEXT(" − ")+Cuenta(s.VP)+(j>18?TEXT(" = ")+Cuenta(s.Casos-s.VP):FString(TEXT(" = ?"))),
                    TEXT("Al total de referencias se restan las detectadas."),Ambar);
            }else{
                Bloque(p,x,y,w,TEXT("REFERENCIAS DEL CAMPO B"),Cuenta(s.VP)+TEXT(" de ")+Cuenta(s.Casos),
                    TEXT("La condición de al menos 5 pL corresponde a las referencias."));
            }
            return true;
        }
        p.Parrafo(x,y,w,TEXT("La estimación mide el fragmento 109. Casi no coincide con la célula 517."),12.4,Blanco,4);
        return true;
    }
    return false;
}
static bool DetalleCampo(P& p,const Toma& t,const Estimacion& s,double x,double y,double w){
    if(t.Paso<0)return false;
    const int j=t.J;
    if(t.Paso==7&&j>=7&&j<=18){
        const TCHAR* msg=j<=9?TEXT("Se incluyen referencias de 5 pL o más, también las que tocan el límite de la muestra."):
            j<=13?TEXT("La comparación de formas asigna parejas. El recuento de detecciones usa un mínimo de coincidencia."):
            j<=17?TEXT("El promedio incluye un cero por cada referencia que queda sin pareja."):
            TEXT("Campo de ajuste. Se mantienen las reglas para comprobarlas con la siguiente muestra.");
        p.Parrafo(x,y,w,msg,12.1,Blanco,4);return true;
    }
    if(t.Paso==15&&j>=12&&j<=21&&s.Casos>0){
        const bool contar=j==15||j==17;
        if(contar){
            p.Txt(x,y,TEXT("PREDICCIONES SIN DETECCIÓN"),11.4,Violeta,true,w);
            p.Parrafo(x,y+23.,w,TEXT("La fila «Sin emparejar» cuenta regiones calculadas. Las referencias omitidas se cuentan aparte."),11.9,Gris,4);
        }else{
            const double aciertos=FMath::Clamp(double(s.VP)/s.Casos,0.,1.)*w;
            p.Txt(x,y,TEXT("REFERENCIAS   /   ≥ 5 pL"),11.2,Blanco,true,w);
            p.Caja(x,y+23.,w,9.,0x6B5136);
            p.Caja(x,y+23.,aciertos,9.,Acua);
            p.Txt(x,y+40.,Cuenta(s.VP)+TEXT(" detectadas"),11.9,Acua,true,w*.49);
            const FString resto=j>=19?Cuenta(s.Casos-s.VP)+TEXT(" sin detectar"):FString(TEXT("Sin detectar"));
            p.Txt(x+.49*w,y+40.,resto,11.9,Ambar,true,w*.51,2);
            p.Parrafo(x,y+64.,w,TEXT("Detección si la intersección cubre al menos la mitad de la unión."),11.3,Gris,3);
        }
        return true;
    }
    return false;
}
static bool DetalleMedida(P& p,const Toma& t,const A& a,double x,double y,double w){
    const int j=t.J;
    if(t.Paso!=4&&t.Paso!=12)return false;
    const double area=a.Area*Paso*Paso;
    const FString plano=FString::Printf(TEXT("PLANO %d"),a.Plano+1);
    if(t.Paso==4){
        if(j<7)Bloque(p,x,y,w,plano+TEXT("   /   PÍXELES ANOTADOS"),
            Cuenta(a.Area)+TEXT(" × 0,04 µm²"),TEXT("Área del perfil  ·  ")+Num(area,2)+TEXT(" µm²"));
        else if(j<10)Bloque(p,x,y,w,TEXT("UN VÓXEL"),TEXT("0,2 µm por lado"),
            TEXT("Volumen  ·  0,008 µm³"));
        else Bloque(p,x,y,w,TEXT("TODOS LOS PLANOS"),Cuenta(a.Voxeles)+TEXT(" vóxeles"),
            Num(a.Voxeles*.008,0)+TEXT(" µm³ equivalen a ")+Num(a.Voxeles/125000.,3)+TEXT(" pL."));
    }else{
        if(j<7)Bloque(p,x,y,w,plano+TEXT("   /   APORTE AL VOLUMEN"),
            Num(area,2)+TEXT(" µm² × 0,2 µm"),
            Num(area*Paso,2)+TEXT(" µm³, unos ")+Num(area*Paso/1000.,3)+TEXT(" pL."));
        else Bloque(p,x,y,w,TEXT("REFERENCIA COMPLETA"),Cuenta(a.Voxeles)+TEXT(" vóxeles"),
            TEXT("El volumen suma los aportes de los ")+Cuenta(a.N)+TEXT(" planos."));
    }
    return true;
}
} // MicroGuia
