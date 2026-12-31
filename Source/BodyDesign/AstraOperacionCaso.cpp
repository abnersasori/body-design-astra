#include "AstraOperacionTinta.h"
#include "AstraLecturaCaso.h"
#include "HAL/PlatformApplicationMisc.h"

using OP=FAstraOperacion;
namespace AstraLecturaCaso {
bool Cargar(Lectura& estado){
    if(estado.Registros[3].Completa())return true;
    auto doc=AstraDatos::Leer(TEXT("operacion/ttfm_lectura.json"));
    if(!doc||!doc->HasTypedField<EJson::Array>(TEXT("series")))return false;
    const auto& trazas=doc->GetArrayField(TEXT("series"));
    if(trazas.Num()!=4)return false;
    Traza copia[4];
    const double publicado[]={-15.,49.,107.,72.};
    for(int j=0;j<4;j++){
        auto& z=copia[j];
        const auto& datos=trazas[j]->AsObject();
        if(!datos||!datos->HasTypedField<EJson::Array>(TEXT("muestras"))||
            !datos->HasTypedField<EJson::Array>(TEXT("columnas_sin_azul")))return false;
        if(!datos->TryGetNumberField(TEXT("leido_mL_min"),z.Publicada)||z.Publicada!=publicado[j]||
            !datos->TryGetNumberField(TEXT("media_grafica"),z.MediaGrafica)||
            !datos->TryGetNumberField(TEXT("vertical_px_por_100"),z.Px100)||z.Px100!=46.4||
            !datos->TryGetNumberField(TEXT("x0"),z.X0)||!datos->TryGetNumberField(TEXT("y_cero"),z.Y0))return false;
        if(z.X0!=(j%2?1070.:121.)||z.Y0!=(j<2?478.5:954.))return false;
        double suma=0.;
        const auto& serie=datos->GetArrayField(TEXT("muestras"));
        if(serie.Num()!=757)return false;
        z.Serie.Reserve(757);
        for(const auto& v:serie){
            double q=0.;
            if(!v||!v->TryGetNumber(q)||!FMath::IsFinite(q)||q< -100.||q>700.)return false;
            z.Serie.Add(q);suma+=q;
        }
        if(FMath::Abs(suma/757.-z.MediaGrafica)>.02||FMath::Abs(z.MediaGrafica-z.Publicada)>5.)return false;
        int ultimo=-1;
        for(const auto& v:datos->GetArrayField(TEXT("columnas_sin_azul"))){
            const auto& par=v->AsArray();if(par.Num()!=2)return false;
            const int a=par[0]->AsNumber(),b=par[1]->AsNumber();
            if(a<=ultimo||b<a||b>=757)return false;
            z.Huecos.Emplace(a,b);ultimo=b;
        }
    }
    for(int j=0;j<4;j++)estado.Registros[j]=MoveTemp(copia[j]);
    return true;
}
}

