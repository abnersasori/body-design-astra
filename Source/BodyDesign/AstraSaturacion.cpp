#include "AstraProteinas.h"
#include "AstraBohr.h"
#include "AstraBicarbonato.h"

namespace AstraSaturacion {
static void Punto(FAstraPintor& P,double X,double Y,double Radio,uint32 Color){
    const int N=12;
    for(int i=0;i<=N;++i){
        const double t=-1.+2.*i/N,y=Y+Radio*t;
        const double r=FMath::Sqrt(FMath::Max(0.,1.-t*t))*Radio;
        P.Linea2(X-r,y,X+r,y,Color,2.*Radio/N+1.);
    }
}
static void Marca(FAstraPintor& P,FVector2D A,FVector2D B,uint32 Color,double Grosor=1.5){
    const int N=FMath::Max(1,FMath::RoundToInt32((A-B).Size()/9.));
    for(int j=0;j<N;++j){
        const auto I=FMath::Lerp(A,B,j/double(N)),J=FMath::Lerp(A,B,(j+.63)/N);
        P.Linea2(I.X,I.Y,J.X,J.Y,Color,Grosor);
    }
}
}
void FAstraProteinas::DibujarBohr(Pinta& P){
    using namespace AstraSaturacion;
    const auto& K=PasoActual();const auto& L=Lienzo;
    const double X=L.X+103.,W=L.W-167.,Y=L.Y+100.,H=L.H-207.;
    if(K.Id==TEXT("pagina")){
        double X0=0.,Y0=0.,U=0.;
        const double Q=Frase==0?Fase*.42:Frase==1?.42+.58*Paso:1.;
        P.Txt(L.X+23,L.Y+13,TEXT("BOHR, HASSELBALCH Y KROGH   /   TABLA I   ·   EXPERIMENTO V"),12,P.Menta,true,L.W-46.);
        AlinearImagen(P,TEXT("fuente861escala.jpg"),L.X+22,L.Y+54,L.W-44,L.H-105,295.*Q,901.*Q,1659.-672.*Q,2617.-1780.*Q,X0,Y0,U);
        if(Frase==2&&U>0.){
            for(double j:{1362.,1407.,1450.}){
                P.Caja(X0+333.*U,Y0+(j-17.)*U,870.*U,34.*U,P.Oro,.29f);
                P.Caja(X0+322.*U,Y0+(j-17.)*U,6.,34.*U,P.Oro);
            }
        }
        Ficha(P,TEXT("Documento original"),TEXT("1904   /   Página 405"),TEXT("Muestra"),TEXT("Sangre de perro"),TEXT("Comparamos tres filas con presiones parecidas de oxígeno. La medida es el volumen de oxígeno unido por 100 mL de sangre."));
        P.Txt(L.X+23,L.Y+L.H-35,TEXT("Skandinavisches Archiv für Physiologie    ·    Internet Archive, página digital 861"),11,P.Gris,false,L.W-46.);
        P.Parrafo(Panel.X+25,Panel.Y+Panel.H-151,Panel.W-50.,TEXT("El orden de las filas cambia en el gráfico al ordenar los resultados por presión de CO₂."),12,P.Oro,3);
        return;
    }
    if(K.Id==TEXT("historico")){
        P.Txt(L.X+24,L.Y+17,TEXT("EXPERIMENTO V    /    MUESTRAS DE SANGRE CANINA"),12,P.Menta,true);
        P.Txt(X,Y-41,TEXT("Oxígeno unido a hemoglobina   ·   mL O₂ por 100 mL de sangre"),13,P.Gris,true,W);
        Escala(P,X,Y,W,H,6,5,10.,1.);
        for(const auto& V:AstraBohr::Bohr1904){
            const double a=X+W*V.PCO2/60.,b=Y+H*(1.-V.O2Por100/5.);
            Marca(P,{a,Y+H},{a,b},P.Tenue);
            if(Frase>=4)Marca(P,{X,b},{a,b},P.Menta);
            Punto(P,a,b,7.,P.Oro);
            const double dx=V.PCO2>45.?-151.:15.;
            P.Txt(a+dx,b-18,Num(V.O2Por100)+TEXT(" mL"),16,P.Blanco,true,138.,dx<0.?2:0);
            P.Txt(a+dx,b+11,TEXT("PO₂   ")+Num(V.PO2,1),11.5,P.Gris,false,138.,dx<0.?2:0);
            P.Caja(a-30.,Y+H-33.,60.,24.,P.Clara);
            P.Txt(a-28.,Y+H-31.,Num(V.PCO2,1),11,P.Oro,true,56.,1);
        }
        P.Txt(X,Y+H+47,TEXT("Presión parcial de dióxido de carbono  ·  mmHg"),13,P.Menta,true,W,1);
        Ficha(P,TEXT("Presión de O₂ en las tres muestras"),TEXT("12,1 a 12,3 mmHg"),TEXT("Al subir la presión de CO₂"),TEXT("4,71 a 2,14 mL de O₂"),TEXT("Los puntos son observaciones individuales de la tabla de 1904. Aquí varían juntos el CO₂ y la acidez."),P.Oro);
        P.Parrafo(Panel.X+24.,Panel.Y+Panel.H-149.,Panel.W-48.,TEXT("El contenido depende también de la cantidad de hemoglobina. La saturación expresa una fracción de sitios."),12.,P.Gris,4);
        return;
    }
    P.Txt(L.X+24,L.Y+18,TEXT("HEMOGLOBINA HUMANA    /    SATURACIÓN"),12,P.Menta,true,W*.54);
    P.Caja(X+W*.5,Y-76,8,8,P.Oro);
    P.Txt(X+W*.5+15,Y-82,TEXT("Tabla humana de referencia"),11,P.Oro,false,W*.48);
    P.Txt(X,Y-43,TEXT("Sitios de unión ocupados por O₂  ·  %"),13,P.Gris,true,W*.54);
    P.Linea2(X+W*.5,Y-31,X+W*.5+23,Y-31,P.Menta,2.5);
    P.Txt(X+W*.5+32,Y-42,TEXT("Modelo al pH elegido"),11,P.Menta,false,W*.43);
    Escala(P,X,Y,W,H,6,5,20.,20.);
    PH=FMath::Clamp(PH,AstraBohr::PHMin,AstraBohr::PHMax);
    Gas=FMath::Clamp(Gas,0.,120.);
    auto Curva=[&](double h,uint32 C,double An){
        double Ant=Y+H;
        for(int i=1;i<=360;++i){
            double b=Y+H*(1.-AstraBohr::Saturacion(i/3.,h)*.01);
            P.Linea2(X+W*(i-1.)/360.,Ant,X+W*i/360.,b,C,An);
            Ant=b;
        }
    };
    if(FMath::Abs(PH-7.24)>.002){
        Curva(7.24,0x7592B3,2.);
        P.Txt(X+W*.63,Y+H*.56,TEXT("Referencia a pH 7,24"),12,0x9CB5D2,true,W*.35,2);
    }
    Curva(PH,P.Menta,3.4);
    for(auto& Q:AstraBohr::Referencia){
        double a=X+W*Q.PO2/120.,b=Y+H*(1.-Q.Porcentaje*.01);
        P.Caja(a-4.,b-4.,8.,8.,P.Oro);
    }
    const double p50=AstraBohr::P50(PH);const double Sat=AstraBohr::Saturacion(Gas,PH);
    const double x=X+W*Gas/120.,y=Y+H*(1.-Sat*.01);
    Marca(P,{x,Y+H},{x,y},P.Menta);Marca(P,{X,y},{x,y},P.Menta);
    if(Frase>=11){
        const double px=X+W*p50/120.;
        Marca(P,{X,Y+H*.5},{px,Y+H*.5},P.Rojo);
        Marca(P,{px,Y+H},{px,Y+H*.5},P.Rojo);
        Punto(P,px,Y+H*.5,5.,P.Rojo);
        P.Txt(px+17,Y+.5*H+13,TEXT("P₅₀    ")+Num(p50,1),12,P.Rojo,true,W*.25);
    }
    Punto(P,x,y,8.,P.Blanco);Punto(P,x,y,5.,P.Menta);
    const double Eq=FMath::Clamp(x+(x>X+W*.72?-137.:17.),X,X+W-127.),EqY=y+(y<Y+H*.4?21.:-49.);
    P.Caja(Eq,EqY,118,33,0x1B383D);
    P.Txt(Eq+6,EqY+4,Num(Sat)+TEXT(" %"),14,P.Blanco,true,106.,1);
    P.Txt(X,Y+H+46,TEXT("Presión parcial de oxígeno   ·   mmHg"),13,P.Menta,true,W,1);
    P.Txt(X,Y+H+80,TEXT("37 °C     /     PCO₂  40 mmHg     /     2,3-BPG  4,65 mmol/L     ·     Modelo de Dash y cols."),10.8,P.Gris,false,W,1);
    Ficha(P,TEXT("Saturación calculada"),Num(Sat)+TEXT(" %"),TEXT("Presión al 50 % de saturación"),Num(p50)+TEXT(" mmHg"),TEXT("El pH corresponde al interior del glóbulo rojo. La línea resulta del modelo y los puntos pertenecen a la tabla de referencia."));
    Regular(P,0,TEXT("pH del eritrocito"),Num(PH),(PH-7.04)/.4,TEXT("ph"),P.Azul);
    Regular(P,1,TEXT("Presión de O₂"),Num(Gas,1)+TEXT(" mmHg"),Gas/120.,TEXT("gas"));
}

