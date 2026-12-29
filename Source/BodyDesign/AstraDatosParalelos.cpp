#include "AstraPanelParalelo.h"
#include "AstraPlanoParalelo.h"

namespace AstraLienzoParalelo {
static const TCHAR* Rama(int i){return i==1?TEXT("B   /   Cambio"):i==2?TEXT("C   /   Cambio parcial"):TEXT("A   /   Referencia");}
static void TiempoModelo(D& d,P& p,double x,double y,double an,double al,double gx,double gw){
    double base=y+al-39.;
    for(int t=0;t<=60;t+=12){
        const double px=gx+t*gw/60.;
        p.Caja(px-.5,base-5.,1.4,7.,Suave);
        p.Txt(px-32.,base+5.,FString::FromInt(t)+TEXT(" s"),11.3,Texto2,false,64.,1);
    }
    if(p.A.Grabador)p.Txt(x+2.,base+5.,TEXT("Tiempo del ensayo"),11.3,Texto2,false,gx-x-45.);
    else{
        p.Txt(x+2.,base+5.,TEXT("Arrastrá el reloj"),11.3,Menta,false,gx-x-38.);
        p.Hit(gx,base-25.,gw,54.,TEXT("ver.par.reloj"));
    }
    const double tiempo=gx+d.Segundos*gw/60.;
    Punto(p,tiempo,base-4.,6.,Menta);
}
static void RamaYTiempo(D& d,P& p,double x,double y,double an){
    const int caso=d.Valor(TEXT("caso")),grupo=d.Grupo();
    const bool video=p.A.Grabador.IsValid();
    const FString titulo=video?d.Texto(TEXT("ejercicio")):TEXT("Ensayo   /   ")+d.Texto(TEXT("ejercicio"));
    Titulo(p,x,y,an,titulo,TEXT("RELOJ DEL MODELO     ")+Num(d.Segundos,1)+TEXT(" s"),Menta);
    const bool glucosa=caso==AstraContraste::NCasos;
    double v=D::Entrada(caso,grupo,d.Segundos);
    FString unidad=glucosa?TEXT("×"):AstraContraste::Caso(caso).Unidad;
    const int dec=glucosa?2:AstraContraste::Caso(caso).Decimales;
    FString etiqueta=glucosa?TEXT("Ajuste"):AstraContraste::Caso(caso).Entrada;
    p.Txt(x+2.,y+60.,etiqueta+TEXT("    ")+Num(v,dec)+TEXT(" ")+unidad,13.6,Texto2,true,an*.51);
    if(video){
        p.Txt(x+an*.52,y+60.,Rama(grupo),13.4,Tintas[grupo],true,.48*an-4.,2);
    }else{
        const double step=.46*an/3.;
        const TCHAR* texto[]={TEXT("A   Inicio"),TEXT("B   Cambio"),TEXT("C   Parcial")};
        for(int i=0;i<3;i++)p.Boton(x+.54*an+step*i,y+52.,step-4.,36.,texto[i],
          TEXT("ver.par.rama.")+FString::FromInt(i),grupo==i,11.1,grupo==i?Menta:Texto2);
    }
}
}
void FAstraParalelo::PintarMedida(FAstraPintor& p,double x,double y,double an,double al){
    using namespace AstraLienzoParalelo;
    const bool video=p.A.Grabador.IsValid();
    const auto& m=Serie(Valor(TEXT("caso")),Grupo());
    RamaYTiempo(*this,p,x,y,an);
    const double top=y+100.,dy=(al-161.)/3.,gx=x+an*.353,gw=an*.614;
    const int actual=FMath::Clamp(UltimoCuadro,0,int(m.Num()-1));
    int resalta=SenalLibre>=0?SenalLibre:Valor(TEXT("foco"));
    const double pos=gx+Segundos/60.*gw;
    const FString datos[]={Texto(TEXT("uno")),Texto(TEXT("dos")),Texto(TEXT("tres"))};
    for(int k=0;k<3;++k){
        const auto* s=Canal(datos[k]);if(!s)continue;
        double ty=top+k*dy,bajo=ty+dy-17.,g=dy-37.;
        auto sy=[&](double numero){return bajo-g*FMath::Clamp((numero-s->Minimo)/(s->Maximo-s->Minimo),.0,1.);};
        const uint32 c=Tintas[k];
        bool sub=k==resalta;
        p.Caja(x,ty,an,1.,Trazo);
        if(sub){
            p.Caja(x,ty,an,dy-1.,0x173243,.56f);
            p.Caja(x,ty+7.,3.,dy-14.,c);
        }else if(!video&&Encima(p,x,ty,gx-x-42.,dy))p.Caja(x,ty,gx-x-42.,dy,Hoja2);
        p.Txt(x+14.,ty+.14*dy,s->Titulo,13.4,sub?Blanco:Texto2,true,gx-x-62.);
        double valor=s->Leer(m[actual]);
        p.Txt(x+14.,ty+.352*dy,Num(valor,s->Decimales),23.3,c,true,gx-x-74.);
        p.Txt(x+15.,ty+.694*dy,FString(s->Unidad).Len()?s->Unidad:TEXT("Escala de pH"),11.9,Texto2,false,gx-x-60.);
        if(!video)p.Hit(x,ty,gx-x-44.,dy,TEXT("ver.par.canal.")+FString::FromInt(k));
        int prec=datos[k]==TEXT("ph")?2:s->Maximo<=2.?1:0;
        p.Txt(gx-53.,bajo-g-9.,Num(s->Maximo,prec),10.4,Suave,false,44.,2);
        p.Txt(gx-53.,bajo-9.,Num(s->Minimo,prec),10.4,Suave,false,44.,2);
        for(int j=0;j<=5;j++)p.Linea2(gx+gw*j/5.,bajo,gx+gw*j/5.,bajo-g,Trazo,1.);
        for(int j=0;j<=2;j++)p.Linea2(gx,bajo-g*j/2.,gx+gw,bajo-g*j/2.,Trazo,1.);
        const double ref=sy(s->Leer(m[0]));
        for(int i=0;i<32;++i)p.Linea2(gx+i*gw/32.,ref,gx+(i+.45)*gw/32.,ref,Suave,1.,.48f);
        for(int i=1;i<=actual;++i){
            const double px0=gx+(i-1)*gw/(m.Num()-1),px1=gx+i*gw/(m.Num()-1);
            const double py0=sy(s->Leer(m[i-1])),py1=sy(s->Leer(m[i]));
            p.Linea2(px0,py0,px1,py1,c,sub?2.85:2.15);
        }
    }
    p.Linea2(pos,top+2.,pos,y+al-45.,Blanco,1.3,.81f);
    for(int k=0;k<3;++k){
        const auto* s=Canal(datos[k]);if(!s)continue;
        const double u=(s->Leer(m[actual])-s->Minimo)/(s->Maximo-s->Minimo);
        const double py=top+(k+1.)*dy-17.-(dy-37.)*FMath::Clamp(u,.0,1.);
        Punto(p,pos,py,7.2,Base);Punto(p,pos,py,4.7,Tintas[k]);
    }
    TiempoModelo(*this,p,x,y,an,al,gx,gw);
}
void FAstraParalelo::PintarReparto(FAstraPintor& p,double x,double y,double an,double al){
    using namespace AstraLienzoParalelo;
    const bool flujo=Texto(TEXT("uno"))==TEXT("flujo");
    const auto& q=Muestra(Valor(TEXT("caso")),Grupo(),Segundos);
    const auto& t=q.tejidos.datos;
    const auto& r=q.rinon.datos;
    const double suma=flujo?q.corazon.datos.gasto*1000.:t.consumo;
    const auto elige=[&](const AstraVital::FLecho& lecho){return flujo?lecho.mlMin:lecho.consumo;};
    const double val[]={elige(t.musculo),flujo?r.sangre:r.consumo,elige(t.cerebro),elige(t.miocardio),elige(t.higadoDigestivo),elige(t.otros)};
    const uint32 color[]={Menta,Celeste,Ambar,Coral,Lila,0x92ADA5};
    const TCHAR* nombre[]={TEXT("Músculo"),TEXT("Riñones"),TEXT("Cerebro"),TEXT("Miocardio"),TEXT("Hígado y digestión"),TEXT("Otros tejidos")};
    const double bar=x+.337*an,ab=.46*an,top=y+114.,paso=(al-188.)/6.;
    Titulo(p,x,y,an,flujo?TEXT("Volumen de sangre   /   mL por minuto"):TEXT("Consumo de O₂   /   mL por minuto"),TEXT("MODELO     ")+Num(Segundos,1)+TEXT(" s"));
    p.Txt(x+3.,y+54.,flujo?TEXT("Gasto total"):TEXT("Consumo total"),14.5,Texto2,true,an*.318);
    p.Txt(bar,y+49.,Num(suma,1)+TEXT(" mL/min"),20.,Blanco,true,.34*an);
    p.Txt(x+.715*an,y+56.,Rama(Grupo()),13.,Menta,true,.28*an,2);
    double cant=x;
    for(int i=0;i<6;i++){
        const double py=top+i*paso;
        const double largo=an*val[i]/FMath::Max(1.,suma);
        p.Caja(cant,y+89.,FMath::Max(.1,largo-1.),10.,color[i]);cant+=largo;
        p.Caja(x,py+paso-1.,an,1.,Trazo);
        p.Caja(x+4.,py+.42*paso,8.,8.,color[i]);
        p.Txt(x+24.,py+paso*.5-12.,nombre[i],13.7,Blanco,true,bar-x-34.);
        p.Caja(bar,py+paso*.5-5.,ab,10.,0x193443);
        p.Caja(bar,py+paso*.5-5.,ab*val[i]/(flujo?5000.:250.),10.,color[i]);
        p.Txt(x+an*.82,py+paso*.5-14.,Num(val[i],1),16.,color[i],true,.172*an,2);
    }
    TiempoModelo(*this,p,x,y,an,al,bar,.621*an);
}


