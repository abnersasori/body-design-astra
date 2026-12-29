#include "AstraPerspectiva.h"
#include "AstraPaseos.h"
#include "AstraRelato.h"
#include "AstraPantalla.h"

void FAstraPerspectiva::Ensayo(int32 C){
    Caso=FMath::Clamp(C,0,AstraContraste::NCasos-1);
    Orden=Caso;Medida=0;Tiempo=AstraContraste::Duracion;Avanza=false;
    AstraContraste::Calcular(Serie,Caso);
    Parcial=Serie.Parcial;
}

namespace AstraPerspectiva {
using Estado=FAstraPerspectiva;
using Pintor=FAstraPintor;
using Atlas=FAstraAtlas;

bool Ajustar(Atlas&,Estado& D,const FString& O,double Frac){
    using namespace AstraContraste;
    if(O.StartsWith(TEXT("ver.caso."))){D.Ensayo(FCString::Atoi(*O.Mid(9)));return true;}
    if(O.StartsWith(TEXT("ver.salida."))){D.Medida=FMath::Clamp(FCString::Atoi(*O.Mid(11)),0,NMedidas-1);return true;}
    if(O==TEXT("ver.animar")){
        if(D.Tiempo>=Duracion-.001&&!D.Avanza)D.Tiempo=0.;
        D.Avanza=!D.Avanza;return true;
    }
    if(O==TEXT("ver.tiempo")){
        D.Tiempo=FMath::Clamp(Frac,0.,1.)*Duracion;D.Avanza=false;return true;
    }
    if(O==TEXT("ver.restaurar")){D.Ensayo(D.Caso);return true;}
    if(O==TEXT("ver.parcial")){
        const auto& C=Caso(D.Caso);
        const double Esc=C.Decimales==0?1.:10.;
        double Valor=FMath::RoundToDouble(Esc*FMath::Lerp(C.Alterada,C.Basal,FMath::Clamp(Frac,0.,1.)))/Esc;
        Valor=LimitarParcial(D.Caso,Valor);
        if(FMath::Abs(D.Parcial-Valor)>1.e-7){
            D.Parcial=Valor;
            Calcular(D.Serie,D.Caso,Valor);
        }
        return true;
    }
    return false;
}
static FString Cantidad(double V,int32 Dec,const FString& Unidad=TEXT("")){
    FString R=FString::Printf(TEXT("%.*f"),Dec,V).Replace(TEXT("."),TEXT(","));
    if(Unidad.Len())R+=TEXT(" ")+Unidad;
    return R;
}
static void Pistas(Pintor& P,Estado& D,double X,double Y,double An,double Al){
    namespace AC=AstraContraste;
    const auto& Caso=AC::Caso(D.Caso);
    const auto& M=Caso.Medidas[D.Medida];
    const auto& Puntos=D.Serie.Puntos;
    const auto Punto=AC::En(D.Serie,D.Tiempo);
    constexpr uint32 Col[3]={Pintor::Azul,Pintor::Rojo,Pintor::Menta};
    const double Der=X+An,Fin=Y+Al,Tab=Der-267,Base=Fin-74;
    double Lo=Puntos[0].Grupo[0].Valor[D.Medida],Hi=Lo;
    for(const auto& T:Puntos)for(const auto& G:T.Grupo){
        const double V=G.Valor[D.Medida];Lo=FMath::Min(Lo,V);Hi=FMath::Max(Hi,V);
    }
    // Escala lineal común, con marcas numéricas. Ocultar una curva no reajusta el eje.
    double Paso=FMath::Max(M.Decimales==2?.01:M.Decimales==1?.1:1.,(Hi-Lo)*.13);
    double Piso=FMath::Max(0.,Lo-Paso),Techo=Hi+Paso;
    const double Iz=X+94.,Sup=Y+64.,W=Tab-Iz-19.,H=Base-Sup;
    auto Px=[Iz,W](double s){return Iz+s*W/60.;};
    auto Py=[Sup,H,Piso,Techo](double V){return Sup+H*(Techo-V)/FMath::Max(1.e-8,Techo-Piso);};
    P.Caja(X,Y,An,Al,0x0C1B29);
    P.Txt(X+18,Y+12,FString(M.Nombre),15,P.Blanco,true,W*.63);
    P.Txt(Tab-W*.39,Y+16,M.Unidad[0]?FString(M.Unidad):TEXT("Sin unidad"),12,P.Gris,true,W*.39-20,2);
    P.Caja(Tab,Y+16,1,Al-32,P.Linea);
    P.Caja(Iz,Sup,W,H,0x07131D);
    for(int i=0;i<5;i++){
        double U=i/4.,V=Piso+(Techo-Piso)*U,YY=Py(V);
        P.Linea2(Iz,YY,Iz+W,YY,P.Linea,1.);
        P.Txt(X+3,YY-10,Cantidad(V,M.Decimales+(Techo-Piso<4.*Paso+.0001?1:0)),11,P.Gris,false,80.,2);
    }
    for(int i=0;i<7;i++){
        double Xt=Px(i*10.);
        P.Linea2(Xt,Sup,Xt,Base,P.Linea,1.,.55f);
        P.Txt(Xt-28,Base+10,FString::Printf(TEXT("%d s"),10*i),11,P.Gris,false,56.,1);
    }
    for(int i:{6,30}){
        P.Caja(Px(i),Sup,Px(i+6)-Px(i),H,i==6?P.Rojo:P.Menta,.085f);
        P.Txt(Px(i)-2,Sup-22,i==6?TEXT("B + C"):TEXT("C"),10,i==6?P.Rojo:P.Menta,true,76);
    }
    // Los puntos son muestras del mismo segundo de cada modelo. Las tres curvas
    // coinciden al principio. El orden de trazo y el grosor permiten ver su solape.
    for(int g=0;g<3;g++){
        TArray<FVector2D> T;T.Reserve(AC::NPuntos);
        for(const auto& Q:Puntos)T.Emplace(Px(Q.Segundos)*P.S,Py(Q.Grupo[g].Valor[D.Medida])*P.S);
        FSlateDrawElement::MakeLines(P.L,++P.Z,P.G.ToPaintGeometry(),T,ESlateDrawEffect::None,
            AstraColor(Col[g],.91f),true,float((4.6-1.18*g)*P.S));
    }
    const double Tm=Px(Punto.Segundos);
    P.Linea2(Tm,Sup,Tm,Base,P.Blanco,1.55,.78f);
    P.Caja(Tm-5.5,Base-5.,11,11,P.Blanco);
    P.Hit(Iz,Sup-6.,W,H+30.,TEXT("ver.tiempo"));
    P.Txt(Iz-21,Base+40,TEXT("Arrastrá la línea blanca o usá la rueda. Las franjas marcan los cambios de entrada."),11,P.Gris,false,W+29.);
    P.Txt(Tab+19,Y+12,TEXT("LECTURA    /    ")+Cantidad(Punto.Segundos,1,TEXT("s")),12,P.Oro,true,234.);
    double h=(Al-105.)/3.;
    const TCHAR* Nombres[]={TEXT("A    Referencia"),TEXT("B    Alteración"),TEXT("C    Ajuste parcial")};
    for(int g=0;g<3;g++){
        const double y=Y+53.+g*h,v=Punto.Grupo[g].Valor[D.Medida];
        P.Caja(Tm-5,Py(v)-5,10,10,P.Fondo);
        P.Caja(Tm-3,Py(v)-3,6,6,Col[g]);
        P.Caja(Tab+18,y+2,3,h-10,Col[g]);
        P.Txt(Tab+32,y,Nombres[g],11,P.Gris,true,211);
        P.Txt(Tab+32,y+22,Cantidad(v,M.Decimales,M.Unidad),16,Col[g],true,211);
        P.Txt(Tab+32,y+55,TEXT("Entrada    ")+Cantidad(Punto.Grupo[g].Entrada,Caso.Decimales,Caso.Unidad),10,P.Gris,false,211);
    }
    if(!D.Relato||!D.Relato->Ejercicio)P.Boton(Tab+18,Fin-51,231,37,D.Avanza?TEXT("Pausar"):D.Tiempo>=60.?TEXT("Ver desde el inicio"):TEXT("Continuar"),TEXT("ver.animar"),false,12,P.Menta);
}


static void Camino(Pintor& P,Estado& D,const FString& Tipo,const FString& Clave,double Y){
    if(!D.Clases||!D.Clases->HasField(Clave))return;
    auto Q=D.Clases->GetObjectField(Clave);
    bool Hover=P.Cursor.X>=21.&&P.Cursor.X<=305.&&P.Cursor.Y>=Y&&P.Cursor.Y<=Y+66.;
    P.Caja(21,Y,284,66,Hover?P.Clara:P.Tarjeta);
    P.Txt(34,Y+4,Tipo,10,P.Menta,true,248.);
    P.Parrafo(34,Y+22,243,AstraDatos::Cadena(Q,TEXT("nombre")),11,P.Blanco,2);
    P.Txt(279,Y+17,TEXT("›"),17,P.Menta,true);
    P.Hit(21,Y,284,66,TEXT("ver.ir.")+Clave);
}
void DibujarContraste(Pintor& P,Estado& D){
    namespace AC=AstraContraste;
    const auto& C=AC::Caso(D.Caso);
    if(D.Relato&&D.Relato->Ejercicio){
        const double Fin=P.W-FMath::Clamp(.31*P.W,428.,560.);
        P.Caja(0.,0.,P.W,P.H,P.Fondo);
        P.Txt(26.,96.,C.Pregunta,18,P.Blanco,true,Fin-56.);
        Pistas(P,D,26.,158.,Fin-56.,P.H-310.);
        return;
    }
    const double W=P.W,H=P.H,X=348.,An=W-X-26.;
    P.Caja(0,0,W,H,P.Fondo);P.Caja(0,88,W,1,P.Linea);P.Caja(324,89,1,H-89,P.Linea);
    P.Txt(26,12,TEXT("ANATOMY   /   ASTRA      ·      CONEXIONES"),10.5,P.Menta,true,360.);
    P.Txt(24,35,TEXT("Comparar escenarios"),22,P.Blanco,true,408.);
    if(P.A.Grabador){
    P.Txt(467,15,TEXT("Tres recorridos con el mismo inicio. Modificá una sola entrada."),13,P.Blanco,true,W-862.);
    P.Txt(467,47,TEXT("El ajuste C modifica la entrada del modelo. Los estudios explican el efecto de las intervenciones."),11.5,P.Gris,false,W-860.);
    }else{
        P.Txt(405,15,TEXT("Modificá una sola entrada."),13,P.Blanco,true,W-995.);
        P.Txt(405,47,TEXT("El ajuste C cambia parcialmente la entrada del modelo."),11.5,P.Gris,false,W-995.);
        P.Boton(W-570,25,187,39,TEXT("Sistemas en paralelo"),TEXT("ver.par.abrir"),false,12,P.Menta);
    }
    P.Boton(W-367,25,184,39,TEXT("Dónde estoy   M"),TEXT("ver.ubicacion"),false,12,P.Menta);
    P.Boton(W-171,25,145,39,TEXT("Cerrar   Esc"),TEXT("ver.cerrar"),true,12);
    P.Txt(25,108,TEXT("ELEGÍ UNA ENTRADA"),11,P.Gris,true,275);
    const double Fila=FMath::Clamp((H-481.)/9.,45.,62.);
    for(int i=0;i<AC::NCasos;i++){
        double y=140.+i*Fila;bool sel=i==D.Caso,hover=P.Cursor.X<307.&&P.Cursor.X>=16.&&P.Cursor.Y>=y&&P.Cursor.Y<=y+Fila-3.;
        P.Caja(17,y,290.,Fila-3.,sel?0x13413D:hover?P.Clara:P.Fondo);
        if(sel)P.Caja(17,y,3.,Fila-3.,P.Menta);
        P.Txt(30,y+.5*(Fila-20.),FString::Printf(TEXT("%02d"),i+1),10.5,sel?P.Menta:P.Tenue,true,30.);
        P.Txt(64,y+.5*(Fila-24.),AC::Caso(i).Titulo,12.5,sel?P.Blanco:P.Gris,sel,231.);
        P.Hit(17,y,290.,Fila-3.,TEXT("ver.caso.")+FString::FromInt(i));
    }
    const FString K=C.Capitulo;
    P.Caja(23,H-299.,278.,1.,P.Linea);
    P.Txt(26,H-280.,TEXT("DEL MODELO A LA EVIDENCIA"),10.5,P.Oro,true,271.);
    Camino(P,D,TEXT("Caso relacionado"),K,H-246.);
    Camino(P,D,TEXT("Intervención"),TEXT("fx_")+K,H-171.);
    Camino(P,D,TEXT("Lectura del estudio"),TEXT("taller_estudio_")+K,H-96.);
    P.Txt(X,106.,C.Pregunta,17,P.Blanco,true,An-349.);
    P.Boton(W-348,103.,181.,35.,AstraPaseos::Etiqueta(D),TEXT("paseo.aprender"),false,12,P.Menta);
    P.Boton(W-157,103.,132.,35.,TEXT("Restaurar"),TEXT("ver.restaurar"),false,11,P.Oro);
    const uint32 Col[]={P.Azul,P.Rojo,P.Menta};
    const double a=An*.27,b=An*.28,c=An-a-b,XL=X+a+b;
    for(int g=0;g<3;g++){
        const double XX=g==0?X:g==1?X+a:XL,d=g==0?a:g==1?b:c;
        P.Caja(XX,154.,d-(g<2?9.:0.),99.,P.Tarjeta);
        P.Caja(XX,154.,d-(g<2?9.:0.),3.,Col[g]);
        const FString V=FString(g==0?TEXT("A    "):g==1?TEXT("B    "):TEXT("C    "))+FString(C.Entrada);
        const double Valor=g==0?C.Basal:g==1?C.Alterada:D.Parcial;
        P.Txt(XX+15,165.,V,12.5,Col[g],true,d*.655-12.);
        P.Txt(XX+d*.655,164.,Cantidad(Valor,C.Decimales,C.Unidad),13,P.Blanco,true,d*.345-24.,2);
        if(g<2){
            P.Parrafo(XX+15,198.,d-38,g==0?TEXT("La entrada se mantiene durante todo el recorrido."):TEXT("Entre 6 y 12 s cambia la entrada de B y de C."),11.6,P.Gris,2);
        }
    }
    P.Txt(XL+15,191.,TEXT("Entre 30 y 36 s, solo C se mueve hacia este valor."),11.2,P.Gris,false,c-31.);
    const double Desl=XL+72.,Long=c-144.,pct=(D.Parcial-C.Alterada)/(C.Basal-C.Alterada);
    P.Txt(XL+13,219.,TEXT("B"),11,P.Rojo,true,48,1);
    P.Txt(XL+c-59,219.,TEXT("A"),11,P.Azul,true,48,1);
    P.Caja(Desl,228.,Long,4.,P.Linea);P.Caja(Desl,228.,Long*pct,4.,P.Menta);
    P.Caja(Desl+Long*pct-5.,220.,10.,20.,P.Menta);
    P.Hit(Desl,213.,Long,35.,TEXT("ver.parcial"));
    const double sw=(An-18.)/3.;
    for(int i=0;i<AC::NMedidas;i++)P.Boton(X+i*(sw+9.),269.,sw,42.,C.Medidas[i].Nombre,TEXT("ver.salida.")+FString::FromInt(i),i==D.Medida,12);
    Pistas(P,D,X,326.,An,H-486.);
    const double Y=H-136.,T=An*.5;
    if(D.Relato){AstraPaseos::Narrar(P,true,X,Y,An);return;}
    P.Caja(X,Y,T-6,110.,P.Tarjeta);P.Caja(X+T+6,Y,T-6,110.,P.Tarjeta);
    P.Txt(X+17,Y+9,TEXT("CÓMO LEERLO"),10.5,P.Menta,true);
    P.Parrafo(X+17,Y+35,T-43.,C.Lectura,12.2,P.Blanco,3);
    P.Txt(X+T+24,Y+9,TEXT("QUÉ QUEDA FUERA"),10.5,P.Oro,true);
    P.Parrafo(X+T+24,Y+35,T-43.,C.Limite,12.2,P.Blanco,3);
}
}
