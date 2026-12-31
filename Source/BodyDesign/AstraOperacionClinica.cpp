#include "AstraOperacionTinta.h"
#include "AstraInjerto.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
using OP=FAstraOperacion;
FAstraBypassMedia* OP::Imagen(const FString& nombre){
    if(const auto* objeto=Archivo.Find(nombre))return objeto->Get();
    TSharedPtr<FAstraBypassMedia> m=MakeShared<FAstraBypassMedia>();
    Archivo.Add(nombre,m);
    TArray<uint8> comprimido;
    if(!FFileHelper::LoadFileToArray(comprimido,*AstraDatos::Ruta(TEXT("operacion/")+nombre)))return nullptr;
    m->Textura.Reset(FImageUtils::ImportBufferAsTexture2D(comprimido));
    if(!m->Textura.IsValid())return nullptr;
    m->W=m->Textura->GetSizeX();m->H=m->Textura->GetSizeY();
    m->Brocha.SetResourceObject(m->Textura.Get());m->Brocha.DrawAs=ESlateBrushDrawType::Image;
    return m.Get();
}
FSlateRect OP::Cuadro(P& p,const FString& nombre,double x,double y,double w,double h,int32 frame,double sx,double sy,double fx,double fy){
    // Recorte de la textura en coordenadas de la fuente. Nunca estirar ni rotar los ejes de una medición.
    const bool video=frame>=0;
    const int k=FMath::Clamp(frame,0,135);
    auto* m=Imagen(video?FString::Printf(TEXT("Eco%02d.jpg"),k/35):nombre);
    if(!m||!m->Textura.IsValid()||!m->H||!m->W||fx<=sx||fy<=sy){
        p.Caja(x,y,w,h,0x030B14);p.Txt(x,y+h*.5,TEXT("Estudio no disponible"),14.,P::Oro,true,w,1);
        return FSlateRect(x,y,x+w,y+h);
    }
    if(video){
        const int j=k%35;
        sx=(j%5)/5.;fx=sx+.2;sy=(j/5)/7.;fy=sy+1./7.;
    }
    const double ww=m->W*(fx-sx),hh=m->H*(fy-sy),esc=FMath::Min(w/ww,h/hh);
    const double x0=x+.5*(w-ww*esc),y0=y+.5*(h-hh*esc);
    const double ox=x0-sx*esc*m->W,oy=y0-sy*esc*m->H;
    p.L.PushClip(FSlateClippingZone(p.Geo(x0,y0,ww*esc,hh*esc)));
    FSlateDrawElement::MakeBox(p.L,++p.Z,p.Geo(ox,oy,m->W*esc,m->H*esc),&m->Brocha,ESlateDrawEffect::None,FLinearColor::White);
    p.L.PopClip();
    return FSlateRect(x0,y0,x0+ww*esc,y0+hh*esc);
}
void OP::Instrumentos(P& p,double x,double y,double w,double h){
    using namespace TintaPuente;
    const bool cine=Cine(p);const double abajo=y+h;
    const bool via=Es(TEXT("via")),avance=Es(TEXT("sonda")),fallo=Es(TEXT("ventana")),antes=avance?U<.905:fallo&&Frase<6;
    if(!cine&&EsEco()&&HabilitaCaso())p.Boton(x+w-172.,y+2.,172.,40.,TEXT("Leer el eco    C"),TEXT("op.estudio.abrir"),true,12.5);
    if(via){
        Cabecera(p,x,y,w,TEXT("ECOCARDIOGRAFÍA TRANSESOFÁGICA   /   ETE"),TEXT("Dos conductos detrás de la boca"));
        const double mh=h-220.;
        Cuadro(p,TEXT("Trayecto.jpg"),x,y+74.,w,mh);
        p.Txt(x,abajo-139.,TEXT("Ilustración de orientación    /    NHLBI, NIH"),11.,gris,false,w,1);
        Ficha(p,x,abajo-106.,w,106.,Frase<3?TEXT("DELANTE    /    TRÁQUEA"):Frase<5?TEXT("DETRÁS    /    ESÓFAGO"):TEXT("ANTES DE LA EXPLORACIÓN"),
            Frase<3?TEXT("Por la tráquea pasa aire hacia los bronquios. Seguí la otra vía, más próxima a la columna."):Frase<5?TEXT("El transductor emite ultrasonidos desde el esófago. La imagen se forma con los ecos que vuelven desde el corazón."):N().Limite,Frase<5?agua:ambar,13.);
        return;
    }
    if(antes){
        Cabecera(p,x,y,w,TEXT("SONDA ESOFÁGICA   /   MODELO"),fallo?TEXT("¿Qué se puede concluir sin señal?"):TEXT("Del trayecto a la imagen"));
        const double alto=h-211.,paso=alto/4.;
        const double progreso=FMath::Clamp(U/.913,0.,1.);
        const TCHAR* nombres[]={TEXT("Boca y faringe"),TEXT("Esófago"),TEXT("Detrás de la tráquea"),TEXT("Vecindad de la aurícula izquierda")};
        const TCHAR* notas[]={TEXT("Ubicá el cabezal en la punta de la sonda."),TEXT("El trayecto digestivo se separa de la vía aérea."),TEXT("El tubo se apoya dentro del esófago."),TEXT("El transductor queda detrás del corazón.")};
        const double cortes[]={0.,.26,.55,.875};
        const double a=x+31.,b=y+104.;
        p.Caja(a-1.,b,2.,paso*3.,surco);
        p.Caja(a-1.,b,2.,paso*3.*FMath::Min(1.,progreso/.875),agua);
        for(int j=0;j<4;j++){
            const double yi=b+j*paso;
            const bool vivo=progreso>=cortes[j],ahora=vivo&&(j==3||progreso<cortes[j+1]);
            p.Caja(a-16.,yi-16.,32.,32.,panel);
            Aro(p,a,yi,13.,vivo?agua:surco,2.);
            p.Txt(a-12.,yi-9.,FString::FromInt(j+1),11.,vivo?agua:tenue,true,24.,1);
            p.Txt(x+78.,yi-17.,nombres[j],16.5,ahora?agua:vivo?papel:gris,true,w-89.);
            p.Txt(x+78.,yi+16.,notas[j],12.8,gris,false,w-94.);
        }
        Ficha(p,x,abajo-124.,w,124.,fallo?TEXT("SIN IMAGEN INTERPRETABLE"):TEXT("TODAVÍA NO HAY UN PLANO CARDÍACO"),
            fallo?TEXT("Sin una vista que permita distinguir la pared, su movimiento queda sin evaluar. Volvemos al punto de referencia."):TEXT("La posición en el dibujo orienta el recorrido. Para distinguir cavidades y válvulas necesitamos un plano reconocible."),ambar,14.);
        return;
    }
    if(Es(TEXT("plano"))){
        Cabecera(p,x,y,w,TEXT("ETE   /   CORTE PUBLICADO"),TEXT("Cómo leer el abanico de ultrasonido"));
        const double h1=h-(cine?196.:201.);
        p.Caja(x,y+68.,w,h1,0x010306);
        const auto r=Cuadro(p,TEXT("Plano.png"),x,y+68.,w,h1);
        const int i=Parte>=0?Parte:Frase<4?0:Frase==4?1:Frase==5?2:3;
        const TCHAR* nombres[]={TEXT("Origen del haz"),TEXT("Aurícula izquierda"),TEXT("Mitral"),TEXT("Ventrículo izquierdo")};
        const double xx[]={.467,.467,.538,.611},yy[]={.041,.253,.488,.645};
        const double u0=r.Left+(r.Right-r.Left)*xx[i],v0=r.Top+(r.Bottom-r.Top)*yy[i];
        if(i==0&&Frase>=2){
            const double s=Frase==2?FMath::Fmod(Local*4.,1.):1.-FMath::Fmod(Local*4.,1.);
            p.Linea2(u0,v0,u0+(r.Right-r.Left)*.148,v0+(r.Bottom-r.Top)*.61,ambar,1.3,.76f);
            Punto(p,u0+s*(r.Right-r.Left)*.148,v0+s*(r.Bottom-r.Top)*.61,ambar,4.5);
        }
        Diana(p,u0,v0,ambar,i==0?11.:16.);
        const double ty=FMath::Clamp(v0+24.,y+108.,y+40.+h1);
        p.Linea2(u0+16.,v0,x+w-164.,ty,ambar,1.3);
        p.Caja(x+w-168.,ty-19.,165.,38.,tinta,.93f);
        p.Txt(x+w-164.,ty-10.,nombres[i],11.5,ambar,true,158.,1);
        p.Txt(x,abajo-126.,TEXT("Torre y Pirri    /    Fig. 3B   ·   CC BY 4.0   ·   Recorte y marcas del atlas"),10.95,gris,false,w);
        if(!cine)for(int j=0;j<4;j++)p.Boton(x+j*(w+6.)/4.,abajo-97.,(w-18.)/4.,38.,nombres[j],TEXT("op.parte.")+FString::FromInt(j),i==j,11.45);
        p.Parrafo(x,abajo-(cine?88.:50.),w,Frase<4?TEXT("El eco tarda más en volver desde tejidos profundos. La profundidad aumenta desde el vértice hacia el arco."):TEXT("La marca indica la misma estructura en dos ejemplos anatómicos. Las coordenadas corresponden a estudios distintos."),cine?15.:12.7,papel,2);
        return;
    }


    if(Es(TEXT("segmento"))){
        const bool poco=Evaluacion>.46;
        Cabecera(p,x,y,w,TEXT("PARED LATERAL   /   SIMULACIÓN"),poco?TEXT("Una zona se desplaza menos"):TEXT("Un punto de referencia"),poco?ambar:agua);
        const double yy=y+135.,hh=h-385.;
        p.Caja(x,yy-47.,w,hh+110.,0x06121D);
        p.Txt(x+22.,yy-33.,TEXT("Acortamiento relativo del modelo"),12.,gris,true,w-40.);
        const double x0=x+50.,an=w-91.;
        for(int i=0;i<5;i++){
            const double t=i*.25;
            p.Linea2(x0,yy+t*hh,x0+an,yy+t*hh,surco);
            p.Linea2(x0+an*t,yy,x0+an*t,yy+hh,surco);
            p.Txt(x0+t*an-28.,yy+hh+10.,Num(t*.8)+TEXT(" s"),11.,gris,false,56.,1);
        }
        p.Txt(x,yy-9.,TEXT("1"),11.,gris,false,40.,1);p.Txt(x,yy+hh-8.,TEXT("0"),11.,gris,false,40.,1);
        for(int k=0;k<2;k++){
            const double escala=k?.12:1.;
            V2 anterior=V2::ZeroVector;
            for(int j=0;j<=120;j++){
                const double u=j/120.;
                V2 pt(x0+an*u,yy+hh*(1.-AstraInjerto::ContraccionETE(.8*u)*escala));
                if(j>0)p.Linea2(anterior.X,anterior.Y,pt.X,pt.Y,k?ambar:agua,k==int(poco)?3.:1.6,k==int(poco)?1.f:.56f);
                anterior=pt;
            }
        }
        const double xx=x0+an*Pulso/.8;
        p.Linea2(xx,yy,xx,yy+hh,papel,1.2);
        Punto(p,xx,yy+hh*(1.-AstraInjerto::ContraccionETE(Reloj)*(poco?.12:1.)),poco?ambar:agua,5.);
        p.Txt(x+20.,yy+hh+38.,TEXT("Referencia"),11.3,agua,true,w*.32);
        p.Txt(x+w*.38,yy+hh+38.,TEXT("Centro de la zona alterada"),11.3,ambar,true,w*.57,2);
        p.Parrafo(x,abajo-171.,w,TEXT("El 1 indica el máximo del movimiento de referencia. En el centro de la zona marcada la animación conserva el 12 % de esa amplitud."),13.5,gris,3);
        if(cine)p.Parrafo(x,abajo-87.,w,Frase<4?TEXT("Se compara el mismo instante de dos versiones del modelo. El trazado ilustra el movimiento programado."):TEXT("El movimiento por sí solo no identifica la causa. El equipo compara el plano, la carga y otras señales."),14.,papel,3);
        else{
            p.Boton(x,abajo-89.,w*.48,37.,TEXT("Referencia"),TEXT("op.var.normal"),!poco,12.);
            p.Boton(x+w*.5,abajo-89.,w*.50,37.,TEXT("Menor movilidad"),TEXT("op.var.menor"),poco,12.);
            p.Txt(x,abajo-33.,TEXT("Instante del latido"),11.8,gris,true,172.);
            Barra(p,x+184.,abajo-21.,w-193.,TEXT("op.var.fase"),Pulso/.8);
        }
        return;
    }
    Cabecera(p,x,y,w,TEXT("ETE   /   VIDEO PUBLICADO"),TEXT("Cuatro cavidades en movimiento"));
    const double relojEco=Manual&&TiempoVideo>=0.?TiempoVideo:Reloj;
    const int cuadro=FMath::Clamp(int(AstraEcoDocente::Vuelta(relojEco,5.44)*25.+1.e-7),0,135);
    const double ht=FMath::Min(h-242.,w*420./768.);
    p.Caja(x,y+68.,w,ht,0x000000);
    Cuadro(p,TEXT(""),x,y+68.,w,ht,cuadro);
    const double yy=y+ht+83.;
    p.Txt(x,yy,TEXT("Jan y cols.   /   Video 2   ·   CC BY 4.0    /    Repetición de 5,44 s"),10.7,gris,false,w);
    const double iy=yy+(cine?43.:71.);
    if(!cine){
        p.Txt(x,yy+31.,TEXT("Fotograma   ")+FString::FromInt(cuadro+1)+TEXT(" / 136"),11.4,gris,true,183.);
        Barra(p,x+198.,yy+42.,w-207.,TEXT("op.var.video"),cuadro/135.);
    }
    Dato(p,x,iy,w*.44,TEXT("MODELO"),TEXT("75 latidos/min"),agua,16.5);
    Dato(p,x+w*.5,iy,w*.50,TEXT("PANTALLA DEL ESTUDIO"),TEXT("104 latidos/min"),azul,16.5);
    p.Parrafo(x,iy+61.,w,TEXT("Otra persona, tras drenaje de un taponamiento cardíaco. Compará la anatomía y el movimiento. Los latidos tienen ritmos distintos."),12.85,papel,3);
    if(cine&&iy+172.<abajo){
        p.Caja(x,abajo-65.,w,1.,surco);
        p.Parrafo(x,abajo-45.,w,Es(TEXT("control"))?TEXT("El video ilustra la técnica. No es una medición del injerto."):TEXT("El abanico muestra ecos. La punta del sector está cerca de la sonda."),12.,azul,2);
    }
}