void FAstraParalelo::PintarComparacion(FAstraPintor& p,double x,double y,double an,double al){
    using namespace AstraLienzoParalelo;
    const Q* muestras[]={&Muestra(2,0,60.),&Muestra(2,1,60.),&Muestra(3,1,60.)};
    const TCHAR* encabezado[]={TEXT("Referencia"),TEXT("Menos Hb"),TEXT("Menor bombeo")};
    const TCHAR* indices[]={TEXT("uno"),TEXT("dos"),TEXT("tres")};
    const double pri=.337*an,dc=(an-pri)/3.,alto=(al-198.)/3.;
    Titulo(p,x,y,an,TEXT("Tres ensayos separados"),TEXT("MEDICIÓN DEL MODELO   /   60 s"));
    p.Txt(x+12.,y+78.,TEXT("Variable y unidad"),13.5,Texto2,true,pri-14.);
    for(int j=0;j<3;j++){
        const double tx=x+pri+dc*j;
        p.Caja(tx+4.,y+57.,dc-8.,3.,Tintas[j]);
        p.Txt(tx+6.,y+77.,encabezado[j],14.,Tintas[j],true,dc-12.,1);
    }
    const int foco=Valor(TEXT("foco"));
    for(int k=0;k<3;k++){
        const auto* s=Canal(Texto(indices[k]));if(!s)continue;
        const double ty=y+114.+k*alto;
        const bool activo=k==foco;
        p.Caja(x,ty,an,1.,Trazo);
        if(activo||(!p.A.Grabador&&Encima(p,x,ty,an,alto))){
            p.Caja(x,ty+1.,an,alto-1.,0x153441);
            p.Caja(x,ty,3.,alto,Menta);
        }
        if(!p.A.Grabador)p.Hit(x,ty,an,alto,TEXT("ver.par.canal.")+FString::FromInt(k));
        p.Txt(x+13.,ty+alto*.5-29.,s->Titulo,14.3,activo?Blanco:Texto2,true,pri-29.);
        p.Txt(x+13.,ty+alto*.5+3.,s->Unidad,13.,Texto2,false,pri-29.);
        const double v0=FMath::Max(.00001,s->Leer(*muestras[0]));
        const double margen=.113*dc,ancho=dc-2.*margen;
        for(int j=0;j<3;j++){
            double tx=x+pri+dc*j,v=s->Leer(*muestras[j]),top=ty+alto*.5;
            p.Txt(tx+6.,top-33.,Num(v,s->Decimales),22.,Blanco,true,dc-12.,1);
            p.Caja(tx+margen,top+19.,ancho,5.,Trazo);
            p.Caja(tx+margen,top+19.,ancho*FMath::Clamp(v/(1.08*v0),.0,1.),5.,Tintas[j]);
            p.Caja(tx+margen+ancho/1.08-.5,top+15.,1.2,13.,Blanco);
        }
    }
    p.Caja(x,y+al-81.,an,1.,Trazo);
    p.Txt(x+12.,y+al-65.,TEXT("La marca blanca indica el valor de referencia de cada fila."),13.4,Texto2,false,an-24.);
    p.Txt(x+12.,y+al-34.,TEXT("Entrega de O₂  =  gasto cardíaco  ×  contenido arterial  ×  10 dL/L"),13.8,Menta,true,an-24.);
}

