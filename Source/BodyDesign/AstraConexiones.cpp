#include "AstraPantalla.h"
void FAstraPintor::Grafo(){
    const auto& F=A.E.Flujo; const auto& B=A.Sistema.salidas;
    auto N=[](double V,int32 Dec=1){return FString::Printf(TEXT("%.*f"),Dec,V).Replace(TEXT("."),TEXT(","));};
    Caja(25,80,W-50,H-106,Fondo,.99f);
    Txt(49,99,TEXT("Conexiones entre sistemas"),20,Blanco,true);
    Txt(49,145,TEXT("Cada salida alimenta la entrada siguiente. Seleccioná un órgano para seguir el recorrido con tus valores."),12,Gris,false,W-721);
    Txt(W-460,101,TEXT("t   ")+N(B.corazon.tiempo.s)+TEXT(" s     /    paso  ")+FString::FromInt(int32(B.corazon.tiempo.paso)),11,Tenue,true,265);
    Boton(W-649,137,206,39,TEXT("Red de fuentes    F2"),TEXT("red.abrir"),false,12,Menta);
    Boton(W-431,137,235,39,TEXT("Comparar escenarios    D"),TEXT("ver.comparar"),true,12);
    const double Sep=(W-112.)/5.,An=Sep-53.,Y1=216.,Y2=406.;
    auto X=[&](int i){return 65.+i*Sep;};
    auto Flecha=[&](int i,double Y,uint32 C){
        double O=X(i)+An+2,D=X(i+1)-4;
        Linea2(O,Y,D,Y,C,1.7);Linea2(D,Y,D-7,Y-5,C,1.7);Linea2(D,Y,D-7,Y+5,C,1.7);
    };
    auto Nodo=[&](int i,double Y,const FString& Nombre,const FString& D1,const FString& D2,const FString& Id,uint32 C){
        double L0=X(i);bool Hover=Cursor.X>L0&&Cursor.X<L0+An&&Cursor.Y>Y&&Cursor.Y<Y+125;
        Caja(L0,Y,An,125,Hover?0x203948:Tarjeta);Caja(L0,Y,An,3,C);
        Txt(L0+13,Y+13,Nombre,13,Blanco,true,An-26);
        Txt(L0+14,Y+50,D1,13,C,true,An-28);
        Txt(L0+14,Y+85,D2,11,Gris,false,An-28);
        Hit(L0,Y,An,125,TEXT("ir.")+Id);
    };
    Nodo(0,Y1,TEXT("Aire y vía aérea"),TEXT("Radio    ")+N(F.Radio*100.,0)+TEXT(" %"),TEXT("Flujo   ")+N(F.Caudal,2)+TEXT(" L/s"),TEXT("p_ramas"),Azul);
    Flecha(0,Y1+64,Azul);
    Nodo(1,Y1,TEXT("Intercambio"),TEXT("O₂    ")+N(F.SaO2*100.)+TEXT(" %"),TEXT("Ventilación   ")+N(F.Ventilacion)+TEXT(" L/min"),TEXT("p_barrera"),Azul);
    Flecha(1,Y1+64,Azul);
    Nodo(2,Y1,TEXT("Sangre arterial"),N(F.CaO2)+TEXT(" ml O₂/dl"),TEXT("Hemoglobina   ")+N(F.Hb)+TEXT(" g/dl"),TEXT("p_hematie"),Rojo);
    Flecha(2,Y1+64,Rojo);
    Nodo(3,Y1,TEXT("Entrega de O₂"),N(F.DO2,0)+TEXT(" ml/min"),TEXT("Contenido × gasto × 10"),TEXT("c_fick"),Rojo);
    Flecha(3,Y1+64,Rojo);
    Nodo(4,Y1,TEXT("Músculo"),N(F.VO2Musculo)+TEXT(" ml O₂/min"),TEXT("Oferta   ")+N(F.OfertaMusculo,0)+TEXT(" ml/min"),TEXT("m_paso"),Oro);
    Nodo(0,Y2,TEXT("Control químico"),TEXT("CO₂    ")+N(F.PCO2)+TEXT(" mmHg"),TEXT("Estímulo   ")+N(F.Estimulo,2)+TEXT(" ×"),TEXT("p_equilibrio"),Azul);
    Nodo(1,Y2,TEXT("Equilibrio ácido"),TEXT("pH    ")+N(F.PH,2),TEXT("HCO₃   ")+N(B.rinon.datos.HCO3,1)+TEXT(" mmol/L"),TEXT("r_acido"),Azul);
    Nodo(2,Y2,TEXT("Riñón"),N(F.Filtrado,0)+TEXT(" ml/min de filtrado"),TEXT("Aporte   ")+N(F.O2Renal,0)+TEXT(" ml O₂/min"),TEXT("r_filtro"),Menta);
    Nodo(3,Y2,TEXT("Corazón"),N(F.Gasto,2)+TEXT(" L/min"),N(F.Frecuencia,0)+TEXT(" latidos/min"),TEXT("c_aorta"),Rojo);
    Nodo(4,Y2,TEXT("Mitocondria"),TEXT("ATP    ")+N(100.*F.FraccionATP,0)+TEXT(" %"),TEXT("Cobertura aeróbica"),TEXT("k_cadena"),Oro);
    for(int i=1;i<4;i++){
        const double O=X(i)-3,D=X(i-1)+An+4,Y=Y2+64;
        Linea2(O,Y,D,Y,Menta,1.7);Linea2(D,Y,D+7,Y-5,Menta,1.7);Linea2(D,Y,D+7,Y+5,Menta,1.7);
    }
    for(int i:{0,3,4}){
        const double U=X(i)+An*.5;bool Up=i!=4;double V=Up?Y1+129:Y2-4,Dir=Up?1:-1;
        uint32 Col=i==0?Azul:i==3?Rojo:Oro;
        if(i==0)for(int j=0;j<6;j++)Linea2(U,Y1+131+j*8,U,Y1+135+j*8,Col,1.8);
        else Linea2(U,Y1+128,U,Y2-3,Col,1.8);
        Linea2(U,V,U-5,V+7*Dir,Col,1.7);Linea2(U,V,U+5,V+7*Dir,Col,1.7);
        Txt(U+11,Y1+149,i==0?TEXT("paso siguiente"):i==3?TEXT("gasto"):TEXT("oxígeno"),10,Col);
    }
    Txt(64,567,TEXT("MODIFICAR ENTRADAS"),11,Tenue,true);
    auto Control=[&](int j,const FString& Variable,const FString& Rot,double valor,const FString& Un){
        double Len=(W-139)/3.,L0=64+(j%3)*Len,Arr=606+(j/3)*88;
        Txt(L0,Arr,Rot,12,Blanco,true,Len*.56);
        Txt(L0+Len*.58,Arr,Un,12,Menta,true,Len*.34,2);
        double DD=Len*.92;Caja(L0,Arr+39,DD,5,Linea);Caja(L0,Arr+39,DD*valor,5,Menta);
        Caja(L0+DD*valor-5,Arr+32,10,19,Blanco);Hit(L0-2,Arr+23,DD+4,39,TEXT("variable.")+Variable);
    };
    Control(0,TEXT("radio"),TEXT("Radio bronquial"),FMath::Clamp((F.Radio-.60)/.4,0.,1.),N(100.*F.Radio,0)+TEXT(" %"));
    Control(1,TEXT("hb"),TEXT("Hemoglobina"),(F.Hb-7.)/9.,N(F.Hb)+TEXT(" g/dl"));
    Control(2,TEXT("trabajo"),TEXT("Demanda muscular"),(F.Esfuerzo-1.)/4.,N(F.Esfuerzo)+TEXT(" ×"));
    Control(3,TEXT("bomba"),TEXT("Fallo de bomba"),F.FallaBomba,N(100.*F.FallaBomba,0)+TEXT(" %"));
    Control(4,TEXT("renal"),TEXT("Deterioro renal"),F.DanioRenal,N(100.*F.DanioRenal,0)+TEXT(" %"));
    Control(5,TEXT("oxidacion"),TEXT("Capacidad oxidativa"),(F.CapacidadOxidativa-.35)/.65,N(F.CapacidadOxidativa*100.,0)+TEXT(" %"));
    Boton(64,H-100,171,42,TEXT("Restaurar"),TEXT("inicial"),false,12);
    Boton(253,H-100,167,42,A.Pausa?TEXT("Reanudar"):TEXT("Pausa"),TEXT("pausa"),true,12);
    Txt(452,H-93,TEXT("Escenario educativo. Los porcentajes de alteración son parámetros de la simulación."),11,Tenue,false,W-512);
}
