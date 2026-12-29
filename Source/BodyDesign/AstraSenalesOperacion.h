#pragma once
#include "AstraOperacionTinta.h"
namespace AstraSenalesOperacion {
using namespace TintaPuente;
using Guia=FAstraOperacion;
inline double Fase(double t){return t-FMath::FloorToDouble(t);}
inline void Monitor(const Guia& o,Pintor& p,double x,double y,double w,double h){
    Franja(p,x,y,w,TEXT("MONITOR   /   SEÑALES SIMULADAS"),TEXT("3,2 s   ·   4 latidos"));
    const double paso=(h-38.)/3.,ox=x+151.,ancho=w-159.,alto=paso-10.;
    constexpr uint32 colores[]={agua,sangre,azul};
    const TCHAR* nombres[]={TEXT("ECG"),TEXT("Presión aórtica"),TEXT("Pulso óptico")};
    const TCHAR* datos[]={TEXT("75 latidos/min"),TEXT("Media   95 mmHg"),TEXT("SpO₂   97 %")};
    const int32 n=362;
    const double t=o.Reloj;
    for(int i=0;i<3;i++){
        const double yi=y+39.+paso*i,y0=yi+3.;
        const bool marcado=(o.Frase==2&&i!=2)||((o.Frase==3||o.Frase==4)&&i==2);
        p.Caja(x,yi,w,paso-4.,marcado?0x132B37:0x06141E);
        p.Caja(x,yi,2.,paso-4.,colores[i]);
        p.Txt(x+13.,yi+paso*.11,nombres[i],12.3,colores[i],true,132.);
        p.Txt(x+13.,yi+paso*.50,datos[i],11.45,papel,true,131.);
        for(int j=0;j<5;j++)p.Linea2(ox+ancho*j*.25,y0,ox+ancho*j*.25,y0+alto,surco,1.);
        for(int j=1;j<4;j++)p.Linea2(ox,y0+alto*j*.25,ox+ancho,y0+alto*j*.25,surco,1.,.44f);
        V2 antes(0.);
        for(int j=0;j<=n;j++){
            const double f=double(j)/n,s=.8*Fase((t-3.2*(1.-f))/.8);
            const double pul=.8*Fase((s-.12)/.8);
            // La onda óptica es esquemática y tiene su propio retardo. Su altura no codifica la SpO₂.
            const double g=i==0?.28+.58*AstraLatido::Trazo(s):
                i==1?(o.Base.En(s).Aorta-57.)/83.:
                .10+.78*AstraLatido::Pulso(pul,.25,.355,.54)+.27*AstraLatido::Pulso(pul,.43,.53,.76);
            const V2 pt(ox+ancho*f,y0+alto*(1.-FMath::Clamp(g,.015,.985)));
            if(j)p.Linea2(antes.X,antes.Y,pt.X,pt.Y,colores[i],1.86,.92f);
            antes=pt;
        }
        Punto(p,antes.X,antes.Y,colores[i],3.);
    }
}
inline void TiempoTransito(const Guia& o,Pintor& p,double x,double y,double w,double h){
    Franja(p,x,y,w,TEXT("ULTRASONIDO EN DOS SENTIDOS"),TEXT("Tiempo ampliado"));
    const double x0=x+12.,y0=y+42.,f=.51*w,altura=h-85.;
    const double v=Fase(o.Reloj/3.85);
    const double a=x0+f*.18,r=x0+f*.5,b=x0+f*.82;
    const double u=y0+altura*.193,d=y0+altura*.825,medio=(u+d)*.5;
    p.Caja(x0,u,f,d-u,0x482125);
    p.Caja(x0,u,f,4.,0xA95A50);p.Caja(x0,d-4.,f,4.,0xA95A50);
    p.Caja(a-25.,u-13.,50.,13.,azul);p.Caja(b-25.,u-13.,50.,13.,azul);
    p.Caja(r-43.,d,86.,9.,gris);
    for(int j=0;j<3;j++)Flecha(p,V2(a-31.+j*.31*f,medio),V2(a+3.+j*.31*f,medio),0xF4B2A4,1.75,7.);
    p.Txt(x0,y0-4.,TEXT("Transductor A"),11.8,azul,true,.37*f,1);
    p.Txt(x0+.63*f,y0-4.,TEXT("Transductor B"),11.8,azul,true,.37*f,1);
    p.Txt(x0,d+11.,TEXT("Reflector"),11.35,gris,true,f,1);
    const V2 va(a,u),vr(r,d),vb(b,u);
    const double px=x0+f+28.,ancho=w-f-54.;
    for(int i=0;i<2;i++){
        const double dur=i?.82:.58,desp=i?4.:-4.;
        const auto inicio=i?vb:va,fin=i?va:vb;
        const uint32 c=i?ambar:agua;
        const double z=FMath::Clamp((v-.075)/dur,0.,1.);
        const V2 pt=z<.5?FMath::Lerp(inicio,vr,z*2.):FMath::Lerp(vr,fin,z*2.-1.);
        p.Linea2(inicio.X+desp,u,vr.X+desp,d,c,1.7,.85f);p.Linea2(vr.X+desp,d,fin.X+desp,u,c,1.7,.85f);
        Aro(p,pt.X+desp,pt.Y,5.6,c,2.4);Punto(p,pt.X+desp,pt.Y,c,3.8);
        const double yj=y0+altura*(.06+i*.49);
        p.Txt(px,yj,i?TEXT("B → A    ·    En contra"):TEXT("A → B    ·    A favor"),12.,c,true,ancho);
        p.Caja(px,yj+31.,ancho,3.,surco);
        p.Caja(px,yj+30.,ancho*z*dur/.82,5.,c);Punto(p,px+ancho*z*dur/.82,yj+32.,c,4.);
    }
    p.Txt(x,y+h-23.,TEXT("Se exagera la diferencia para ver qué pulso llega primero."),12.3,gris,false,w,1);
}


inline void Hemostasia(const Guia& o,Pintor& p,double x,double y,double w,double h){
    const bool neutral=o.Es(TEXT("balance"));
    Franja(p,x,y,w,neutral?TEXT("REEVALUAR LA COAGULACIÓN"):TEXT("ANTICOAGULACIÓN"),TEXT("Mecanismo ilustrado"));
    const double ac=(w-96.)/3.,av=ac+48.,t=y+43.,alt=FMath::Min(76.,h*.33),m=t+alt*.5;
    auto bloque=[&](int i,const FString& linea,const FString& leyenda,uint32 c){
        const double l=x+av*i;
        p.Caja(l,t,ac,alt,pizarra);
        p.Caja(l,t,ac,2.,c);
        p.Txt(l+8.,t+alt*.19,linea,13.45,papel,true,ac-16.,1);
        p.Txt(l+8.,t+alt*.56,leyenda,11.5,c,false,ac-16.,1);
    };
    auto enlace=[&](int i,uint32 c,bool bloquea){
        const double a=x+ac+av*i+6.,b=a+36.;
        if(bloquea){
            p.Linea2(a,m,b,m,c,1.86);p.Linea2(b,m-10.,b,m+10.,c,2.48);
        }else Flecha(p,V2(a,m),V2(b,m),c,1.76,7.);
        const double f=Fase(o.Reloj*.53-i*.48);
        Punto(p,a+(b-a-3.)*f,m,c,3.);
    };
    if(neutral){
        bloque(0,TEXT("Protamina"),TEXT("Se une a la heparina"),azul);
        bloque(1,TEXT("Heparina"),TEXT("Efecto neutralizado"),agua);
        bloque(2,TEXT("Nueva lectura"),TEXT("Evaluar respuesta"),ambar);
        enlace(0,azul,false);enlace(1,ambar,false);
    }else{
        bloque(0,TEXT("Heparina"),TEXT("Potencia la inhibición"),azul);
        bloque(1,TEXT("Antitrombina"),TEXT("Proteína reguladora"),agua);
        bloque(2,TEXT("Trombina y Xa"),TEXT("Menor actividad"),ambar);
        enlace(0,azul,false);enlace(1,ambar,true);
    }
    const double v=t+alt+14.,g=(w-15.)*.5;
    if(neutral){
        Ficha(p,x,v,g,h-(v-y),TEXT("COAGULACIÓN"),TEXT("¿Cómo cambió la prueba tras la reversión?"),azul,13.);
        Ficha(p,x+g+15.,v,g,h-(v-y),TEXT("SANGRADO"),TEXT("¿Qué se observa en el campo y cómo evoluciona?"),ambar,13.);
    }else{
        Ficha(p,x,v,g,h-(v-y),TEXT("TIEMPO   /   SEGUNDOS"),TEXT("Tiempo de coagulación activado en una muestra de sangre."),azul,12.8);
        Ficha(p,x+g+15.,v,g,h-(v-y),TEXT("CAUDAL   /   mL POR MINUTO"),TEXT("Volumen de sangre por unidad de tiempo en el injerto."),agua,12.8);
    }
}
inline void Seguimiento(const Guia& o,Pintor& p,double x,double y,double w,double h){
    Franja(p,x,y,w,TEXT("VIGILANCIA EN EL TIEMPO"),TEXT("Señales complementarias"));
    const double alto=(h-33.)/3.,c1=w*.25,c2=w*.42;
    struct R{const TCHAR* nombre;const TCHAR* dato;const TCHAR* alcance;uint32 color;};
    const R lista[]={
        {TEXT("Corazón"),TEXT("Ritmo y presión"),TEXT("Comparar con el estado previo"),sangre},
        {TEXT("Pulmones"),TEXT("Ventilación y oxigenación"),TEXT("Evaluar el intercambio de gases"),azul},
        {TEXT("Riñones"),TEXT("Orina y creatinina"),TEXT("Observar tendencias y plazos"),agua}
    };
    const int enfasis=o.Frase<2?0:o.Frase<4?1:2;
    for(int i=0;i<3;i++){
        const auto& r=lista[i];const double y0=y+40.+alto*i,cy=y0+alto*.5-15.;
        const bool activo=o.Frase>=5||i==enfasis;
        p.Caja(x,y0,w,alto-8.,activo?pizarra:0x09131E);p.Caja(x,y0,3.,alto-8.,r.color);
        p.Txt(x+15.,cy,r.nombre,13.25,r.color,true,c1-20.);
        p.Txt(x+c1,cy,r.dato,12.5,activo?papel:gris,true,c2-37.);
        Flecha(p,V2(x+c1+c2-35.,cy+8.),V2(x+c1+c2-12.,cy+8.),activo?r.color:surco);
        p.Txt(x+c1+c2,cy,r.alcance,12.2,gris,false,w-c1-c2-10.);
    }
}
inline void Drenaje(const Guia& o,Pintor& p,double x,double y,double w,double h){
    Franja(p,x,y,w,TEXT("DRENAJE TEMPORAL   /   FUNCIÓN"),TEXT("Esquema externo"));
    const double yy=y+51.,alto=h-71.,l=x+.54*w;
    const double cx=x+.14*w,cy=yy+.42*alto;
    auto curva=[&](double t){
        const double z=1.-t;
        return V2(cx,cy)*(z*z*z)+V2(x+.29*w,yy-.04*alto)*(3.*z*z*t)+V2(l,yy-.13*alto)*(3.*z*t*t)+V2(l,yy+.61*alto)*(t*t*t);
    };
    const double d=FMath::Min(45.,alto*.28);
    Aro(p,cx,cy,d+1.,0x773845,8.);Aro(p,cx,cy,d-8.,0x411B26,12.);
    for(int k=0;k<2;k++)for(int i=1;i<=65;i++){
        auto u=curva((i-1.)/65.),v=curva(i/65.);
        p.Linea2(u.X,u.Y,v.X,v.Y,k?0x59434A:0x99C5D4,k?8.:12.);
    }
    const double iz=l-43.,bajo=yy+alto*.88;
    p.Caja(iz,cy+1.,86.,bajo-cy,0x183547);p.Caja(iz+3.,cy+4.,80.,bajo-cy-7.,tinta);
    p.Caja(iz+3.,bajo-20.,80.,17.,0x9E4640);
    p.Linea2(l,cy,l,yy+.59*alto,0x99C5D4,9.);
    for(int i=0;i<3;i++){
        double f=Fase(o.Reloj*.18+i/3.);
        auto v=curva(f*.88);Punto(p,v.X,v.Y,0xFF9C84,3.3);
    }
    p.Txt(x,yy+alto*.86,TEXT("Zona operada"),12.,papel,true,w*.28,1);
    p.Txt(x+.23*w,yy+alto*.55,TEXT("Tubo"),11.5,azul,true,w*.16,1);
    p.Txt(x+.665*w,yy+.22*alto,TEXT("Recipiente"),14.,agua,true,w*.33);
    p.Parrafo(x+.665*w,yy+.22*alto+31.,w*.33,TEXT("Permite observar el líquido que se reúne con el tiempo."),12.8,papel,4);
}
inline bool Dibujar(const Guia& o,Pintor& p,double x,double y,double w,double h){
    if(o.Es(TEXT("preparacion")))Monitor(o,p,x,y,w,h);
    else if(o.Es(TEXT("sensor")))TiempoTransito(o,p,x,y,w,h);
    else if(o.Es(TEXT("heparina"))||o.Es(TEXT("balance")))Hemostasia(o,p,x,y,w,h);
    else if(o.Es(TEXT("vigilancia")))Seguimiento(o,p,x,y,w,h);
    else if(o.Es(TEXT("cierre"))&&(o.Frase==1||o.Frase==2))Drenaje(o,p,x,y,w,h);
    else return false;
    return true;
}
}
