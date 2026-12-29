#include "AstraHematologia.h"
#include "AstraReto.h"
#include "AstraDifraccion.h"

namespace AstraPlanoSangre {
using L=FAstraProteinas;
using D=FAstraHematologia;
using P=FAstraPintor;
using F=L::FCuadro;
using V=FVector2D;
constexpr uint32 Verde=0x68E1CB,Azul=0x88C2FE,Rosa=0xFF9691,Oro=0xF4C588,Blanco=0xE8F2F5,Gris=0xA7BCCD;
static constexpr uint32 Fondo=0x0C1B28,Suave=0x203646,Tinta=0x122534;
static void Anillo(P& p,V o,double r,uint32 C,double Grosor=2.,int M=80){
    V prev=o+V(r,0);
    for(int i=1;i<=M;i++){
        double a=i*2.*UE_DOUBLE_PI/M;
        V v=o+V(r*FMath::Cos(a),r*FMath::Sin(a));
        p.Linea2(prev.X,prev.Y,v.X,v.Y,C,Grosor);
        prev=v;
    }
}
static void Punto(P& p,V o,double r,uint32 C){
    p.Linea2(o.X-r*.03,o.Y,o.X+r*.03,o.Y,C,r*1.4);
    Anillo(p,o,r*.53,C,r,20);
}
static void Cota(P& p,V a,V b,uint32 color,double U=1.){
    V N=(b-a).GetSafeNormal();
    V K=V(N.Y,-N.X)*8.;
    for(int i=0;i<2;i++){
        const double ancho=i?2.4:5.;
        const uint32 col=i?color:0x091421;
        p.Linea2(a.X,a.Y,b.X,b.Y,col,ancho);
        for(V o:{a,b})p.Linea2(o.X-K.X,o.Y-K.Y,o.X+K.X,o.Y+K.Y,col,ancho);
    }
}
static void Etiqueta(P& p,V en,const FString& t,uint32 Color,int dir){
    const double w=FMath::Max(88.,p.Mide(t,13.,true)+27.),x=dir<0?en.X-w:en.X;
    p.Caja(x,en.Y-16.,w,32.,0x0D1B25,.96f);p.Txt(x+7.,en.Y-11.,t,13,Color,true,w-14.,1);
}
static FString Tramo(double n){
    if(n<.88)return TEXT("Cuerpo");
    if(n<1.95)return TEXT("Pantorrilla");
    if(n<2.45)return TEXT("Sóleo izquierdo");
    if(n<3.12)return TEXT("Fascículo");
    if(n<4.06)return TEXT("Fibras musculares");
    if(n<5.47)return TEXT("Capilar");
    if(n<6.19)return TEXT("Microcirculación");
    if(n<6.71)return TEXT("Eritrocito");
    if(n<7.64)return TEXT("Interior de la célula");
    if(n<8.76)return TEXT("Hemoglobina");
    if(n<9.56)return TEXT("Dos moléculas");
    if(n<10.62)return TEXT("Contacto lateral");
    return TEXT("Aminoácido");
}
static FString Contorno(double S){
    return S>0.?L::Num(S,1)+TEXT(" σ"):FString(TEXT("Apagado"));
}
static double Palanca(double S){
    constexpr double V0[]={0.,.7,1.,1.3,1.6,2.,2.5};
    for(int i=0;i<7;i++)if(FMath::Abs(S-V0[i])<.01)return i/6.;
    return 0.;
}
}
void FAstraHematologia::Panel(L& Guia,P& p){
    using namespace AstraPlanoSangre;
    const auto& B=Guia.Panel;const auto& K=Guia.PasoActual();
    const double x=B.X+25.,y=B.Y+93.,w=B.W-50.,t=B.Y+B.H;
    const double n=F.Nivel;
    const bool Video=p.A.Grabador.IsValid();
    p.Linea2(x,y,x+w,y,p.Linea);
    auto Dato=[&](int j,const FString& nombre,const FString& valor,uint32 col){
        double yy=y+14+j*67;
        p.Txt(x,yy,nombre,11.5,Gris,false,w);
        p.Txt(x,yy+22,valor,17.5,col,true,w);
    };
    if(TresD(Guia)){
        Dato(0,TEXT("ESCALA ACTUAL"),Tramo(n),Verde);
        FString Mensaje;
        if(n<8.){
            Dato(1,TEXT("LECTURA"),n<2.05?TEXT("Atlas de superficie"):TEXT("Representación didáctica"),Blanco);
            if(n>1.30&&n<1.97)Mensaje=TEXT("Seguí la sangre desde la arteria hasta el sóleo. La rama fina y el retorno se ilustran sobre el atlas. La abertura es un corte virtual.");
            else if(n<2.05)Mensaje=TEXT("Vista posterior. La ventana de acceso permite seguir el vaso hacia el sóleo profundo de la pantorrilla izquierda.");
            else if(n<5.35)Mensaje=TEXT("El modelo local conserva la región elegida. El calibre de los vasos finos y los tamaños celulares se amplían al cambiar de escala.");
            else if(n<6.42)Mensaje=TEXT("Una vénula recoge sangre del lecho capilar. El grado de adhesión de las células y la velocidad ilustran situaciones posibles.");
            else if(F.Carga>.36)Mensaje=TEXT("Moléculas ampliadas y menos numerosas. Se destaca un par de hileras. La fibra clásica reúne siete pares.");
            else Mensaje=TEXT("La hemoglobina está disuelta en el interior del glóbulo rojo. El corte permite ver una fracción de las moléculas, ampliadas para reconocerlas.");
        }else{
            Dato(1,F.Control?TEXT("MODELO DE CONTROL  ·  HEMOGLOBINA A"):TEXT("HEMOGLOBINA S  ·  DESOXIGENADA"),
                       F.Control?TEXT("2DN2   /   1,25 Å"):TEXT("2HBS   /   2,05 Å"),Blanco);
            if(!Guia.Manual&&!Guia.Ajuste&&(K.Id==TEXT("pregunta")||K.Id==TEXT("difraccion")||K.Id==TEXT("reflejos")||K.Id==TEXT("fase"))){
                Mensaje=Video?TEXT("Sección calculada con datos publicados del cristal. La posición de un punto en la red corresponde a una familia de planos."):
                    TEXT("Seguí los puntos del registro. Girá o acercá para recuperar el modelo 3D. Con Centrar volvés al registro.");
            }else if(n<8.26)Mensaje=TEXT("Cuatro piezas de color marcan las dos cadenas alfa y dos beta. Al acercarte aparecen las cintas del modelo atómico.");
            else if(n<8.73)Mensaje=TEXT("Dos cadenas alfa y dos beta. Los giros de las cintas siguen los carbonos alfa y la orientación del esqueleto de cada cadena.");
            else if(n<9.87)Mensaje=TEXT("En el cristal hay dos grupos de cuatro cadenas. El contacto lateral une las regiones de las cadenas B y H de grupos distintos.");
            else if(F.Medir)Mensaje=F.Medir==85?TEXT("Val 6  ·  CG2   a   Phe 85  ·  CE1\nDistancia en el modelo    3,95 Å"):TEXT("Val 6  ·  CG2   a   Leu 88  ·  CD1\nDistancia en el modelo    4,18 Å");
            else if(F.Control)Mensaje=TEXT("Glu 6 de la cadena D. Vista alineada con 16 carbonos alfa. Desviación cuadrática media de 0,37 Å.");
            else if(K.Id==TEXT("correlacion")&&!Guia.Ajuste)Mensaje=TEXT("Val 6  ·  Cadena H\nCorrelación local de densidad del residuo, RSCC 0,952.");
            else if(F.Densidad>0.)Mensaje=TEXT("Mapa ponderado en azul, recortado alrededor de los residuos. Sigma es la desviación estándar de los valores de toda la celda.");
            else Mensaje=n>10.6?TEXT("Val 6 de la cadena H. Carbonos en amarillo, oxígeno en rojo y nitrógeno en azul. Se omiten los hidrógenos."):
                    TEXT("Cadena H   ·   valina 6\nCadena B   ·   fenilalanina 85 y leucina 88 de la molécula vecina.");
        }
        p.Parrafo(x,y+151.,w,Mensaje,12.8,Gris,4);
        if(!Video){
            const double Y0=t-245.,W0=(w-12.)/3.;
            if(n>=9.82){
                p.Boton(x,Y0,W0,31,TEXT("Hb A"),TEXT("pr.hb.glu"),F.Control,11.3);
                p.Boton(x+W0+6.,Y0,W0,31,TEXT("Hb S"),TEXT("pr.hb.val"),!F.Control&&n>10.63,11.3,Oro);
                p.Boton(x+2.*W0+12.,Y0,W0,31,TEXT("Contacto"),TEXT("pr.hb.contacto"),n<=10.63,11.3);
                if(n<=10.63){
                    p.Boton(x,Y0+37,(w-7)*.5,29,TEXT("Medir a Phe 85"),TEXT("pr.hb.85"),F.Medir==85,10.8,Verde);
                    p.Boton(x+(w+7)*.5,Y0+37,(w-7)*.5,29,TEXT("Medir a Leu 88"),TEXT("pr.hb.88"),F.Medir==88,10.8,Azul);
                }
            }else{
                p.Boton(x,Y0+12,W0,34,TEXT("Frotis"),TEXT("pr.hb.salto.frotis"),false,11);
                p.Boton(x+W0+6,Y0+12,W0,34,TEXT("Cristal"),TEXT("pr.hb.salto.helices"),false,11);
                p.Boton(x+2.*W0+12,Y0+12,W0,34,TEXT("Fármaco"),TEXT("pr.hb.salto.medula"),false,11,Oro);
            }
        }
        if(n>=9.82)Guia.Regular(p,0,TEXT("Contorno de densidad"),Contorno(F.Densidad),Palanca(F.Densidad),TEXT("hb.mapa"),Azul);
        else if(n>=5.52&&n<6.29)Guia.Regular(p,0,TEXT("Adhesión ilustrativa"),F.Oclusion<.36?TEXT("Menor"):F.Oclusion<.72?TEXT("Media"):TEXT("Mayor"),F.Oclusion,TEXT("hb.adhesion"),Rosa);
        else if(n>=6.29&&n<7.83)Guia.Regular(p,0,TEXT("Formación de fibras"),F.Carga<.36?TEXT("Menor"):F.Carga<.72?TEXT("Media"):TEXT("Mayor"),F.Carga,TEXT("hb.carga"),Oro);
        Guia.Regular(p,1,TEXT("Del cuerpo al residuo"),FString(),n/11.,TEXT("hb.nivel"),Verde);
    }else if(K.Modo==TEXT("tiempo")){
        const bool Sale=F.Transito<F.Demora;
        Dato(0,TEXT("QUÉ SUCEDE PRIMERO"),FMath::Abs(F.Transito-F.Demora)<.01?TEXT("Coinciden"):Sale?TEXT("Sale de la región"):TEXT("Empieza a formar fibras"),Sale?Verde:Oro);
        Dato(1,TEXT("TIEMPO"),TEXT("Escala relativa"),Blanco);
        p.Parrafo(x,y+159,w,TEXT("Compará dos duraciones. Los controles son cualitativos. No predicen la evolución de una célula o de un paciente."),13.,Gris,4);
        Guia.Regular(p,0,TEXT("Tiempo de tránsito"),F.Transito<.45?TEXT("Más corto"):TEXT("Más largo"),(F.Transito-.14)/.72,TEXT("hb.transito"),Verde);
        Guia.Regular(p,1,TEXT("Espera de las fibras"),F.Demora<.45?TEXT("Más corta"):TEXT("Más larga"),(F.Demora-.14)/.72,TEXT("hb.demora"),Oro);
    }
}


