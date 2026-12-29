#include "AstraHematologia.h"
#include "AstraDatosMSH.h"

// Los cuatro apartados reutilizan los agregados publicados. Cambiar de vista no aplica
// un fármaco a un individuo, no mueve el reloj y no modifica las entradas del corazón.
namespace AstraResultadoMSH {
using Dib=FAstraPintor;
using NumL=FAstraProteinas;
constexpr uint32 MentaMS=0x74E3CD,OroMS=0xF3C183,ClaroMS=0xEDF6FB,GrisMS=0xB2C6D1,TarMS=0x112A3C,SepMS=0x264455;
static FString Por(double u,int d=1){return NumL::Num(u,d)+TEXT(" %");}
static FString Entero(int u){return FString::FromInt(u);}
static uint32 Color(int i){return i?OroMS:MentaMS;}
static const TCHAR* Nombre(int i){return i?TEXT("Placebo"):TEXT("Hidroxiurea");}
static void Pastilla(Dib& p,double x,double y,double r,uint32 co){
    p.Linea2(x-r*.5,y,x+r*.5,y,co,2.*r);
    p.Linea2(x-r,y,x+r,y,co,r);
}
static void GraficoFetal(Dib& p,double x,double y,double w,double h){
    const auto& A=GruposMSH[0];
    const double ancho=(w-18.)*.5;
    for(int j=0;j<2;j++){
        const double z=x+j*(ancho+18.);
        const int n=j?int(A.CelulasF):int(A.Fetal);
        p.Caja(z,y,ancho,h,TarMS);
        p.Txt(z+22,y+16,j?TEXT("Células con hemoglobina fetal"):TEXT("Hemoglobina fetal"),16.,ClaroMS,true,ancho-44.);
        p.Txt(z+22,y+54,Por(n,0),23.,Color(j),true,ancho*.34);
        p.Txt(z+ancho*.38,y+65,j?TEXT("de los glóbulos rojos"):TEXT("de la hemoglobina total"),13.,GrisMS,false,ancho*.59,2);
        const double dx=(ancho-74.)/10.,dy=(h-151.)/10.;
        for(int a=0;a<100;a++){
            const double px=z+37.+dx*(a%10+.5),py=y+105.+dy*(a/10+.5);
            const uint32 tinta=a<n?Color(j):0x385363;
            if(j)Pastilla(p,px,py,.33*dy,tinta);
            else p.Caja(px-dx*.336,py-dy*.29,dx*.672,dy*.58,tinta);
        }
        p.Txt(z+18,y+h-37.,j?TEXT("Un punto por cada 1 % de células"):TEXT("Una barra por cada 1 % de proteína"),11.85,GrisMS,false,ancho-36.,1);
    }
}
static void Percentiles(Dib& p,double x,double y,double w,double h){
    const double x0=x+178.,l=w-224.,paso=(h-118.)*.5;
    auto Pos=[&](double u){return x0+l*u/12.;};
    for(int j=0;j<=12;j+=2){
        const double px=Pos(j);
        p.Linea2(px,y+15.,px,y+h-106.,SepMS,1.5);
        p.Txt(px-33.,y+h-98.,Entero(j),12.3,GrisMS,false,66.,1);
    }
    for(int j=0;j<2;j++){
        const auto& a=GruposMSH[j];
        const double Y=y+15.+(j+.5)*paso;
        const uint32 c=Color(j);
        p.Txt(x,Y-28.,Nombre(j),15.6,c,true,163.);
        p.Txt(x,Y+4.,Entero(a.Total)+TEXT(" personas"),12.35,GrisMS,false,163.);
        p.Linea2(Pos(a.P25),Y,Pos(a.P75),Y,c,5.);
        for(double u:{a.P25,a.P75}){
            p.Linea2(Pos(u),Y-13.,Pos(u),Y+13.,c,3.);
            p.Txt(Pos(u)-40.,Y+19.,NumL::Num(u,1),12.6,c,true,80.,1);
        }
        Pastilla(p,Pos(a.Mediana),Y,9.,c);Pastilla(p,Pos(a.Mediana),Y,4.,TarMS);
        p.Txt(Pos(a.Mediana)-40.,Y-48.,NumL::Num(a.Mediana,1),18.9,ClaroMS,true,80.,1);
    }
    p.Linea2(x0,y+h-106.,x0+l,y+h-106.,GrisMS,1.6);
    p.Txt(x0,y+h-68.,TEXT("Crisis por persona y año"),12.4,ClaroMS,true,l,1);
    p.Caja(x,y+h-39.,w,37.,TarMS);
    p.Txt(x+12.,y+h-31.,TEXT("Del mínimo al máximo     /     Hidroxiurea    0 a 49,5       •       Placebo    0 a 57,0"),12.2,GrisMS,false,w-24.,1);
}
static void Afectados(Dib& p,double x,double y,double w,double h){
    const double ancho=(w-18.)*.5;
    for(int j=0;j<2;j++){
        const auto& a=GruposMSH[j];
        const double z=x+j*(ancho+18.),dx=(ancho-42.)/19.,dy=(h-157.)/8.;
        p.Caja(z,y,ancho,h,TarMS);
        p.Txt(z+21.,y+18.,Nombre(j),16.8,Color(j),true,ancho*.53);
        p.Txt(z+ancho*.55,y+18.,Por(100.*a.Torax/a.Total),17.5,ClaroMS,true,ancho*.45-21.,2);
        p.Txt(z+21.,y+59.,Entero(a.Torax)+TEXT(" de ")+Entero(a.Total)+TEXT(" participantes"),13.,GrisMS,false,ancho-42.);
        for(int k=0;k<a.Total;k++){
            const double px=z+21.+dx*(k%19+.5),py=y+103.+dy*(k/19+.5);
            Pastilla(p,px,py,FMath::Min(dx,dy)*.31,k<a.Torax?Color(j):0x3F5B6D);
        }
        p.Txt(z+20.,y+h-38.,Entero(a.Total-a.Torax)+TEXT(" sin evento registrado"),12.5,GrisMS,false,ancho-40.,1);
    }
}
static void Intervalo(Dib& p,double x,double y,double w,double h){
    const auto& a=GruposMSH[0];const auto& b=GruposMSH[1];
    const double r=(double(a.Torax)/a.Total)/(double(b.Torax)/b.Total);
    const double error=FMath::Sqrt(1./a.Torax-1./a.Total+1./b.Torax-1./b.Total);
    const double inf=r*FMath::Exp(-1.96*error),sup=r*FMath::Exp(1.96*error);
    p.Caja(x,y,w,72.,TarMS);
    p.Txt(x+22.,y+18.,TEXT("(25 / 152)   ÷   (51 / 147)    =    ")+NumL::Num(r,2),18.6,ClaroMS,true,w*.53);
    p.Txt(x+w*.56,y+23.,TEXT("IC aproximado del 95 %     ")+NumL::Num(inf,2)+TEXT(" a ")+NumL::Num(sup,2),14.2,MentaMS,true,w*.44-20.,2);
    const double x0=x+48.,longi=w-89.,eje=y+h-129.,marca=y+83.+(h-212.)*.47;
    auto pos=[&](double u){return x0+longi*u/1.4;};
    for(int j=0;j<8;j++){
        const double px=pos(j*.2);
        p.Linea2(px,y+89.,px,eje,j==5?OroMS:SepMS,j==5?2.3:1.2);
        p.Txt(px-33.,eje+10.,NumL::Num(j*.2,1),12.,j==5?OroMS:GrisMS,j==5,66.,1);
    }
    p.Linea2(x0,eje,x0+longi,eje,GrisMS,1.7);
    p.Linea2(pos(inf),marca,pos(sup),marca,MentaMS,4.);
    for(double u:{inf,sup})p.Linea2(pos(u),marca-12.,pos(u),marca+12.,MentaMS,3.2);
    p.Caja(pos(r)-8.,marca-8.,16.,16.,ClaroMS);
    p.Txt(pos(1.)+12.,marca-14.,TEXT("Proporciones iguales"),12.5,OroMS,true,w*.22);
    p.Txt(x0,eje+40.,TEXT("Razón entre las proporciones registradas   /   escala lineal"),12.2,ClaroMS,true,longi,1);
    p.Txt(x,eje+85.,TEXT("Error del logaritmo    √(1/25 − 1/152 + 1/51 − 1/147)   ≈   ")+NumL::Num(error,3),13.1,GrisMS,false,w,1);
}
}