void FAstraParalelo::PintarClinica(FAstraPintor& p,double x,double y,double an,double al){
    using namespace AstraLienzoParalelo;
    const bool interactivo=!p.A.Grabador;
    Titulo(p,x,y,an,Texto(TEXT("fuente")),TEXT("LECTURA DEL ESTUDIO"),Lila);
    const TCHAR* eventos[]={TEXT("ver.par.patologia"),TEXT("ver.par.intervencion"),TEXT("ver.par.trabajo")};
    const TCHAR* rotulos[]={TEXT("PATOLOGÍA"),TEXT("INTERVENCIÓN RELACIONADA"),TEXT("QUÉ SE MIDIÓ EN EL TRABAJO")};
    const TCHAR* ix[]={TEXT("uno"),TEXT("dos"),TEXT("tres")};
    const double ypos[]={y+55.,y+55.+.167*al,y+55.+.361*al,y+55.+.633*al};
    const uint32 cols[]={Coral,Celeste,Lila};
    for(int i=0;i<3;i++){
        const double py=ypos[i],dy=ypos[i+1]-py-7.;
        const bool mouse=interactivo&&Encima(p,x,py,an,dy);
        p.Caja(x,py,an,dy,mouse?0x183C4E:Hoja2);
        p.Caja(x,py,3.,dy,cols[i]);
        p.Txt(x+19.,py+9.,rotulos[i],12.4,cols[i],true,an-194.);
        if(interactivo){
            p.Txt(x+an-156.,py+9.,TEXT("Ver en red   ›"),12.,mouse?Menta:Texto2,true,135.,2);
            p.Hit(x,py,an,dy,eventos[i]);
        }
        p.Parrafo(x+19.,py+36.,an-39.,Texto(ix[i]),i?15.3:17.,Blanco,i==2?3:2,false,i<2);
    }
    Sello(p,x+3.,ypos[3]+7.,an-7.,TEXT("CÓMO INTERPRETARLO"),Ambar);
    p.Parrafo(x+18.,ypos[3]+38.,an-34.,Texto(TEXT("limite")),14.4,Texto2,4);
}