bool OP::HabilitaCaso()const{
    return Enlace<0&&(Panel.IsEmpty()||EfectosActivos())&&!Portada()&&MomentoVuelta<0.&&(EsEco()||GrupoEstudio()||N().Panel.StartsWith(TEXT("gong"))||N().Panel.StartsWith(TEXT("vyas"))||N().Modelo==TEXT("tono"));
}
void OP::CentrarCaso(A& a){
    a.Giro=a.Elevacion=0.;Acercar=a.Zoom=1.;a.Arrastre=false;Pieza=Parte=-1;Foco=0.;NombreParte.Reset();
}
bool OP::MandoDeCaso(A& a,const FString& cmd,double posicion){
    auto& visor=Lector;
    if(!visor.Activa()){
        if(cmd!=TEXT("op.estudio.abrir")||!HabilitaCaso()||a.Grabador.IsValid())return true;
        const bool gong=N().Panel.StartsWith(TEXT("gong"));
        if(gong)AstraLecturaCaso::Cargar(visor);
        AntesDeLeer=Guardar(a);Panel.Reset();
        a.PararVoz();a.Pausa=true;Estado.Reset();CentrarCaso(a);
        if(EsEco()){visor.Empezar(false,0);IniciarEco();return true;}
        if(GrupoEstudio()){
            visor.Empezar(false,0);
            Estudio.Empezar(Es(TEXT("externa")));return true;
        }
        const int numero=gong?(Es(TEXT("inversion"))?(Frase==4?1:0):2):
            Es(TEXT("reevaluacion"))?(Frase<2?0:3):Es(TEXT("nitrato"))||Es(TEXT("distension"))?2:1;
        visor.Empezar(gong,numero);
        visor.Pared=N().Modelo==TEXT("tono");
        return true;
    }
    // Dentro del estudio, la imagen clínica y la maqueta conservan estados y escalas distintos.
    if(cmd==TEXT("op.inicio")||cmd==TEXT("op.rotulos")||cmd==TEXT("op.centrar")||cmd==TEXT("op.rotar")||
       cmd.StartsWith(TEXT("op.pieza."))||cmd==TEXT("zoom+")||cmd==TEXT("zoom-"))return false;
    if(cmd==TEXT("op.estudio.salir")||cmd==TEXT("op.estudio.red")||cmd==TEXT("op.volver")||cmd==TEXT("atras")){
        const bool practica=cmd==TEXT("op.estudio.red");
        const bool vaso=visor.Angio(),eco=EsEco();
        const Registro anterior=AntesDeLeer;visor.Paso=-1;visor.Foto=false;
        Restaurar(a,anterior);
        if(practica){
            IniciarRed(a);Recalcular(Variables{});Comparacion=Alterado=Vivo;
            FaltaRegistro=SenalAntes=false;Seleccionar(a,eco?2:vaso?1:5);
            NotaRed=TEXT("Ejemplo independiente. Los valores de este laboratorio proceden del circuito didáctico.");
        }
        return true;
    }
    if(EsEco())return MandoEco(a,cmd,posicion);
    if(GrupoEstudio())return AccionEstudio(a,cmd,posicion);
    if(cmd==TEXT("op.estudio.copiar")){
        const TCHAR* url=visor.Gong?TEXT("https://doi.org/10.3389/fcvm.2026.1766112"):TEXT("https://doi.org/10.7759/cureus.7045");
        FPlatformApplicationMisc::ClipboardCopy(url);Estado=TEXT("Enlace copiado");return true;
    }
    if(cmd==TEXT("op.estudio.detalle")&&visor.HayDetalle()){visor.Detallar=!visor.Detallar;return true;}
    if(cmd==TEXT("op.estudio.foto")&&visor.Gong&&visor.Resultado()){
        visor.Foto=!visor.Foto;visor.Detallar=false;visor.Lupa=0.;return true;
    }
    if(cmd==TEXT("op.estudio.pared")&&visor.Angio()){
        visor.Pared=!visor.Pared;CentrarCaso(a);return true;
    }
    if(cmd==TEXT("op.estudio.pausa")){
        if(visor.Grafica()&&visor.Curso>=1.)visor.Curso=0.;
        visor.Pausa=!visor.Pausa;return true;
    }
    if(cmd==TEXT("op.var.secuencia")&&visor.Grafica()){
        visor.Pausa=true;visor.TiempoAtras=false;visor.Curso=FMath::Clamp(posicion,0.,1.);return true;
    }
    if(cmd==TEXT("op.estudio.volver")){
        CentrarCaso(a);visor.Rebobinar();return true;
    }
    int i=-1;
    if(cmd==TEXT("op.estudio.siguiente"))i=(visor.Paso+1)%4;
    if(cmd==TEXT("op.estudio.anterior"))i=(visor.Paso+3)%4;
    for(int n=0;n<4;n++)if(cmd==TEXT("op.estudio.paso.")+FString::FromInt(n))i=n;
    if(i>=0&&i<4){
        const bool retener=visor.Gong?(visor.Resultado()==(i>=2)):(visor.Angio()&&(i==1||i==2));
        if(!retener)CentrarCaso(a);
        visor.Seleccionar(i);
    }
    return true;
}