FString FAstraHematologia::NotaEnsayo()const{
    switch(F.Estudio){
        case 1:return TEXT("Una misma célula puede contener hemoglobina S y fetal. Las dos proporciones usan denominadores distintos. Las cifras son anteriores al tratamiento.");
        case 2:return TEXT("El tramo entre los percentiles 25 y 75 contiene la mitad central de las tasas. Los dos puntos centrales difieren en dos crisis anuales. Cada persona puede responder de manera diferente.");
        case 3:return TEXT("Cada marca de color cuenta a una persona con al menos un evento. Si tuvo dos episodios, sigue contando una vez. La posición de los puntos es ilustrativa.");
        case 4:return TEXT("La razón compara las dos proporciones. El intervalo se calculó con la aproximación logarítmica. El estudio publicó los recuentos. Este cálculo no considera la duración desigual ni las comparaciones múltiples.");
    }
    return FString();
}
void FAstraHematologia::DatosEnsayo(L& Guia,P& p){
    using namespace AstraResultadoMSH;
    const auto& C=Guia.Lienzo;
    const int vista=F.Estudio;
    const double x=C.X+32.,y=C.Y+19.,w=C.W-64.,b=(w-24.)/4.,alto=C.H-211.;
    const TCHAR* Nombres[]={TEXT("1    Proteína y células"),TEXT("2    Crisis por año"),TEXT("3    Complicación torácica"),TEXT("4    Incertidumbre")};
    for(int j=0;j<4;j++)p.Boton(x+j*(b+8.),y,b,40.,Nombres[j],FString(TEXT("pr.hb.msh."))+FString::FromInt(j+1),vista==j+1,12.,MentaMS);
    const TCHAR* Titulo[]={TEXT("Dos porcentajes al comienzo del ensayo"),TEXT("Las tasas de crisis en los dos grupos"),TEXT("¿Quién tuvo síndrome torácico agudo?"),TEXT("¿Qué sabemos sobre la diferencia?")};
    p.Txt(x,y+61.,Titulo[vista-1],19.4,ClaroMS,true,w);
    const TCHAR* Sub[]={TEXT("Grupo asignado a hidroxiurea   /   antes de recibir el medicamento"),TEXT("Se ordenan las tasas dentro de cada grupo. El punto central indica la mediana."),TEXT("Una marca por cada persona del ensayo. Se registró si presentó el evento durante el seguimiento."),TEXT("Proporción de personas con síndrome torácico agudo   /   hidroxiurea dividida por placebo")};
    p.Txt(x,y+105.,Sub[vista-1],12.6,GrisMS,false,w);
    const double y0=y+143.;
    if(vista==1){
        GraficoFetal(p,x,y0,w,alto);
        Guia.Ficha(p,TEXT("PROTEÍNA"),TEXT("5 % de hemoglobina fetal"),TEXT("CÉLULAS"),TEXT("33 % de células F"),TEXT("Normalizamos ambos recuentos a cien. Una célula F es un glóbulo rojo en el que se detecta hemoglobina fetal. La fracción de proteína se calcula por separado."));
    }else if(vista==2){
        Percentiles(p,x,y0,w,alto);
        Guia.Ficha(p,TEXT("MEDIANA   /   HIDROXIUREA"),TEXT("2,5 crisis por año"),TEXT("MEDIANA   /   PLACEBO"),TEXT("4,5 crisis por año"),TEXT("La prueba por rangos también tuvo en cuenta muertes, ictus y transfusiones prolongadas. El valor p publicado fue inferior a 0,001. La variación de las tasas es amplia."));
    }else if(vista==3){
        Afectados(p,x,y0,w,alto);
        Guia.Ficha(p,TEXT("RESULTADO SECUNDARIO"),TEXT("Personas con el evento"),TEXT("SEGUIMIENTO MEDIO"),TEXT("21 meses"),TEXT("Comparamos los recuentos del ensayo con los tamaños de los grupos asignados. La diferencia absoluta es de unos 18,2 puntos porcentuales menos con hidroxiurea."));
    }else{
        Intervalo(p,x,y0,w,alto);
        Guia.Ficha(p,TEXT("RAZÓN DE PROPORCIONES"),TEXT("0,47"),TEXT("INTERVALO APROXIMADO"),TEXT("0,31 a 0,72"),TEXT("El cuadrado cae a la izquierda del uno. La proporción registrada en el grupo de hidroxiurea fue menor que en el de placebo. Son resultados agregados en adultos seleccionados."));
    }
    const TCHAR* Ref[]={TEXT("Tabla 1   ·   Inicio"),TEXT("Tabla 2   ·   Tasa anual"),TEXT("Resultados   ·   Personas con el evento"),TEXT("Cálculo de Astra sobre los recuentos de la publicación")};
    p.Txt(x,C.Y+C.H-36.,FString(TEXT("Charache y cols.   /   1995   /   "))+Ref[vista-1],11.6,GrisMS,false,w,1);
    const auto& B=Guia.Panel;
    p.Boton(B.X+24.,B.Y+B.H-111.,B.W-48.,38.,TEXT("Volver al mismo instante"),TEXT("pr.hb.msh.0"),false,12.5,MentaMS);
}

