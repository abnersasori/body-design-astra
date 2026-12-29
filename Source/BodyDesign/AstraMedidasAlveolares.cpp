#include "AstraViajeOxigeno.h"
#include "AstraPanelParalelo.h"

namespace AstraTrabajoDeMembrana {
using namespace AstraLienzoParalelo;
constexpr double RT=8.31446261815324*310.15/1000.; // kJ/mol, 37 °C
constexpr double FMV=96.4853321233/1000.;          // kJ/(mol mV) para z = +1
struct FBalance {
    double MV,Quim,Elect,Na,K,Total,Cero;
    explicit FBalance(double potencial){
        MV=potencial;
        Quim=RT*FMath::Loge(14./140.);
        Elect=FMV*MV;
        Na=Quim+Elect; K=RT*FMath::Loge(140./4.)+Elect;
        Total=3.*(-Na)+2.*K;
        Cero=-Quim/FMV;
    }
};
static FString Signo(double x,int dec=1){
    return (x>.0001?FString(TEXT("+")):FString())+Num(x,dec);
}
static void Banda(P& p,double x,double y,double an,double alt,const FString& uno,const FString& dos,uint32 tono){
    p.Caja(x,y,an,alt,Hoja2,.91f);
    p.Caja(x,y,2.6,alt,tono);
    p.Txt(x+18.,y+12.,uno,12.4,tono,true,an-32.);
    p.Txt(x+18.,y+40.,dos,18.2,Blanco,true,an-32.);
}
static void Barras(P& p,double x,double y,double w,double h,const TArray<FString>& filas,const TArray<double>& vals,double max,int n,const FString& unidad,int dec,int foco){
    const double left=x+161.,largo=w-233.;
    const double salto=(h-61.)/vals.Num();
    for(int i=0;i<=n;i++){
        double xx=left+largo*i/n;
        p.Caja(xx,y+17.,i==0?1.9:1.,h-72.,i==0?Suave:Trazo);
        p.Txt(xx-28.,y+h-47.,Num(max*i/n),13.2,Texto2,true,56.,1);
    }
    for(int i=0;i<vals.Num();++i){
        const uint32 tinta=i==foco?Menta:i==0?Celeste:0xC5A0DE;
        const double yy=y+13.+salto*(i+.5),l=largo*vals[i]/max;
        const double alt=FMath::Min(36.,salto*.446);
        p.Txt(x+8.,yy-11.,filas[i],14.3,Blanco,true,145.);
        p.Caja(left,yy-alt*.5,l,alt,tinta,.83f);
        p.Caja(left+l-1.9,yy-alt*.5,2.8,alt,tinta);
        p.Txt(left+l+10.,yy-14.,Num(vals[i],dec),18.4,tinta,true,70.);
    }
    p.Txt(x,y+h-20.,unidad,12.3,Suave,true,w,1);
}
}
void FAstraViajeOxigeno::MedirAlveolo(FAstraAtlas& a,FAstraParalelo& d){
    using namespace AstraTrabajoDeMembrana;
    Localizar(a,d,V::ZeroVector,25.,14.);
    const int m=TemaAlveolo;
    const double trans=FMath::SmoothStep(.133,.835,U);
    double k=Ajuste>=0.?Ajuste:DatoAlveolo>=0.?DatoAlveolo:
        m==2?Manual>=0?.125:.125+.875*trans:m==5?.5*trans:trans;
    const double eq=(80.+FBalance(.0).Cero)/160.;
    if(m==2&&FMath::Abs(k-eq)<.012)k=eq;
    if(m<=3){
        FBalance r(160.*k-80.);
        ComparadorAlveolo=r.MV;
        Fuente=TEXT("Escenario ideal    /    Actividad aproximada por concentración    ·    37 °C");
        Dibujo(a,d,m==3?TEXT("Trabajo mínimo de transporte"):TEXT("¿Hacia dónde va el sodio?"),TEXT("ENERGÍA    /    MODELO"));
        DatoAlveolo=m==3?r.Total:r.Na;
        if(m==3)Registro(TEXT("Trabajo reversible por mol de ciclos"),Num(r.Total,1),TEXT("kJ/mol"),
            TEXT("La célula expulsa tres sodios y capta dos potasios. Cambiá el voltaje manteniendo constantes las concentraciones."));
        else Registro(TEXT("Cambio de energía libre al entrar Na⁺"),Signo(r.Na),TEXT("kJ/mol"),
            FMath::Abs(r.Na)<.0001?TEXT("Equilibrio electroquímico. Las fuerzas se compensan y todavía puede haber cruces en ambos sentidos."):
            r.Na<.0?TEXT("El signo negativo favorece la entrada. Este cálculo determina el sentido favorable, sin predecir la intensidad de la corriente."):
            TEXT("El signo positivo favorece la salida por un canal abierto. El aumento de voltaje ya compensa la diferencia química."));
        TipoPlano=TEXT("alv_volt");TieneRegla=true;
    }else if(m<=5){
        ComparadorAlveolo=1.+.5*k;DatoAlveolo=100./ComparadorAlveolo;
        Fuente=TEXT("Ejemplo de cálculo    /    Cantidad de proteína constante");
        Dibujo(a,d,TEXT("Cuando queda menos agua"),TEXT("MODELO    /    VOLUMEN"));
        Registro(TEXT("Porción de volumen que salió"),Num(100.-DatoAlveolo,1)+TEXT(" %"),TEXT("del volumen inicial"),
            TEXT("Si la cantidad de proteína cambia, ya no se puede inferir el volumen con esta proporción. El caso supone una mezcla uniforme."));
        TipoPlano=TEXT("alv_traza");TieneRegla=true;
    }else if(m<=8){
        Fuente=TEXT("Sakuma y cols.   /   1994   ·   PMID 8049807   /   Tejido humano");
        Dibujo(a,d,m==7?TEXT("Lo que queda tras el bloqueo"):TEXT("Aclaramiento en tejido resecado"),TEXT("EX VIVO    /    4 h"));
        if(m==7)Registro(TEXT("Reducción respecto a su control"),TEXT("40 y 49 %"),TEXT("por separado"),d.Texto(TEXT("idea")));
        else Registro(TEXT("Fracción del líquido inicial retirada"),m==6?TEXT("12 %"):TEXT("28 %"),TEXT("en cuatro horas"),d.Texto(TEXT("idea")));
    }else{
        Fuente=TEXT("ARDS Network   /   ALTA, 2011   ·   tablas 1 y 3   /   PMID 21562125");
        Dibujo(a,d,m==12?TEXT("¿Qué admite el intervalo?"):m==9?TEXT("Del tejido al ensayo ALTA"):TEXT("Días sin ventilación asistida"),TEXT("ENSAYO    /    ALTA"));
        if(m==9)Registro(TEXT("Pacientes con lesión pulmonar aguda"),TEXT("282"),TEXT("participantes"),d.Texto(TEXT("idea")));
        if(m==10)Registro(TEXT("Ventana de observación"),TEXT("28"),TEXT("días"),d.Texto(TEXT("idea")));
        if(m>=11)Registro(TEXT("Diferencia media    ·    albuterol menos placebo"),TEXT("−2,2 días"),TEXT("p = 0,087"),d.Texto(TEXT("idea")));
    }
    ValorRegla=k;Segmentos=1;
}