namespace CompararEvidencia {
using namespace TintaPuente;
static FString Signo(double n,int dec=0){
    return (n>0.?FString(TEXT("+")):FString())+Num(n,dec);
}
struct Ventana {
    double x=0.,y=0.,b=1.,d=1.;
    Ventana Acercar(double u,double v,double z,double fuerza)const{
        const double s=FMath::Lerp(1.,z,FMath::SmoothStep(0.,1.,fuerza));
        const double a=(b-x)*s,h=(d-y)*s;
        const double xi=FMath::Clamp(u-.5*a,x,FMath::Max(x,b-a)),yi=FMath::Clamp(v-.5*h,y,FMath::Max(y,d-h));
        return {xi,yi,xi+a,yi+h};
    }
    V2 Pantalla(const FSlateRect& marco,double u,double v)const{
        return V2(marco.Left+(u-x)/(b-x)*(marco.Right-marco.Left),marco.Top+(v-y)/(d-y)*(marco.Bottom-marco.Top));
    }
};
static void Recuadro(Pintor& p,const FSlateRect& r,uint32 color){
    p.Linea2(r.Left,r.Top,r.Right,r.Top,color,1.4);
    p.Linea2(r.Left,r.Bottom,r.Right,r.Bottom,color,1.4);
    p.Linea2(r.Left,r.Top,r.Left,r.Bottom,color,1.4);
    p.Linea2(r.Right,r.Top,r.Right,r.Bottom,color,1.4);
}
static void Marco(Pintor& p,double x,double y,double w,double h,uint32 color){
    Recuadro(p,FSlateRect(x,y,x+w,y+h),color);
}
}
void OP::TrazadoCaso(P& p,double x,double y,double w,double h){
    using namespace TintaPuente;
    using namespace CompararEvidencia;
    const auto& r=Lector;
    const int id=r.IdCurva();const auto& registro=r.Actual();
    if(!registro.Completa()){
        Ficha(p,x,y,w,123.,TEXT("REGISTRO NO DISPONIBLE"),TEXT("No pudimos comprobar las columnas de la figura. Volvé al paso para ver la publicación."),ambar);return;
    }
    const int indice=registro.Columna(r.Curso);
    const bool perdida=registro.Interpolada(indice);
    const bool safena=id>=2,posterior=(id%2)!=0;
    const double q=registro.Serie[indice];
    const uint32 trazo=perdida?ambar:agua;
    const uint32 signo=registro.Publicada<0.?ambar:agua;
    const double margen=17.;
    const double xi=x+66.,xf=x+w-margen,anchura=xf-xi;
    const double ul=posterior?.5:0.,vt=safena?.54:0.;
    const double u=(registro.X0+indice)/1905.,v=(registro.Y0-q*registro.Px100/100.)/1051.;
    const Ventana completa{ul,vt,ul+.5,safena?1.:.544};
    const Ventana zona=completa.Acercar(u,v,.466,r.Lupa);
    Franja(p,x,y,w,TEXT("FIG. 1    /    FLUJO POR TIEMPO DE TRÁNSITO"),TEXT("TTFM   ·   mL/min"),azul);
    const double yi=y+39.,alto=h*.435;
    p.Caja(x,yi,w,alto,0x05121B);
    const auto caja=Cuadro(p,TEXT("gong_01.png"),x,yi,w,alto,-1,zona.x,zona.y,zona.b,zona.d);
    const V2 ref=zona.Pantalla(caja,u,v);
    const V2 cero=zona.Pantalla(caja,u,registro.Y0/1051.);
    if(cero.Y<caja.Bottom&&cero.Y>caja.Top){
        const double ix=FMath::Max(double(caja.Left),zona.Pantalla(caja,registro.X0/1905.,0.).X);
        const double fx=FMath::Min(double(caja.Right),zona.Pantalla(caja,(registro.X0+756.)/1905.,0.).X);
        p.Linea2(ix,cero.Y,fx,cero.Y,0x055D71,1.6,.71f);
    }
    p.Linea2(ref.X,caja.Top+6.,ref.X,caja.Bottom-6.,0x144C62,1.4,.76f);
    Diana(p,ref.X,ref.Y,perdida?0xD9932D:0x00907F,8.);
    p.Txt(x,yi+alto+6.,TEXT("Gong, Zhang y Wang  ·  CC BY 4.0  ·  Recorte y guía añadida"),11.3,gris,false,w,1);
    const double datos=yi+alto+38.;
    Dato(p,x,datos,w*.298,TEXT("MEDIA PUBLICADA"),Signo(registro.Publicada)+TEXT(" mL/min"),signo,16.6);
    Dato(p,x+w*.323,datos,w*.305,TEXT("MEDIA DEL DIBUJO"),TEXT("≈ ")+Signo(registro.MediaGrafica,1),azul,16.6);
    Dato(p,x+w*.664,datos,w*.336,perdida?TEXT("INTERPOLADO"):TEXT("EN EL CURSOR"),TEXT("≈ ")+Signo(q,1)+TEXT(" mL/min"),trazo,16.6);
    const double sup=datos+67.,base=y+h-56.;
    const double maximo=safena?350.:180.,minimo=-60.;
    auto pos=[&](double valor){return base-(base-sup)*(valor-minimo)/(maximo-minimo);};
    p.Caja(x,sup-9.,w,base-sup+17.,pizarra);
    for(double nivel:{maximo,0.,minimo}){
        const double yc=pos(nivel);
        p.Txt(x+8.,yc-8.,Num(nivel,0),10.8,nivel==0.?papel:gris,false,42.,2);
        p.Linea2(xi,yc,xf,yc,nivel==0.?azul:surco,nivel==0.?1.55:1.1);
    }
    for(const auto& intervalo:registro.Huecos){
        const double a=xi+anchura*intervalo.X/756.;
        p.Caja(a,sup,FMath::Max(1.5,anchura*(intervalo.Y-intervalo.X+1.)/756.),base-sup,ambar,.15f);
    }
    // Sin reconstruir una frecuencia de muestreo ni extrapolar la forma de onda.
    TArray<FVector2D> linea;linea.Reserve(registro.Serie.Num());
    for(int i=0;i<registro.Serie.Num();i++)linea.Emplace(xi+anchura*i/756.,pos(registro.Serie[i]));
    for(int i=1;i<linea.Num();i++)p.Linea2(linea[i-1].X,linea[i-1].Y,linea[i].X,linea[i].Y,i<=indice?agua:azul,1.65);
    const double xk=linea[indice].X;
    p.Linea2(xk,sup-6.,xk,base+5.,trazo,1.7,.95f);Punto(p,xk,linea[indice].Y,trazo,4.4);
    p.Hit(xi,sup-9.,anchura,base-sup+18.,TEXT("op.var.secuencia"));
    Barra(p,xi,base+18.,anchura,TEXT("op.var.secuencia"),r.Curso,trazo);
    p.Txt(x,y+h-20.,TEXT("Arrastrá la guía   ·   Ámbar indica interpolación   ·   El eje horizontal sigue el papel"),11.4,gris,false,w);
}