void FAstraProteinas::DibujarEquilibrio(Pinta& P){
    using namespace AstraSaturacion;
    namespace Eq=AstraBicarbonato;
    const auto& K=PasoActual();const auto& L=Lienzo;auto& Rot=K.Datos->GetArrayField(TEXT("rotulos"));
    const auto R1=Rot[0]->AsString(),R2=Rot[1]->AsString(),Info=AstraDatos::Cadena(K.Datos,TEXT("extra"));
    const double X=L.X+103.,Y=L.Y+106.,W=L.W-167.,H=L.H-221.;
    P.Txt(L.X+24,L.Y+17,TEXT("EQUILIBRIO ÁCIDO-BASE   /   ")+K.Etiqueta.ToUpper(),12,P.Menta,true,L.W-48.);
    if(K.Id==TEXT("territorios")){
        const TCHAR* Titulos[]={TEXT("Plasma arterial"),TEXT("Glóbulo rojo"),TEXT("Contenido gástrico")};
        const double Valores[]={Eq::PH(40.,24.),Eq::PHEritrocito,Eq::PHGastrico};
        P.Txt(X,Y-29,TEXT("pH   ·   menor valor, mayor acidez"),14,P.Gris,true,W);
        for(int j=0;j<=8;++j){
            double Q=X+j*W/8.;
            P.Linea2(Q,Y+24.,Q,Y+H-4.,P.Linea,1.);
            P.Txt(Q-28,Y+H+7,Num(j,0),12,P.Gris,false,56,1);
        }
        for(int j=0;j<3;++j){
            const double y=Y+H*(.2+.3*j),x=X+W*Valores[j]/8.;
            const uint32 Color=j==0?P.Menta:j==1?P.Rojo:P.Oro;
            if(j>Frase)continue;
            P.Txt(X,y-39,Titulos[j],14,P.Blanco,true,W*.8);
            P.Linea2(X,y,x,y,Color,3);
            Punto(P,x,y,8.,Color);
            P.Txt(x+16,y-16,Num(Valores[j]),16,Color,true,74.);
        }
        P.Txt(X,Y+H+57,TEXT("Ejemplos de compartimentos distintos   ·   No proceden de una sola persona"),11,P.Gris,false,W,1);
        Ficha(P,TEXT("Compartimento destacado"),R1,TEXT("Procedencia"),R2,Info);
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-149,Panel.W-48.,TEXT("Una unidad de diferencia equivale a un factor de diez en la actividad de los iones de hidrógeno."),12,P.Oro,3);
        return;
    }
    if(K.Id==TEXT("sensor")){
        const double Y1=Y+H*.34,An=W*.37;
        P.Caja(X-38,Y+12,W+38,H-6,0x122637);
        P.Caja(X-38,Y1,W+38,H*.53,0x452B37);
        for(int j=0;j<39;++j){
            const double px=X-10+FMath::Frac(.57*j+T*.047)*(W-45),py=Y1+27.+FMath::Frac(.28451*j+.08*FMath::Sin(T*.26+j))*(H*.53-61.);
            if(j%3==0){
                P.Linea2(px-6.,py+2.,px+7.,py-2.,0xB76468,7.);
            }else Punto(P,px,py,2.8,P.Oro);
        }
        for(int i=0;i<2;++i){
            const double a=X+(i?.7:.22)*W;
            const uint32 C=i?P.Oro:P.Menta;
            const double w0=W*.235;
            P.Txt(a-An*.5,Y-32,i?TEXT("Sensor de CO₂"):TEXT("Electrodo de pH"),14,C,true,An,1);
            P.Caja(a-w0*.5,Y+33,w0,H*.53,0x2B4454);
            P.Caja(a-w0*.5+9,Y+42,w0-18,H*.53-22,0x152737);
            P.Linea2(a,Y+34,a,Y+H*.41,C,3.);
            P.Caja(a-w0*.5,Y+32+H*.53,w0,7,C);
            if(i){
                P.Caja(a-w0*.5+10,Y+H*.4,w0-20,H*.13+22.,0x384D53);
                for(int k=0;k<6;++k){
                    double s=FMath::Frac(k*.184+T*.3);
                    Punto(P,a-46.+k*19.,Y+H*.53+65.-76.*s,3.8,P.Oro);
                }
            }
            P.Txt(a-An*.5,Y+H*.71,i?TEXT("Pasa CO₂"):TEXT("Respuesta a H⁺"),12,C,true,An,1);
            P.Caja(a-w0*.46,Y+H*.19-22.,w0*.92,48.,0x10222D);
            P.Txt(a-w0*.44,Y+H*.19-13.,i?TEXT("40 mmHg"):TEXT("7,40"),16,P.Blanco,true,w0*.88,1);
        }
        P.Txt(X-25,Y+H*.9,TEXT("Muestra de sangre arterial"),12,P.Rojo,true,W);
        P.Txt(X,Y+H+46,Frase==5?TEXT("HCO₃⁻  =  0,03 × 40 × 10^(7,40 − 6,10)    ≈    23,94 mmol/L"):TEXT("Representación funcional de los electrodos   ·   Calibración a 37 °C"),13,P.Blanco,true,W,1);
        Ficha(P,TEXT("Gasometría arterial"),R1,TEXT("Lectura"),R2,Info);
        P.Parrafo(Panel.X+25,Panel.Y+Panel.H-148,Panel.W-50.,TEXT("La cifra redondeada de pH no permite recuperar con exactitud todos los decimales del bicarbonato."),12.,P.Gris,4);
        return;
    }
    if(K.Id==TEXT("ensayo")){
        P.Txt(X,Y-42,TEXT("Acetazolamida frente a placebo   ·   Diferencia e intervalo de confianza del 95 %"),14,P.Blanco,true,W);
        for(int j=0;j<2;++j){
            const auto Z=j?Eq::HorasVentilador:Eq::CambioDiario;
            const double min=j?-40.:-1.5,paso=j?10.:.5;
            const int N=j?5:4;
            const double y=Y+H*(j?.78:.25);
            auto px=[&](double V){return X+W*(V-min)/(paso*N);};
            P.Txt(X,y-71,j?TEXT("Tiempo de ventilación invasiva   ·   horas"):TEXT("Cambio diario del bicarbonato sérico   ·   mEq/L"),12.5,j?P.Oro:P.Menta,true,W);
            P.Linea2(X,y+14,X+W,y+14,P.Linea,2.);
            for(int i=0;i<=N;++i){
                double v=min+paso*i;
                P.Linea2(px(v),y-37,px(v),y+19,FMath::Abs(v)<.001?P.Blanco:P.Linea,FMath::Abs(v)<.001?2.:1.);
                P.Txt(px(v)-33,y+29,Num(v,j?0:1),12,P.Gris,false,66,1);
            }
            if(Frase==21&&j==1)continue;
            const uint32 C=j?P.Oro:P.Menta;
            P.Linea2(px(Z.Inf),y,px(Z.Sup),y,C,4.);
            for(double v:{Z.Inf,Z.Sup})P.Linea2(px(v),y-10,px(v),y+10,C,2.);
            Punto(P,px(Z.Valor),y,8.,C);
            P.Txt(px(Z.Valor)-45,y-38,Num(Z.Valor,1),13,C,true,90,1);
        }
        P.Txt(X,Y+H+54,TEXT("El cero representa ausencia de diferencia entre grupos. Cada escala tiene su propia unidad."),11.7,P.Gris,false,W,1);
        Ficha(P,TEXT("Ensayo clínico aleatorizado"),R1,TEXT("Comparación"),R2,Info,P.Oro);
        P.Parrafo(Panel.X+24,Panel.Y+Panel.H-144,Panel.W-48,TEXT("El resultado de laboratorio y el desenlace clínico responden a preguntas distintas."),12,P.Menta,3);
        return;
    }
    Gas=FMath::Clamp(Gas,Eq::PresionMin,Eq::PresionMax);Bic=FMath::Clamp(Bic,Eq::BicarbonatoMin,Eq::BicarbonatoMax);
    auto px=[&](double v){return X+W*(v-Eq::PresionMin)/(Eq::PresionMax-Eq::PresionMin);};
    auto py=[&](double v){return Y+H*(Eq::BicarbonatoMax-v)/(Eq::BicarbonatoMax-Eq::BicarbonatoMin);};
    Escala(P,X,Y,W,H,13,8,2.,2.,0,0,28.,16.);
    P.Txt(X,Y-40,TEXT("Bicarbonato en plasma  ·  mmol/L"),13,P.Gris,true,W*.45);
    P.Txt(X+W*.46,Y-40,TEXT("HCO₃⁻ / CO₂ disuelto   =   ")+Num(Eq::Cociente(Gas,Bic),1)+TEXT(" a 1"),13,P.Oro,true,W*.54,2);
    P.Txt(X,Y+H+46,TEXT("Presión arterial de CO₂  ·  mmHg"),13,P.Menta,true,W-90.,1);
    P.Txt(X,Y+H+81,TEXT("pH   =   6,1  +  log₁₀ [ HCO₃⁻ / (0,03 × PaCO₂) ]      ·      37 °C"),12.,P.Gris,false,W,1);
    double base=Eq::PH(40.,24.);
    for(double valor:{7.2,7.3,base,7.5,7.6}){
        const double x1=FMath::Max(Eq::PresionMin,Eq::Presion(valor,Eq::BicarbonatoMin));
        const double x2=FMath::Min(Eq::PresionMax,Eq::Presion(valor,Eq::BicarbonatoMax));
        if(x1>=x2)continue;
        auto Q=[&](double v){return py(Eq::Bicarbonato(valor,v));};
        const uint32 C=valor==base?P.Menta:0x7098B6;
        P.Linea2(px(x1),Q(x1),px(x2),Q(x2),C,valor==base?2.7:1.4);
        double tx=px(x2)-68,ty=Q(x2)+9.;
        P.Caja(tx,ty,63,23,0x0F1E2E,.94f);
        P.Txt(tx+2,ty+2,Num(valor),11,C,true,59,1);
    }
    if(K.Id==TEXT("cronica")){
        for(const auto& Q:Eq::Cronica){
            double tx=px(Q.PaCO2),ty=py(Q.HCO3);
            const uint32 C=Q.PaCO2==50.?P.Oro:0xBB946E;
            P.Linea2(tx,py(Q.HCO3Inf),tx,py(Q.HCO3Sup),C,2.);
            for(double y:{Q.HCO3Inf,Q.HCO3Sup})P.Linea2(tx-6,py(y),tx+6,py(y),C,1.5);
            P.Caja(tx-4,ty-4,8,8,C);
        }
        P.Caja(X+12,Y+13,W*.46,30,0x1A2A33);
        P.Txt(X+20,Y+18,TEXT("Predicción e intervalo del 95 %   ·   n = 28"),11.,P.Oro,true,W*.44);
    }else if(K.Id==TEXT("metabolica")){
        const auto V=Eq::VentilacionMetabolica;
        P.Linea2(px(V.Inf),py(16.),px(V.Sup),py(16.),P.Oro,5.);
        P.Txt(px(V.Inf),py(16.)-41,TEXT("Margen estimado"),11.,P.Oro,true,159.);
    }
    const auto x=px(Gas),y=py(Bic);
    Marca(P,{x,Y+H},{x,y},P.Blanco);Marca(P,{X,y},{x,y},P.Blanco);
    Punto(P,x,y,9.,P.Blanco);Punto(P,x,y,6.,P.Menta);
    const bool Bordes=K.Id==TEXT("metabolica")||K.Id==TEXT("cronica");
    const double px0=Bordes?X+W-138.:FMath::Clamp(x+(x>X+W*.7?-153.:18.),X,X+W-141.);
    const double py0=Bordes?Y+H+42.:y>Y+.4*H?y-54.:y+22.;
    P.Caja(px0,py0,139,36,0x1B383D);
    P.Txt(px0+4,py0+4,TEXT("pH  ")+Num(Eq::PH(Gas,Bic)),15,P.Menta,true,131,1);
    const bool Libre=Ajuste;
    const FString Calculo=TEXT("CO₂ disuelto    ")+Num(Eq::CO2Disuelto(Gas),2)+TEXT(" mmol/L");
    Ficha(P,Libre?TEXT("Punto elegido"):TEXT("Lectura del ejemplo"),Calculo,Libre?TEXT("Resultado de la relación química"):R1,
          Libre?TEXT("pH    ")+Num(Eq::PH(Gas,Bic)):R2,Libre?TEXT("Este punto es un cálculo. No simula una evolución en el tiempo ni permite decidir un tratamiento. Repetí el paso para volver al ejemplo."):Info);
    Regular(P,0,TEXT("Presión de CO₂"),Num(Gas,1)+TEXT(" mmHg"),(Gas-28.)/26.,TEXT("co2"),P.Azul);
    Regular(P,1,TEXT("Bicarbonato"),Num(Bic,1)+TEXT(" mmol/L"),(Bic-16.)/16.,TEXT("bic"));
}