void FAstraHematologia::Imagen(L& Guia,P& p){
    using namespace AstraPlanoSangre;
    using namespace AstraDatos;
    const auto& C=Guia.Lienzo;
    const auto& K=Guia.PasoActual();const auto& O=K.Datos;
    const bool SinSolucion=Guia.Ejercicio&&Guia.Ejercicio->Opcion<0;
    const auto& Rect=O->GetArrayField(TEXT("recorte"));
    double rx=Rect[0]->AsNumber(),ry=Rect[1]->AsNumber(),rw=Rect[2]->AsNumber(),rh=Rect[3]->AsNumber();
    if(Guia.Frase>0&&Fases[Guia.Frase-1].Imagen==F.Imagen&&!Libre){
        const auto& B=Guia.Etapas[Guia.Frase-1].Datos->GetArrayField(TEXT("recorte"));
        const double t=FMath::SmoothStep(0.,1.,Guia.Fase/.34);
        rx=FMath::Lerp(B[0]->AsNumber(),rx,t);ry=FMath::Lerp(B[1]->AsNumber(),ry,t);
        rw=FMath::Lerp(B[2]->AsNumber(),rw,t);rh=FMath::Lerp(B[3]->AsNumber(),rh,t);
    }
    double x0=0.,y0=0.,s=0.;
    Guia.AlinearImagen(p,F.Imagen,C.X+21,C.Y+14,C.W-42,C.H-61,rx,ry,rw,rh,x0,y0,s);
    p.Txt(C.X+18,C.Y+C.H-33,Cadena(O,TEXT("credito"))+TEXT("  ·  Anotaciones de Astra"),10.6,Gris,false,C.W-36,1);
    if(s<=0.){
        p.Txt(C.X+30,C.CY(),TEXT("La figura no está disponible"),17,Rosa);
        return;
    }
    const auto& M=O->GetArrayField(TEXT("marca"));
    int R=int(Numero(O,TEXT("regla")));
    if(M.Num()==4){
        FVector2D Marca(x0+s*M[0]->AsNumber(),y0+s*M[1]->AsNumber());
        const double r=s*M[2]->AsNumber();
        const bool Iz=Marca.X>C.CX();
        const double dx=Iz?1.:-1.;
        double X0=Marca.X+dx*(r+56.);
        const FString TextoMarca=SinSolucion&&K.Id==TEXT("flim") ? FString(TEXT("Campo en color")) : M[3]->AsString();
        const double w=FMath::Max(92.,p.Mide(TextoMarca,13.,true)+33.);
        X0=FMath::Clamp(X0,C.X+21.+(Iz?0.:w),C.X+C.W-21.-(Iz?w:0.));
        const double Y0=FMath::Clamp(Marca.Y-r*.75,C.Y+30.,C.Y+C.H-83.);
        const auto Hacia=(FVector2D(X0,Y0)-Marca).GetSafeNormal();
        for(int t=0;t<2;t++){
            double ancho=t?2.3:5.;uint32 color=t?Oro:0x092439;
            Anillo(p,Marca,r,color,ancho);
            p.Linea2(Marca.X+r*Hacia.X,Marca.Y+r*Hacia.Y,X0,Y0,color,ancho);
        }
        Etiqueta(p,{X0,Y0},TextoMarca,Oro,Iz?1:-1);
    }
    if(R){
        const auto Reg=Pruebas->GetObjectField(TEXT("regla"));
        auto Pt=[&](double x,double y){return FVector2D(x0+s*x,y0+s*y);};
        auto Marca=[&](const TCHAR* campo){
            const auto& V0=Reg->GetArrayField(campo);
            return Pt(V0[0]->AsNumber(),V0[1]->AsNumber());
        };
        FVector2D A0=Marca(TEXT("barra")),B=A0+FVector2D(s*Numero(Reg,TEXT("longitud")),0.);
        Cota(p,A0,B,Oro);
        if(R==2){
            const auto j=Marca(TEXT("origen")),b=j+FVector2D(0.,F.Transito*s);
            Cota(p,j,b,Verde);
            const double nX=FMath::Max(C.X+148.,j.X-73.),nY=(j.Y+b.Y)*.5;
            p.Linea2(j.X,nY,nX,nY,Verde,2.);
            Etiqueta(p,{nX,nY},SinSolucion ? L::Num(F.Transito,0)+TEXT(" px") : L::Num(F.Transito*5./167.,1)+TEXT(" µm"),Verde,-1);
        }
    }
    FString Etiq,Detalle,Detalle2,Valor,Valor2;
    if(K.Id==TEXT("herrick")||K.Id==TEXT("detalle")||K.Id==TEXT("hoz")){
        Etiq=TEXT("DOCUMENTO");Valor=TEXT("Chicago  ·  1910");Detalle=TEXT("FORMA");Valor2=TEXT("Eritrocitos alargados");
        Detalle2=TEXT("La lámina conserva la descripción visual de un caso. La causa molecular se estudió décadas después.");
    }else if(R>0){
        Etiq=TEXT("CALIBRACIÓN LOCAL");Valor=TEXT("167 px   =   5 µm");Detalle=TEXT("LONGITUD EN EL PLANO");
        Valor2=R>1?L::Num(F.Transito,0)+TEXT(" × 5 / 167  ≈  ")+L::Num(F.Transito*5./167.,1)+TEXT(" µm"):TEXT("1 µm  ≈  33,4 píxeles");
        Detalle2=TEXT("Los extremos verdes se miden en píxeles de la figura publicada. El segmento puede no pasar por el centro de la célula.");
        if(R==1)Detalle2=TEXT("Empezá por la escala de este mismo campo. Usá siempre las dos longitudes medidas con el mismo aumento.");
    }else if(K.Id==TEXT("antes")||K.Id==TEXT("despues")||K.Id==TEXT("donante")||K.Id==TEXT("distintas")){
        Etiq=TEXT("MUESTRA IZQUIERDA");Valor=TEXT("24 horas de vida");
        Detalle=TEXT("MUESTRA DERECHA");Valor2=TEXT("Día 21  ·  tras transfusión");
        Detalle2=TEXT("Las dos muestras son del mismo recién nacido. El registro de la derecha se obtuvo cinco días después de la transfusión.");
    }else if(F.Imagen.Contains(TEXT("IJNS-04"))){
        Etiq=TEXT("EJE HORIZONTAL");Valor=TEXT("Tiempo  ·  min");Detalle=TEXT("EJE VERTICAL");Valor2=TEXT("Respuesta  ·  V");
        Detalle2=TEXT("En este equipo, la muestra neonatal presenta las señales F, A y S. Los tiempos de retención dependen del método.");
    }else{
        Etiq=TEXT("FROTIS");Valor=K.Id==TEXT("referencia")?TEXT("Muestra de control"):TEXT("Muestra con Hb SS");
        Detalle=TEXT("QUÉ SE OBSERVA");Valor2=rw>780.?TEXT("Intensidad y tiempo"):TEXT("Intensidad de la señal");
        Detalle2=rw>780.?TEXT("El seudocolor codifica el tiempo de fluorescencia. Compará las dos imágenes de la misma zona."):TEXT("Los bordes delimitan células de la muestra. El contorno de un eritrocito aislado no determina qué variantes de hemoglobina contiene.");
    }
    Guia.Ficha(p,Etiq,Valor,Detalle,Valor2,Detalle2);
    if(R==2)Guia.Regular(p,1,TEXT("Segmento vertical"),L::Num(F.Transito,0)+TEXT(" px"),F.Transito/300.,TEXT("hb.regla"),Verde);
}
void FAstraHematologia::Demora(L& Guia,P& p){
    using namespace AstraPlanoSangre;
    const auto& C=Guia.Lienzo;
    const double x=C.X+66.,w0=C.W-132.,y=C.Y+57.,h=C.H-107.;
    p.Txt(x,y,TEXT("Una célula en una región con poco oxígeno"),21,Blanco,true,w0);
    double u=FMath::Min(1.,Instante*1.55);
    if(Libre)u=1.;
    for(int j=0;j<2;j++){
        double a=j?F.Demora:F.Transito,py=y+h*(.31+j*.29);
        uint32 color=j?Oro:Verde;
        p.Txt(x,py-55,j?TEXT("Demora hasta las primeras fibras"):TEXT("Tránsito por la región"),14.4,color,true,w0);
        p.Caja(x,py-12.,w0,24.,Suave);
        p.Caja(x,py-12.,w0*FMath::Min(a,u),24.,color);
        p.Linea2(x+a*w0,py-25,x+a*w0,py+25,Blanco,2.);
        if(j==0&&u<a){
            double x1=x+w0*u;Punto(p,{x1,py},15.,0xE45552);Punto(p,{x1,py},8.,0x90222F);
        }
        if(j&&u>=a){
            for(int n=0;n<3;n++)p.Linea2(x+a*w0+8.,py-5.+n*5.,x+a*w0+43.,py-9.+n*5.,Oro,2.6);
        }
        if(u>=a)p.Txt(x+w0*a-85,py+25,j?TEXT("Inicio de fibras"):TEXT("Salida"),12.1,color,true,170,1);
    }
    const double py=y+h*.83;
    if(u<1.)p.Linea2(x+w0*u,y+h*.245,x+w0*u,y+h*.71,Blanco,1.7,.78f);
    p.Linea2(x,py,x+w0,py,Gris,1.6);p.Linea2(x+w0,py,x+w0-10,py-6.,Gris,1.6);p.Linea2(x+w0,py,x+w0-10,py+6.,Gris,1.6);
    p.Txt(x,py+15,TEXT("Entrada"),12.,Gris,false,120);
    p.Txt(x+w0-303.,py+15,TEXT("Tiempo relativo"),12.,Gris,false,303.,2);
    Panel(Guia,p);
}