void FAstraParalelo::PintarLamina(FAstraPintor& p,double x,double y,double an,double al){
    using namespace AstraLienzoParalelo;
    const FString etiquetas[]={Texto(TEXT("uno")),Texto(TEXT("dos")),Texto(TEXT("tres"))};
    const FString modo=Texto(TEXT("modo"));
    if(modo==TEXT("detalle")){
        Titulo(p,x,y,an,Texto(TEXT("guia")),TEXT("ACERCAMIENTO    /    ")+Texto(TEXT("pelicula")));
        double alto=FMath::Min(an*.5,al-165.),ancho=alto*2.,b=y+53.;
        p.Caja(x,b,an,alto,0x03090F);
        if(Inserto&&Inserto->Listo()){
            Inserto->Pintar(p,x+(an-ancho)*.5,b,ancho,alto);
            if(Inserto->Cantidad()==1)Sello(p,x+22.,b+14.,an-45.,TEXT("FOTOGRAMA DE REVISIÓN"),Ambar);
        }else{
            Sello(p,x+31.,b+.3*alto,an-63.,TEXT("REFERENCIA DEL ATLAS"),Menta);
            p.Parrafo(x+31.,b+.3*alto+45.,an-63.,TEXT("El acercamiento no está disponible en esta copia. Podés seguir su explicación en la red de la aplicación."),16.5,Texto2,4);
        }
        const double bajo=b+alto+16.,dx=(an-26.)/3.;
        for(int j=0;j<3;j++){
            const double px=x+(dx+13.)*j;
            const double t=FMath::Clamp(3.*Fase-j,.0,1.);
            p.Caja(px,bajo,dx,3.,Trazo);
            if(t>.001)p.Caja(px,bajo,dx*t,3.,Tintas[j]);
            p.Txt(px,bajo+13.,Dos(j+1),12.1,Tintas[j],true,35.);
            p.Parrafo(px,bajo+37.,dx-3.,etiquetas[j],13.7,Blanco,3,false,true);
        }
        return;
    }
    const bool bucle=modo==TEXT("red");
    const bool memoria=bucle&&N+1<Fichas.Num();
    const FString et=bucle?(memoria?TEXT("Control de la ventilación"):TEXT("Del flujo al consumo")):Texto(TEXT("nota"));
    Titulo(p,x,y,an,et,bucle?TEXT("PASO DE CÁLCULO   /   10 ms"):TEXT("EVIDENCIA EXPERIMENTAL"),bucle?Menta:Celeste);
    const double alto=al-153.,bloque=alto/3.,r=x+52.,iz=x+100.;
    const double reloj=FMath::Min(2.99,Fase*3.);
    for(int i=0;i<3;i++){
        const double cy=y+58.+(i+.5)*bloque;
        const bool activo=i==int(reloj);
        if(i<2){
            Enlace(p,r,cy+21.,r,cy+bloque-23.,Trazo,2.);
            if(activo)Punto(p,r,cy+21.+(reloj-i)*(bloque-44.),4.,Tintas[i]);
        }
        p.Caja(iz,cy-bloque*.38,an-135.,bloque*.76,activo?0x1B3A49:Hoja2);
        p.Caja(iz,cy-bloque*.38,3.,bloque*.76,Tintas[i]);
        Punto(p,r,cy,18.5,activo?Tintas[i]:Trazo);
        p.Txt(r-17.,cy-11.4,Dos(i+1),13.4,activo?Base:Blanco,true,34.,1);
        p.Txt(iz+28.,cy-18.,etiquetas[i],21.4,activo?Blanco:Texto2,true,an-188.);
    }
    p.Caja(x,y+al-86.,an,1.,Trazo);
    if(memoria){
        const double yc=y+58.+bloque*.5,fin=yc+2.*bloque;
        p.Linea2(r-21.,fin,x+6.,fin,Ambar,1.6);
        p.Linea2(x+6.,fin,x+6.,yc,Ambar,1.6);
        Enlace(p,x+6.,yc,r-21.,yc,Ambar,1.6);
        p.Txt(x+10.,y+al-65.,TEXT("La flecha ámbar usa un valor guardado del paso anterior."),14.,Ambar,true,an-20.);
        p.Txt(x+10.,y+al-34.,TEXT("La duración del paso es distinta del tiempo de respuesta del organismo."),13.,Texto2,false,an-20.);
    }else if(bucle){
        p.Txt(x+10.,y+al-65.,TEXT("Del órgano a la evidencia"),14.,Menta,true,an-20.);
        p.Txt(x+10.,y+al-34.,TEXT("Seguí cada variable en Dependencias y consultá los estudios en la red."),13.,Texto2,false,an-20.);
    }else{
        p.Txt(x+10.,y+al-65.,Texto(TEXT("fuente")),14.,Celeste,true,an-20.);
        p.Txt(x+10.,y+al-34.,TEXT("El grupo, la actividad y el territorio medido definen el alcance del resultado."),13.,Texto2,false,an-20.);
    }
}