void OP::Placas(P& p,double x,double y,double w,double h){
    using namespace TintaPuente;
    const double abajo=y+h;
    const bool cine=Cine(p);
    if(!cine&&HabilitaCaso())p.Boton(x+w-204.,y+3.,204.,42.,TEXT("Explorar caso    C"),TEXT("op.estudio.abrir"),true,12.);
    const double tituloW=cine?w:w-215.;
    if(Es(TEXT("inversion"))||Es(TEXT("relectura"))){
        const bool despues=Es(TEXT("relectura"));
        const bool ambos=despues&&Frase>=5;
        const bool otro=!despues&&Frase==4;
        Cabecera(p,x,y,tituloW,TEXT("GONG Y COLS.   /   CASO INDEPENDIENTE"),despues?TEXT("El origen cambia y el flujo se invierte"):TEXT("Un injerto con flujo medio negativo"),ambar);
        const double y0=y+76.;
        const double hh=FMath::Min(h-311.,w*.535);
        const bool anatomia=despues?Frase<4:Frase>=6;
        auto ponerCero=[&](const FSlateRect& r,bool segundo,bool safena,bool mostrarTexto){
            const double u=segundo?.5:0.,v=safena?.542:0.;
            const double an=r.Right-r.Left,al=r.Bottom-r.Top;
            const double yb=r.Top+((safena?954.:478.5)/1051.-v)*al/(safena?.458:.545);
            const double xl=r.Left+((segundo?1070.:121.)/1905.-u)*an*2.;
            p.Linea2(xl,yb,xl+756.*an*2./1905.,yb,0x087486,1.45,.71f);
            if(mostrarTexto){
                Flecha(p,V2(xl+14.,yb-48.),V2(xl,yb-4.),0x077A8C,2.,8.);
                p.Txt(xl+17.,yb-65.,TEXT("Cero"),11.45,0x025768,true);
            }
            const int id=(safena?2:0)+(segundo?1:0);
            const auto& curva=Lector.Registros[id];
            if(!curva.Completa()||ambos)return;
            const double punto=safena?Local-4.:segundo?Local-4.:(Local-2.)*.5;
            if(punto<0.||punto>1.)return;
            const int k=curva.Columna(FMath::SmoothStep(0.,1.,punto));
            const double xx=xl+k*an*2./1905.;
            const double yy=yb-curva.Serie[k]*curva.Px100*.01*al/((safena?.458:.545)*1051.);
            p.Linea2(xx,yy-23.,xx,yy+17.,0x105166,1.35,.8f);
            Aro(p,xx,yy,8.,0x052339,4.);
            Aro(p,xx,yy,8.,curva.Interpolada(k)?ambar:agua,1.9);
        };
        if(anatomia){
            const auto r=Cuadro(p,TEXT("gong_04.png"),x,y0,w,hh,-1,despues?.513:0.,0.,despues?1.:.493,1.);
            // Una región de interés cualitativa. La lámina del artículo es un esquema anatómico.
            const double xf=r.Left+(despues?.415:.494)*(r.Right-r.Left),yf=r.Top+(despues?.355:.127)*(r.Bottom-r.Top);
            Aro(p,xf,yf,hh*.062,0x043244,4.);Aro(p,xf,yf,hh*.062,agua,1.7);
        }else if(ambos){
            const double ancho=(w-8.)*.5;
            ponerCero(Cuadro(p,TEXT("gong_01.png"),x,y0,ancho,hh,-1,0.,0.,.5,.545),false,false,false);
            ponerCero(Cuadro(p,TEXT("gong_01.png"),x+ancho+8.,y0,ancho,hh,-1,.5,0.,1.,.545),true,false,false);
        }else{
            const auto r=Cuadro(p,TEXT("gong_01.png"),x,y0,w,hh,-1,despues?.5:0.,otro?.542:0.,despues?1.:.5,otro?1.:.545);
            if(Frase>=2){
                if(!Lector.Registros[0].Completa())AstraLecturaCaso::Cargar(Lector);
                ponerCero(r,despues,otro,!otro);
            }
        }
        const double yt=y0+hh+9.;
        p.Txt(x,yt,anatomia?TEXT("Fig. 4    /    Esquema del artículo    ·    CC BY 4.0    /    Recorte y círculo añadido"):
            TEXT("Fig. 1   /   TTFM   ·   CC BY 4.0   /   Guía de lectura sin escala de tiempo"),10.9,gris,false,w);
        Dato(p,x,yt+39.,w*.49,despues?TEXT("MAMARIA   /   ANTES"):TEXT("MAMARIA A DESCENDENTE ANTERIOR"),TEXT("−15 mL/min"),sangre);
        Dato(p,x+w*.51,yt+39.,w*.49,despues?TEXT("MAMARIA   /   NUEVO ORIGEN"):TEXT("OTRO INJERTO   /   SAFENA"),despues?TEXT("+49 mL/min"):TEXT("+107 mL/min"),agua);
        FString clave=despues?TEXT("Se mantuvo la unión coronaria. La mamaria pasó a recibir sangre desde un injerto de safena."):TEXT("El eje vertical mide flujo. Por debajo del cero el sentido se invierte. Son dos conductos del mismo paciente.");
        if(!despues&&Frase>=5)clave=TEXT("La presión central superó a la radial izquierda en unos 30 a 40 mmHg. La estrechez estaba antes del origen de la mamaria.");
        if(despues&&Frase>=5)clave=TEXT("Los dos registros usan la misma escala vertical. El cambio de signo muestra el sentido de la corriente media en la mamaria.");
        Ficha(p,x,abajo-116.,w,116.,despues?TEXT("COMPROBACIÓN    /    MISMO CASO"):TEXT("QUÉ HAY QUE COMPARAR"),clave,despues?agua:ambar,13.3);
        return;
    }
    const bool ecg=Es(TEXT("reevaluacion")),despues=Es(TEXT("nitrato"))&&Local>=1.;
    Cabecera(p,x,y,tituloW,TEXT("VYAS Y COLS.   /   CASO INDEPENDIENTE"),ecg?(Frase<2?TEXT("Antes de la angiografía"):TEXT("Evolución según el informe")):despues?TEXT("Tras la nitroglicerina"):TEXT("Un tramo de menor calibre"),ambar);
    const double hh=h-238.;
    p.Caja(x,y+66.,w,hh,0x03090D);
    const bool ambos=despues&&Frase>=3&&Frase<=4;
    if(ecg){
        // Solo se publicó el ECG temprano. V2 ocupa la tercera columna de la segunda fila.
        const double k=Frase==1?FMath::SmoothStep(1.08,1.31,Local)*(1.-FMath::SmoothStep(1.8,2.,Local)):0.;
        const double tam=1.-.61*k,u0=FMath::Clamp(.613-.5*tam,0.,1.-tam),v0=FMath::Clamp(.235-.5*tam,0.,1.-tam);
        const auto caja=Cuadro(p,TEXT("Vyas2.jpg"),x,y+66.,w,hh,-1,u0,v0,u0+tam,v0+tam);
        if(Frase==1){
            const double ancho=caja.Right-caja.Left,alt=caja.Bottom-caja.Top;
            auto recuadro=[&](double l,double t,double b,double alto){
                const double x0=caja.Left+ancho*l,xf=x0+b*ancho,y0=caja.Top+t*alt,yf=y0+alto*alt;
                p.Linea2(x0,y0,xf,y0,0x007F88,1.65);p.Linea2(x0,yf,xf,yf,0x007F88,1.65);
                p.Linea2(x0,y0,x0,yf,0x007F88,1.65);p.Linea2(xf,y0,xf,yf,0x007F88,1.65);
            };
            recuadro((.493-u0)/tam,(.167-v0)/tam,.244/tam,.147/tam);
        }
    }else if(ambos){
        const double ancho=(w-9.)*.5;
        for(int k=0;k<2;k++){
            const double xx=x+(ancho+9.)*k;
            const auto rec=Cuadro(p,k?TEXT("Vyas4.jpg"):TEXT("Vyas3.jpg"),xx,y+82.,ancho,hh-40.);
            p.Txt(xx,rec.Top-29.,k?TEXT("Después"):TEXT("Antes"),13.8,k?agua:ambar,true,ancho,1);
        }
    }else{
        // El recorte conserva las proporciones y sigue la flecha publicada, no el reloj del latido.
        const double k=despues?FMath::SmoothStep(1.56,2.34,Local)*(1.-FMath::SmoothStep(2.71,3.,Local)):
            Es(TEXT("espasmo"))?FMath::SmoothStep(2.69,3.69,Local)*(1.-FMath::SmoothStep(4.97,5.89,Local)):0.;
        const double u=despues?.412:.362,v=despues?.37:.456;
        const double ancho=1.-.535*k,x0=FMath::Clamp(u-.5*ancho,0.,1.-ancho),y0=FMath::Clamp(v-.5*ancho,0.,1.-ancho);
        const auto caja=Cuadro(p,despues?TEXT("Vyas4.jpg"):TEXT("Vyas3.jpg"),x,y+66.,w,hh,-1,x0,y0,x0+ancho,y0+ancho);
        if(k>.04){
            const double xx=caja.Left+(u-x0)*(caja.Right-caja.Left)/ancho,yy=caja.Top+(v-y0)*(caja.Bottom-caja.Top)/ancho;
            Aro(p,xx,yy,16.+18.*k,0x021827,4.,float(k));
            Aro(p,xx,yy,16.+18.*k,agua,1.95,float(k));
        }
    }
    const double yc=abajo-164.;
    p.Txt(x,yc,ecg?(Frase==1?TEXT("V2   ·   Segunda fila, tercera columna   /   Fig. 2   ·   CC BY 4.0"):
        Frase<2?TEXT("ECG de las primeras dos horas   /   Fig. 2   ·   CC BY 4.0"):TEXT("Se conserva el ECG inicial   /   Fig. 2   ·   CC BY 4.0")):
        ambos?TEXT("Fig. 3 y 4   ·   Distinta proyección   /   CC BY 4.0"):despues?TEXT("Fig. 4    /    Recorte y guía de lectura    ·    CC BY 4.0"):TEXT("Fig. 3    /    Recorte y guía de lectura    ·    CC BY 4.0"),11.2,gris,false,w,1);
    if(ecg){
        p.Caja(x,abajo-122.,w,122.,pizarra);
        const TCHAR* fases[]={TEXT("Primeras dos horas"),TEXT("Día siguiente"),TEXT("Seguimiento")};
        const TCHAR* efectos[]={TEXT("Cambios en el ECG"),Frase<2?TEXT("Volvió la angina"):TEXT("Dolor y ST alterado"),TEXT("Nueva cirugía y alta")};
        const int ahora=Frase<2?0:Frase<4?1:2;
        for(int i=0;i<3;i++){
            const double xa=x+14.+i*w/3.;
            p.Caja(xa,abajo-102.,w/3.-28.,3.,i==ahora?ambar:surco);
            p.Txt(xa,abajo-83.,fases[i],11.5,i==ahora?ambar:gris,true,w/3.-29.);
            p.Txt(xa,abajo-56.,efectos[i],13.,papel,true,w/3.-30.);
        }
    }else{
        const bool cambio=despues&&Frase>=3;
        Ficha(p,x,abajo-126.,w,126.,cambio?TEXT("CAMBIÓ LA PROYECCIÓN"):TEXT("SEGUÍ LA FLECHA ROJA"),
            cambio?TEXT("La mirada es cualitativa. Los alambres esternales ayudan a reconocer el cambio de ángulo entre las dos imágenes."):despues?TEXT("Los autores describieron alivio del espasmo. Una imagen inmediata no permite anticipar si la mejoría se va a mantener."):TEXT("El contraste dibuja la luz de la mamaria. El modelo muestra una explicación del estrechamiento descrito en el caso."),ambar,cine?14.:13.65);
    }
}