void FAstraHematologia::Respuesta(L& Guia,P& p){
    using namespace AstraPlanoSangre;
    using namespace AstraDatos;
    const auto& C=Guia.Lienzo;
    const auto& M=Guia.PasoActual();
    const auto T=Pruebas->GetObjectField(TEXT("msh"));
    const int I=int(Numero(M.Datos,TEXT("fase")));
    const auto& R=T->GetArrayField(TEXT("series"));
    double x=C.X+46.,w=C.W-92.,y=C.Y+41.,h=C.H-78.;
    const double u=FMath::SmoothStep(.04,.51,Guia.Fase);
    p.Txt(x,y,TEXT("Crisis de dolor en adultos con anemia falciforme"),19.4,Blanco,true,w);
    p.Txt(x,y+40.,TEXT("Ensayo MSH   /   Charache y colaboradores   /   1995"),12.4,Gris,false,w);
    if(I<=2){
        p.Caja(x+w*.30,y+h*.195,w*.40,102.,Suave);
        p.Txt(x+w*.30,y+h*.195+10,L::Num(Numero(T,TEXT("n")),0)+TEXT(" participantes"),22,Blanco,true,w*.4,1);
        p.Txt(x+w*.30,y+h*.195+55,TEXT("3 o más crisis al año"),13.,Gris,false,w*.4,1);
        if(I>=1){
            const double B=y+h*.55;
            p.Linea2(x+w*.5,y+h*.195+102,x+w*.5,B,Gris,1.5);
            p.Linea2(x+w*.24,B,x+w*.76,B,Gris,1.5);
            p.Txt(x+w*.50+17.,B-36.,TEXT("Asignación al azar"),11.7,Gris,false,w*.43);
            for(int j=0;j<2;j++){
                const double X=x+w*(.24+j*.52);
                auto g=R[j]->AsObject();
                p.Linea2(X,B,X,y+h*.64,Gris,1.5);
                p.Caja(X-w*.22,y+h*.64,w*.44,h*.235,Tinta);
                p.Caja(X-w*.22,y+h*.64,w*.44,3.,j?Oro:Verde);
                p.Txt(X-w*.20,y+h*.64+16.,Cadena(g,TEXT("nombre")),17,j?Oro:Verde,true,w*.4,1);
                if(I==2)p.Txt(X-w*.20,y+h*.64+60.,L::Num(Numero(g,TEXT("n")),0)+TEXT(" participantes"),13.4,Blanco,false,w*.4,1);
            }
        }
        p.Txt(x,y+h-20,TEXT("Seguimiento medio   ·   21 meses"),12,Gris,false,w,1);
    }else{
        const double ini=x+161.,longitud=w-191.,eje=y+h*.741;
        auto punto=[&](double r){return ini+longitud*r/12.;};
        for(int k=0;k<=12;k+=2){
            const double xp=punto(k);
            p.Linea2(xp,y+h*.205,xp,eje,k?Suave:Gris,1.4);
            p.Txt(xp-24,eje+12,L::Num(k,0),12.3,Gris,false,48,1);
        }
        p.Linea2(ini,eje,ini+longitud,eje,Gris,1.8);
        p.Txt(ini,eje+43,TEXT("Crisis por persona y año"),13,Blanco,true,longitud,1);
        for(int j=0;j<2;j++){
            const auto z=R[j]->AsObject();
            double yc=y+h*(.343+.253*j);
            const uint32 Color=j?Oro:Verde;
            p.Txt(x,yc-23,Cadena(z,TEXT("nombre")),14,Color,true,155.);
            p.Txt(x,yc+5,TEXT("n = ")+L::Num(Numero(z,TEXT("n")),0),12.,Gris,false,144.);
            if(I<4||(!j&&I<5))continue;
            const double m=Numero(z,TEXT("mediana")),a=Numero(z,TEXT("q1")),b=Numero(z,TEXT("q3"));
            const double b0=punto(m);
            if(I>5){
                double v=I==6&&M.Id==TEXT("cuartiles")?u:1.;
                const double z1=punto(FMath::Lerp(m,a,v)),z2=punto(FMath::Lerp(m,b,v));
                p.Linea2(z1,yc,z2,yc,Color,4);
                for(double X:{z1,z2})p.Linea2(X,yc-12.,X,yc+12.,Color,3);
                if(v>.88){
                    p.Txt(z1-39.,yc+17,L::Num(a,1),12.,Color,false,78.,1);
                    p.Txt(z2-39.,yc+17,L::Num(b,1),12.,Color,false,78.,1);
                }
            }
            Punto(p,{b0,yc},9.,Color);Punto(p,{b0,yc},3.,Fondo);
            p.Txt(b0-42.,yc-43.,L::Num(m,1),17.4,Blanco,true,84.,1);
        }
        if(I>5)p.Txt(x,y+h-20.,TEXT("Punto  ·  mediana           Extremos  ·  percentiles 25 y 75"),11.8,Gris,false,w,1);
    }
    if(I<3)Guia.Ficha(p,TEXT("POBLACIÓN"),TEXT("Adultos con crisis frecuentes"),TEXT("DISEÑO"),TEXT("Aleatorizado, doble ciego"),TEXT("Se comparó la frecuencia de crisis dolorosas que cumplían la definición del protocolo, ajustada por el tiempo de seguimiento."));
    else if(I<5)Guia.Ficha(p,TEXT("DESENLACE"),TEXT("Crisis por año"),TEXT("MARCA CENTRAL"),I==3?TEXT("Mediana de las tasas"):TEXT("Placebo     4,5"),TEXT("La unidad es una tasa por persona y año. El punto representa la posición central al ordenar las tasas del grupo."));
    else if(I<7)Guia.Ficha(p,TEXT("HIDROXIUREA   /   PLACEBO"),TEXT("2,5   /   4,5 crisis por año"),TEXT("DIFERENCIA DE MEDIANAS"),TEXT("2 crisis por año"),I<6?TEXT("Esta diferencia se obtiene al restar las dos medianas publicadas."):TEXT("Las franjas resumen la dispersión entre participantes. No corresponden a intervalos de confianza."));
    else if(I==7)Guia.Ficha(p,TEXT("COMPARACIÓN PUBLICADA"),TEXT("p < 0,001"),TEXT("ANÁLISIS"),TEXT("Prueba por rangos"),TEXT("El orden también consideró muertes, ictus y transfusión prolongada. El valor p no es la probabilidad de respuesta de una persona."));
    else if(M.Id==TEXT("particular"))Guia.Ficha(p,TEXT("LÍMITE"),TEXT("Resultado de grupo"),TEXT("SEGUIMIENTO MEDIO"),TEXT("21 meses"),TEXT("La respuesta individual puede variar. Para otro grupo de pacientes o un desenlace diferente se necesita evidencia apropiada."));
    else Guia.Ficha(p,TEXT("SEGURIDAD"),TEXT("Vigilancia médica"),TEXT("CONTROL"),TEXT("Recuentos de sangre"),TEXT("La ficha incluye advertencias sobre mielosupresión, neoplasias y riesgo fetal. Consultá la información completa con un profesional de salud."),Oro);
}