void OP::ImagenDeCaso(P& p,double x,double y,double w,double h){
    using namespace TintaPuente;
    using namespace CompararEvidencia;
    const auto& r=Lector;
    const bool foto=r.Gong,angio=r.Angio(),despues=r.Paso==2;
    const double k=FMath::SmoothStep(.0,1.,r.Lupa);
    const double top=y+42.,hh=h-233.;
    p.Caja(x,top,w,hh,0x040E16);
    if(foto){
        Franja(p,x,y,w,TEXT("FOTOGRAFÍA QUIRÚRGICA PUBLICADA"),TEXT("Figura 2   ·   Unión en Y"),ambar);
        const Ventana zona=Ventana{}.Acercar(.386,.43,.43,r.Lupa);
        const auto caja=Cuadro(p,TEXT("gong_02.png"),x,top,w,hh,-1,zona.x,zona.y,zona.b,zona.d);
        const V2 unionY=zona.Pantalla(caja,.383,.424);
        Aro(p,unionY.X,unionY.Y,19.+k*14.,0x03151F,4.);
        Aro(p,unionY.X,unionY.Y,19.+k*14.,agua,1.8);
        p.Txt(x,top+hh+7.,TEXT("Gong, Zhang y Wang   ·   CC BY 4.0    /    Círculo de orientación añadido"),11.8,gris,false,w,1);
        Ficha(p,x,y+h-147.,w,147.,TEXT("CAMBIÁ LA ORIENTACIÓN ANTES DE BUSCAR LA UNIÓN"),
            TEXT("En la foto, la cabeza queda a la izquierda. Ubicá la aorta abajo y seguí el injerto de vena safena (SVG) hasta la bifurcación. Desde ahí sale la arteria torácica interna izquierda (LIMA). En el modelo elegí «Unión en Y» para acercarte."),agua,14.4);
        return;
    }
    if(angio){
        const FString nombre=despues?TEXT("Vyas4.jpg"):TEXT("Vyas3.jpg");
        Franja(p,x,y,w,despues?TEXT("TRAS LA NITROGLICERINA"):TEXT("ANTES DEL VASODILATADOR"),despues?TEXT("Figura 4    ·    Angiografía"):TEXT("Figura 3    ·    Angiografía"));
        const double u=despues?.412:.362,v=despues?.37:.456;
        const Ventana zona=Ventana{}.Acercar(u,v,.42,r.Lupa);
        const auto caja=Cuadro(p,nombre,x,top,w,hh,-1,zona.x,zona.y,zona.b,zona.d);
        const V2 pt=zona.Pantalla(caja,u,v);
        Aro(p,pt.X,pt.Y,17.+k*18.,0x041327,4.2);
        Aro(p,pt.X,pt.Y,17.+k*18.,agua,1.9);
        p.Txt(x,top+hh+7.,TEXT("Vyas, Khan y Singh    ·    CC BY    /    Flecha original y círculo de orientación añadido"),11.6,gris,false,w,1);
        Ficha(p,x,y+h-147.,w,147.,despues?TEXT("QUÉ CAMBIÓ EN LA MISMA PERSONA"):TEXT("SEGUÍ EL CONTRASTE HASTA LA FLECHA"),
            despues?TEXT("El equipo describió alivio del espasmo. La columna de contraste vuelve a distinguirse. Los alambres del esternón se ven desde otro ángulo. Eso impide deducir la variación de diámetro contando píxeles."):
            TEXT("Los rayos X registran la columna de contraste dentro del injerto. Seguila desde arriba. Cerca de la flecha se afina hasta hacerse difícil de ver. Los autores atribuyeron ese aspecto a un espasmo difuso."),agua,14.5);
        return;
    }
    const bool dia=r.Paso==3;
    Franja(p,x,y,w,TEXT("ECG DE LAS PRIMERAS DOS HORAS"),TEXT("Figura 2    ·    Registro inicial"),azul);
    const Ventana zona=Ventana{}.Acercar(.613,.235,.39,dia?0.:r.Lupa);
    const auto caja=Cuadro(p,TEXT("Vyas2.jpg"),x,top,w,hh,-1,zona.x,zona.y,zona.b,zona.d);
    if(!dia){
        const V2 a=zona.Pantalla(caja,.493,.167),b=zona.Pantalla(caja,.737,.314);
        Marco(p,a.X,a.Y,b.X-a.X,b.Y-a.Y,0x007E84);
    }
    p.Txt(x,top+hh+7.,dia?TEXT("Vyas, Khan y Singh   ·   CC BY 4.0   /   Imagen de las primeras dos horas"):TEXT("Vyas, Khan y Singh   ·   CC BY 4.0   /   Recuadro añadido en V2"),11.8,gris,false,w,1);
    Ficha(p,x,y+h-147.,w,147.,dia?TEXT("DÍA SIGUIENTE    /    SEGÚN EL INFORME, SIN OTRA IMAGEN"):TEXT("ANTES DE VER LOS VASOS"),
        dia?TEXT("Volvió el dolor y persistían alteraciones del segmento ST en V2, V3 y V4. El registro de arriba es anterior. El equipo realizó otro bypass con vena safena. El paciente recibió el alta nueve días después de la segunda cirugía."):
        TEXT("Las tres filas de arriba tienen cuatro derivaciones cada una. Cada derivación muestra una perspectiva eléctrica. Buscá V2 en la tercera columna de la segunda fila. Con D la podés ampliar. La angiografía muestra el interior del injerto."),dia?ambar:azul,14.5);
}