void FAstraViajeOxigeno::LaminaAlveolo(FAstraPintor& p,double x0,double y0,double ancho,double alto)const{
    using namespace AstraTrabajoDeMembrana;
    const int m=TemaAlveolo;
    p.Caja(x0,y0,ancho,alto,Base);
    const double x=x0+24.,y=y0+18.,w=ancho-48.,h=alto-36.,cw=(w-12.)*.5;
    if(m<=3){
        FBalance r(ComparadorAlveolo);
        const double col=(w-24.)/3.;
        const uint32 tono=r.Na<-.0001?Menta:r.Na>.0001?Coral:Ambar;
        if(m==3){
            Banda(p,x,y,col,82.,TEXT("SALEN TRES Na⁺"),Num(-3.*r.Na,2)+TEXT(" kJ/mol"),Celeste);
            Banda(p,x+col+12.,y,col,82.,TEXT("ENTRAN DOS K⁺"),Num(2.*r.K,2)+TEXT(" kJ/mol"),Lila);
            Banda(p,x+2.*col+24.,y,col,82.,TEXT("TRABAJO TOTAL"),Num(r.Total,2)+TEXT(" kJ/mol"),Ambar);
        }else{
            Banda(p,x,y,col,82.,TEXT("QUÍMICA    /    RT ln(14/140)"),Num(r.Quim,2)+TEXT(" kJ/mol"),Celeste);
            Banda(p,x+col+12.,y,col,82.,TEXT("ELÉCTRICA    /    F × Vm"),Signo(r.Elect,2)+TEXT(" kJ/mol"),Ambar);
            Banda(p,x+2.*col+24.,y,col,82.,TEXT("SUMA    /    ENTRADA"),Signo(r.Na,2)+TEXT(" kJ/mol"),tono);
        }
        double gx=x+68.,gy=y+135.,rw=w-103.,rh=h-230.;
        double lo=m==3?22.:-15.,hi=m==3?48.:5.;
        auto hx=[&](double v){return gx+rw*(v+80.)/160.;};
        auto hy=[&](double v){return gy+rh*(hi-v)/(hi-lo);};
        p.Txt(x+8.,y+102.,m==3?TEXT("Trabajo por mol de ciclos   ·   kJ/mol"):TEXT("Energía por mol de sodio al entrar   ·   kJ/mol"),13.1,Texto2,true,w*.68);
        p.Txt(x+w*.60,y+99.,TEXT("Vm = ")+Signo(r.MV,1)+TEXT(" mV"),16.4,Blanco,true,w*.4,2);
        for(int j=0;j<=4;++j){
            double mv=-80.+j*40.;
            p.Caja(hx(mv),gy,1.,rh,Trazo);p.Txt(hx(mv)-33.,gy+rh+8.,Signo(mv,0),12.7,Texto2,true,66.,1);
        }
        for(int j=0;j<=4;++j){
            double val=m==3?24.+j*6.:lo+j*5.;
            const double yy=hy(val);
            p.Caja(gx,yy,rw,val==.0?1.85:1.,val==.0?Suave:Trazo);
            p.Txt(x,yy-8.,Signo(val,0),12.1,Texto2,true,55.,2);
        }
        double a=m==3?FBalance(-80.).Total:FBalance(-80.).Na,b=m==3?FBalance(80.).Total:FBalance(80.).Na;
        p.Linea2(gx,hy(a),gx+rw,hy(b),m==3?Ambar:Menta,3.1);
        if(m!=3){
            Punto(p,hx(r.Cero),hy(0.),5.1,Ambar);
            p.Txt(hx(r.Cero)-172.,hy(0.)+8.,TEXT("Equilibrio   ")+Signo(r.Cero)+TEXT(" mV"),12.5,Ambar,true,205.);
        }
        p.Caja(hx(r.MV)-.7,gy,1.4,rh,Blanco,.73f);
        Punto(p,hx(r.MV),hy(DatoAlveolo),8.3,Blanco);
        Punto(p,hx(r.MV),hy(DatoAlveolo),5.8,m==3?Ambar:tono);
        p.Txt(x,y+h-54.,TEXT("Voltaje interior respecto al exterior    /    mV"),13.,Texto2,true,w,1);
        p.Txt(x,y+h-23.,m==3?TEXT("Interior y exterior en mmol/L    ·    Na⁺   14 / 140     ·    K⁺   140 / 4     ·    Misma referencia de voltaje"):
            TEXT("37 °C     ·     Un ion positivo     ·     Cambio de energía = RT ln(C interior / C exterior) + F Vm"),13.2,Blanco,true,w,1);
        return;
    }
    if(m<=5){
        Banda(p,x,y,cw,79.,TEXT("INICIO   /   CONCENTRACIÓN RELATIVA"),TEXT("1,00    ·    volumen 100 %"),Celeste);
        Banda(p,x+cw+12.,y,cw,79.,TEXT("FINAL   /   MISMA CANTIDAD DE PROTEÍNA"),Num(ComparadorAlveolo,2)+TEXT("    ·    volumen ")+Num(DatoAlveolo,1)+TEXT(" %"),Menta);
        const double suelo=y+h-95.,altoTanque=h-215.;
        for(int j=0;j<2;++j){
            const double iz=x+j*(cw+12.)+cw*.165,diam=cw*.63;
            double porcentaje=j?DatoAlveolo/100.:1.,sup=suelo-altoTanque*porcentaje;
            p.Caja(iz,suelo-altoTanque,diam,altoTanque,Hoja1);
            p.Caja(iz,sup,diam,suelo-sup,j?0x145858:0x184061);
            for(double u:{.0,1.})p.Caja(iz+u*diam,suelo-altoTanque-8.,2.,altoTanque+11.,Suave);
            p.Caja(iz,suelo,diam,2.,Suave);
            p.Caja(iz,sup,diam,2.5,j?Menta:Celeste);
            for(int k=0;k<20;++k){
                double xx=iz+diam*(.08+.204*(k%5)+.026*FMath::Sin(k+T*.43));
                double yy=sup+(suelo-sup)*(.14+.232*(k/5)+.043*FMath::Cos(k+T*.47));
                Punto(p,xx,yy,4.4,Ambar);
            }
            p.Txt(iz,suelo+10.,TEXT("20 marcas de proteína"),12.6,Ambar,true,diam,1);
        }
        p.Txt(x,y+h-52.,TEXT("Volumen final / inicial = concentración inicial / final"),15.6,Blanco,true,w,1);
        p.Txt(x,y+h-21.,TEXT("Volumen retirado = 100 × (1 − 1 / ")+Num(ComparadorAlveolo,2)+TEXT(") = ")+Num(100.-DatoAlveolo,1)+TEXT(" %"),15.5,Menta,true,w,1);
        return;
    }
    if(m<=8){
        if(m==7)Banda(p,x,y,w,81.,TEXT("DOS COMPARACIONES CON SUS RESPECTIVOS CONTROLES"),TEXT("El control se expresa como 100 en cada comparación"),Menta);
        else Banda(p,x,y,w,81.,TEXT("PULMÓN HUMANO RESECADO    /    SAKUMA Y COLS."),TEXT("¿Qué fracción del volumen inicial se retiró en 4 horas?"),Celeste);
        if(m==7)Barras(p,x,y+89.,w,h-133.,{TEXT("Control"),TEXT("Amilorida"),TEXT("Ouabaína")},{100.,60.,51.},100.,5,TEXT("Aclaramiento relativo al control    /    %"),0,1);
        else if(m==6)Barras(p,x,y+89.,w,h-133.,{TEXT("Basal")},{12.},40.,4,TEXT("Fracción retirada    /    % del volumen inicial"),0,0);
        else Barras(p,x,y+89.,w,h-133.,{TEXT("Basal"),TEXT("Terbutalina")},{12.,28.},40.,4,TEXT("Fracción retirada    /    % del volumen inicial"),0,1);
        p.Txt(x,y+h-28.,m==7?TEXT("Reducciones del 40 % y del 49 %. Cada barra representa una condición por separado."):
            m==8?TEXT("Valores descritos en el estudio    ·    basal 12 ± 2 %    /    terbutalina 28 ± 9 %"):
            TEXT("Valor descrito en el estudio   ·   12 ± 2 %    /    Las cifras anteriores eran de práctica."),13.5,Texto2,true,w,1);
        return;
    }
    if(m==9||m==10){
        Banda(p,x,y,w,79.,TEXT("ALTA    /    POBLACIÓN ESTUDIADA"),TEXT("282 personas con lesión pulmonar y ventilación mecánica"),Celeste);
        double medio=y+h*.46;
        p.Txt(x,y+96.,TEXT("Asignación al azar"),14.2,Texto2,true,w,1);
        for(int j=0;j<2;j++){
            const double mx=x+j*(cw+12.),xc=mx+cw*.5;
            p.Linea2(x+w*.5,y+122.,xc,y+122.,Suave,1.7);
            Enlace(p,xc,y+122.,xc,medio-8.,Suave);
            Banda(p,mx,medio,cw,81.,j?TEXT("GRUPO DE COMPARACIÓN"):TEXT("GRUPO DE INTERVENCIÓN"),j?TEXT("Placebo    ·    130"):TEXT("Albuterol    ·    152"),j?Lila:Menta);
        }
        p.Txt(x,medio+108.,TEXT("Días sin ventilación asistida hasta el día 28"),18.1,Blanco,true,w,1);
        p.Parrafo(x+26.,medio+146.,w-52.,TEXT("Se contaba desde la última retirada mantenida al menos dos días consecutivos. Si la persona moría antes del día 28 se asignaban cero días."),14.,Texto2,3,true);
        return;
    }
    if(m==11){
        Banda(p,x,y,cw,78.,TEXT("ALBUTEROL"),TEXT("152 personas"),Menta);
        Banda(p,x+cw+12.,y,cw,78.,TEXT("PLACEBO"),TEXT("130 personas"),Lila);
        Barras(p,x,y+90.,w,h-150.,{TEXT("Albuterol"),TEXT("Placebo")},{14.4,16.6},28.,4,TEXT("Días sin ventilación asistida hasta el día 28    /    media del grupo"),1,0);
        p.Txt(x,y+h-38.,TEXT("14,4   −   16,6   =   −2,2 días"),20.5,Ambar,true,w,1);
        return;
    }
    Banda(p,x,y,w,80.,TEXT("DIFERENCIA DE MEDIAS    /    ALBUTEROL MENOS PLACEBO"),TEXT("−2,2 días    ·    intervalo del 95 % de −4,7 a +0,3"),Ambar);
    double yy=y+h*.53;
    auto xx=[&](double t){return x+55.+(t+6.)*(w-110.)/8.;};
    p.Txt(x,y+103.,TEXT("Menos días con albuterol"),13.,Texto2,true,w*.5);
    p.Txt(x+w*.5,y+103.,TEXT("Más días con albuterol"),13.,Texto2,true,w*.5,2);
    p.Caja(xx(.0),y+137.,1.8,h-244.,Menta);
    p.Caja(xx(-6.),yy+51.,w-110.,1.4,Suave);
    for(int i=-6;i<3;i++){
        p.Caja(xx(i),yy+46.,1.,12.,Suave);
        p.Txt(xx(i)-21.,yy+64.,Signo(i,0),13.,i?Texto2:Menta,true,42.,1);
    }
    p.Caja(xx(-4.7),yy-1.8,xx(.3)-xx(-4.7),3.6,Ambar);
    for(double dato:{-4.7,-2.2,.3}){
        if(dato==-2.2)Punto(p,xx(dato),yy,10.,Ambar);
        else p.Caja(xx(dato)-1.5,yy-11.,3.,22.,Ambar);
        p.Txt(xx(dato)-35.,yy-49.,Signo(dato),14.4,Ambar,true,70.,1);
    }
    p.Txt(x,y+h-69.,TEXT("Diferencia en días     /     Cero indica igualdad de medias"),13.2,Menta,true,w,1);
    p.Txt(x,y+h-33.,TEXT("El intervalo incluye el cero. La mejoría no quedó demostrada."),16.2,Blanco,true,w,1);
}