void FAstraHematologia::Dibujar(L& Guia,P& p){
    using namespace AstraPlanoSangre;
    const auto& K=Guia.PasoActual();
    if(F.Estudio>0&&Libre&&Guia.Ajuste){DatosEnsayo(Guia,p);return;}
    if(!p.A.Grabador&&!Guia.Ejercicio&&(K.Modo==TEXT("ensayo")||K.Modo==TEXT("medula"))){
        const auto& B=Guia.Panel;
        p.Boton(B.X+24.,B.Y+B.H-111.,B.W-48.,38.,TEXT("Comparar mediciones del ensayo"),K.Modo==TEXT("medula")?TEXT("pr.hb.msh.1"):TEXT("pr.hb.msh.2"),false,12.5,Verde);
    }
    if(K.Id==TEXT("bazo")||K.Id==TEXT("defensas")){
        Guia.Ficha(p,TEXT("REGIÓN"),TEXT("Abdomen superior izquierdo"),TEXT("ENTRADA Y SALIDA"),TEXT("Vasos esplénicos"),TEXT("Otra región del atlas. En la clase del filtro esplénico podés comparar frotis y ver una preparación del bazo fuera del cuerpo."));
        if(!p.A.Grabador)p.Boton(Guia.Panel.X+24,Guia.Panel.Y+Guia.Panel.H-111.,Guia.Panel.W-48,38,TEXT("Ver el filtro del bazo"),TEXT("pr.hb.esplenico"),false,12.5,Verde);
        return;
    }
    if(K.Modo==TEXT("viaje")){Panel(Guia,p);AstraDifraccion(Guia,p);return;}
    if(K.Modo==TEXT("imagen")){Imagen(Guia,p);return;}
    if(K.Modo==TEXT("tiempo")){Demora(Guia,p);return;}
    if(K.Modo==TEXT("ensayo")){Respuesta(Guia,p);return;}
    const auto& C=Guia.Lienzo;
    const int I=int(Numero(K.Datos,TEXT("fase")));
    if(K.Modo==TEXT("medula")){
        if(I==2){
            Guia.Ficha(p,TEXT("MOLÉCULA"),TEXT("Hidroxiurea  ·  CH₄N₂O₂"),TEXT("GEOMETRÍA IDEAL"),TEXT("RCSB  /  NHY"),TEXT("Se muestra la molécula aislada. El blanco representa hidrógeno. Esta geometría no establece dónde se une el fármaco dentro de una célula."));
            p.Txt(C.X+25.,C.Y+C.H-43.,TEXT("rcsb.org/ligand/NHY   ·   Modelo ideal"),11.2,Gris,false,C.W-292.);
        }else if(I==4)Guia.Ficha(p,TEXT("HEMOGLOBINA FETAL"),TEXT("Dos alfa y dos gamma"),TEXT("DIFRACCIÓN DE RAYOS X"),TEXT("1FDH   /   2,50 Å"),TEXT("En este modelo se destacan las cadenas proteicas. Las dos cadenas gamma aparecen en tonos dorados."));
        else if(I>=5)Guia.Ficha(p,TEXT("INTERIOR DEL ERITROCITO"),TEXT("Hb S y Hb F"),TEXT("CÓMO LEER EL COLOR"),TEXT("Beta S coral  ·  gamma oro"),TEXT("Esquema sin proporción cuantitativa. La cantidad y la distribución de Hb F entre los eritrocitos pueden cambiar de una persona a otra."));
        else Guia.Ficha(p,TEXT("LUGAR"),TEXT("Médula ósea"),TEXT("PROCESO"),TEXT("Maduración de eritrocitos"),TEXT("Esquema de etapas sucesivas. Los precursores tienen núcleo. La célula madura conserva la hemoglobina que se formó durante su desarrollo."));
        return;
    }
    // Ilustración del principio de las técnicas. La separación y las posiciones
    // se indican en unidades arbitrarias, no se digitaliza un gel del artículo.
    const double x=C.X+64.,w=C.W-128.,y=C.Y+53.,h=C.H-98.;
    const double u=FMath::SmoothStep(.05,.75,Guia.Fase);
    if(I<2){
        p.Txt(x,y,TEXT("Comparar la movilidad eléctrica"),22,Blanco,true,w);
        p.Txt(x,y+48,TEXT("Muestras separadas  ·  mismas condiciones"),13,Gris,false,w);
        p.Caja(x+w*.22,y+h*.31,2,h*.46,Gris);
        p.Txt(x+w*.22-80.,y+h*.225,TEXT("Origen"),12.,Gris,false,160,1);
        for(int j=0;j<2;j++){
            const double b=y+h*(.41+.26*j);
            p.Txt(x,b-16,j?TEXT("Hb S"):TEXT("Hb A"),18,j?Oro:Verde,true,115.);
            p.Caja(x+w*.22,b-35.,w*.748,70.,Suave);
            if(j==0)p.Txt(x+w*.58,y+h*.223,TEXT("Hacia el polo positivo    →"),12,Azul,true,w*.41,2);
            for(int n=0;n<6;n++){
                const double t=I==0?.0:u;
                const double d=w*(.247+(j?.361:.553)*t)+n*2.;
                p.Caja(d-4,b-32,8.,64.,j?Oro:Verde,.32f);
            }
        }
        Guia.Ficha(p,TEXT("PROPIEDAD"),TEXT("Movilidad electroforética"),TEXT("ESQUEMA"),TEXT("Medio alcalino"),TEXT("La hemoglobina A tiene una carga neta más negativa en estas condiciones. Esta separación cualitativa ilustra el principio de la prueba."));
    }else{
        p.Txt(x,y,TEXT("Comparar patrones de fragmentos"),21.,Blanco,true,w);
        p.Txt(x,y+44.,TEXT("Separación en dos direcciones  ·  posiciones ilustrativas"),12,Gris,false,w);
        const double a=(w-49.)*.5,b=h*.58;
        for(int j=0;j<2;j++){
            const double X=x+(a+49.)*j,Y=y+h*.24;
            p.Caja(X,Y,a,b,Suave);
            for(int n=0;n<21;n++){
                const double Dx=.085+.83*FMath::Frac(n*.61803),Dy=.09+.82*FMath::Frac(n*n*.339+n*.261+.2);
                const bool Var=n==7;
                const double px=X+a*(Var?(j?.57:.34):Dx),py=Y+b*(Var?(j?.20:.69):Dy);
                Punto(p,{px,py},Var?6.4:4.,Var&&I>2?Oro:Verde);
                if(Var&&I>2)Anillo(p,{px,py},13.+6.*u,Oro);
            }
            p.Txt(X,Y+b+13.,j?TEXT("Hb S"):TEXT("Hb A"),14.2,Blanco,true,a,1);
        }
        Guia.Ficha(p,TEXT("PROPIEDADES"),TEXT("Carga y afinidad"),TEXT("LECTURA"),TEXT("Comparar una mancha"),TEXT("Esquema de una huella de péptidos. En los trabajos de Ingram se combinaron electroforesis y cromatografía para comparar fragmentos."));
    }
    p.Txt(x,y+h-12,TEXT("Recreación conceptual   /   Sin escala experimental"),11,Gris,false,w);
}