void OP::MostrarCaso(P& p){
    using namespace TintaPuente;
    const auto& v=Lector;
    const int j=v.Paso;
    const bool esFlujo=v.Gong;
    const double x=PW+23.,y=PY-PH*.5,w=An-PW-46.,abajo=y+PH;
    const TCHAR* serieFlujo[]={TEXT("Mamaria"),TEXT("Safena"),TEXT("Mamaria en Y"),TEXT("Safena en Y")};
    const TCHAR* serieAngio[]={TEXT("Alerta"),TEXT("Espasmo"),TEXT("Respuesta"),TEXT("Evolución")};
    const TCHAR* qFlujo[]={
        TEXT("¿En qué sentido circula la sangre por la mamaria?"),
        TEXT("¿La otra vía también tiene flujo inverso?"),
        TEXT("¿Qué cambió al conectar la mamaria a la safena?"),
        TEXT("¿Cómo quedó el flujo de la safena en el control?")
    };
    const TCHAR* qAngio[]={
        TEXT("¿Qué señal llevó a estudiar el injerto?"),
        TEXT("¿Qué ocupa menos espacio al contraerse la pared?"),
        TEXT("¿Cómo se reconoce una respuesta al fármaco?"),
        TEXT("¿Alcanza con una imagen de mejoría?")
    };
    const TCHAR* notasFlujo[]={
        TEXT("La media queda bajo cero. Seguí la torácica interna desde el corazón hasta la subclavia. La estrechez está antes del nacimiento de esa rama."),
        TEXT("La safena sí aportaba sangre. En este caso la presión de la aorta superaba a la radial izquierda en unos 30 a 40 mmHg. Eso orientó la investigación hacia el origen de la mamaria."),
        TEXT("El extremo que alimenta la mamaria se conectó a la safena. Su unión con la coronaria se conservó y la media pasó de −15 a +49 mL/min."),
        TEXT("La safena mantuvo flujo positivo. El cambio de entrada en la mamaria dejó atrás la zona de menor presión. No sumes las cifras sin ubicar dónde se midió cada flujo.")
    };
    const TCHAR* notasAngio[]={
        TEXT("La vista 3D ubica el territorio de la descendente anterior. Un ECG solo no muestra el diámetro de la arteria. Seguí con la imagen del injerto."),
        TEXT("Al contraerse el músculo liso de la capa media se estrecha la luz por donde pasa la sangre. La angiografía permite ver el contorno interno que dibuja el contraste."),
        TEXT("La relajación del músculo liso puede ampliar la luz. La vista 3D muestra esa posibilidad. El grado y la velocidad del cambio son ilustrativos."),
        TEXT("La mejoría inmediata y lo que ocurrió después responden a preguntas distintas. El modelo señala el territorio del injerto. El informe aporta el seguimiento.")
    };
    p.Caja(0.,0.,An,y,tinta);
    p.Txt(22.,10.,esFlujo?TEXT("OPERACIÓN    /    GONG Y COLS.   ·   FLUJO"):TEXT("OPERACIÓN    /    VYAS Y COLS.   ·   TONO VASCULAR"),11.7,agua,true,PW-43.);
    p.Txt(22.,38.,esFlujo?qFlujo[j]:qAngio[j],19.2,papel,true,PW-43.);
    p.Txt(x,10.,esFlujo?TEXT("DOS CONDUCTOS    /    DOS MEDICIONES"):TEXT("CUATRO MOMENTOS DEL MISMO CASO"),11.3,gris,true,w-346.);
    p.Boton(x+w-336.,4.,144.,30.,Estado.IsEmpty()?TEXT("Copiar fuente"):Estado,TEXT("op.estudio.copiar"),false,11.3,azul);
    p.Boton(x+w-185.,4.,185.,30.,TEXT("Volver al paso    C"),TEXT("op.estudio.salir"),true,11.9);
    const double ancho=(w-3.*14.)/4.;
    for(int i=0;i<4;i++){
        const double l=x+(ancho+14.)*i;
        if(i)Flecha(p,V2(l-13.,58.),V2(l-2.,58.),i<=j?agua:tenue,1.5,5.);
        const FString t=FString::FromInt(i+1)+TEXT("   ")+(esFlujo?serieFlujo[i]:serieAngio[i]);
        p.Boton(l,39.,ancho,38.,t,TEXT("op.estudio.paso.")+FString::FromInt(i),i==j,12.1);
    }
    p.Caja(0.,y-1.,An,1.,surco);
    Modelo(p);
    p.Caja(PW,y,An-PW,PH,panel);
    p.Caja(PW,y,1.,PH,surco);
    if(v.Grafica())TrazadoCaso(p,x,y+17.,w,PH-33.);
    else ImagenDeCaso(p,x,y+17.,w,PH-33.);
    p.Caja(0.,abajo,An,Al-abajo,tinta);
    p.Caja(0.,abajo,An,1.,surco);
    const FString etapa=esFlujo?(j>=2?TEXT("DESPUÉS    /    NUEVO ORIGEN"):TEXT("ANTES    /    DURANTE LA OPERACIÓN")):(j==3?TEXT("SEGUIMIENTO    /    DÍA SIGUIENTE"):j==0?TEXT("ALERTA    /    PRIMERAS HORAS"):j==1?TEXT("ANGIOGRAFÍA    /    ANTES"):TEXT("ANGIOGRAFÍA    /    RESPUESTA INMEDIATA"));
    p.Txt(23.,abajo+11.,etapa,11.6,agua,true,PW-44.);
    p.Parrafo(23.,abajo+37.,PW-45.,esFlujo?notasFlujo[j]:notasAngio[j],13.55,papel,3);
    p.Txt(x,abajo+11.,v.Foto?TEXT("VISTA QUIRÚRGICA REAL    /    CAMPO ABIERTO"):v.Gong?TEXT("CÓMO COMPARAR LAS DOS MEDIAS"):TEXT("QUÉ PUEDE CONCLUIRSE"),11.6,ambar,true,w);
    const FString limite=v.Foto?TEXT("La vista de la izquierda conserva las relaciones del atlas. La foto corresponde al caso publicado. Las dos geometrías son diferentes."):
        v.Gong?TEXT("La primera la informó el equipo. La segunda se estima siguiendo el trazo azul. Puede variar por la resolución y el tramo visible. La animación recorre el dibujo sin asignar segundos."):
        v.Pared?TEXT("Este corte enseña una capa de músculo que el contraste no resuelve. Cambiá entre Espasmo y Respuesta para ver el mecanismo en el mismo plano."):
        TEXT("Las imágenes pertenecen a un solo paciente. El modelo del lado izquierdo ilustra una explicación. La evolución de otra persona requiere sus propios datos.");
    p.Parrafo(x,abajo+37.,w,limite,13.4,papel,3);
    const double pie=Al-57.;
    auto boton=[&](double a,double b,const FString& texto,const FString& cmd,bool sel=false,uint32 color=papel){
        p.Boton(a,pie,b,40.,texto,TEXT("op.estudio.")+cmd,sel,12.,color);
    };
    const double paso=(PW-62.)*.25;
    boton(22.,paso,TEXT("Anterior    ‹"),TEXT("anterior"));
    boton(28.+paso,paso,TEXT("Siguiente    ›"),TEXT("siguiente"),true);
    boton(34.+paso*2.,paso,v.TiempoAtras?TEXT("Rebobinando"):TEXT("Rebobinar    R"),TEXT("volver"),false,ambar);
    if(!v.Foto)boton(40.+paso*3.,paso,v.Pausa?TEXT("Continuar"):TEXT("Pausa"),TEXT("pausa"));
    const double col=(w-16.)/3.;
    if(v.HayDetalle())boton(x,col,v.Detallar?TEXT("Ver imagen entera"):TEXT("Ampliar detalle"),TEXT("detalle"),v.Detallar);
    if(v.Gong&&v.Resultado())boton(x+col+8.,col,v.Foto?TEXT("Volver a la curva"):TEXT("Ver foto quirúrgica"),TEXT("foto"),v.Foto,ambar);
    if(v.Angio())boton(x+col+8.,col,v.Pared?TEXT("Ver el injerto"):TEXT("Ver músculo liso"),TEXT("pared"),v.Pared,agua);
    boton(x+2.*col+16.,col,TEXT("Simular aparte    F5"),TEXT("red"),false,azul);
}
