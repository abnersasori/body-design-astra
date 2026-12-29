#include "AstraPantalla.h"
void FAstraPintor::Ficha(){
    const auto* Obj=A.Contratos.Find(A.Cap().Grupo);if(!Obj)return;
    auto Campo=[&](const TCHAR* Clave){return AstraDatos::Cadena(*Obj,Clave);};
    auto Valor=[](double V,const TCHAR* U,int32 N=1){return FString::Printf(TEXT("%.*f %s"),N,V,U).Replace(TEXT("."),TEXT(","));};
    const auto& F=A.E.Flujo;
    FString Alias=Campo(TEXT("clave"));
    FString V0=Valor(F.DO2,TEXT("ml O₂/min"),0),L0=TEXT("Entrega sistémica");
    FString V1=Valor(F.SaO2*100.,TEXT("%")),L1=TEXT("Saturación arterial");
    if(Alias.StartsWith(TEXT("p_"))){
        L0=TEXT("Flujo de aire");V0=Valor(F.Caudal,TEXT("L/s"),2);
    }else if(Alias.StartsWith(TEXT("c_"))){
        L0=TEXT("Frecuencia");V0=Valor(F.Frecuencia,TEXT("lat/min"),0);
        L1=TEXT("Gasto cardíaco");V1=Valor(F.Gasto,TEXT("L/min"),2);
    }else if(Alias.StartsWith(TEXT("r_"))){
        L0=TEXT("Flujo renal");V0=Valor(F.PerfusionRenal,TEXT("ml/min"),0);
        L1=TEXT("Filtrado estimado");V1=Valor(F.Filtrado,TEXT("ml/min"));
    }else if(Alias.StartsWith(TEXT("m_"))||Alias.StartsWith(TEXT("k_"))){
        L0=TEXT("Oferta muscular");V0=Valor(F.OfertaMusculo,TEXT("ml O₂/min"));
        L1=TEXT("Consumo muscular");V1=Valor(F.VO2Musculo,TEXT("ml O₂/min"));
    }else if(Alias.StartsWith(TEXT("n_nervio"))){
        L0=TEXT("Oferta cerebral");V0=Valor(F.OfertaCerebro,TEXT("ml O₂/min"));
        L1=TEXT("Consumo cerebral");V1=Valor(F.VO2Cerebro,TEXT("ml O₂/min"));
    }else if(Alias.StartsWith(TEXT("v_digestivo"))){
        L0=TEXT("Caudal regional");V0=Valor(F.PerfusionDigestiva,TEXT("ml/min"));
        L1=TEXT("Consumo regional");V1=Valor(F.VO2Digestivo,TEXT("ml O₂/min"));
    }else if(Alias.StartsWith(TEXT("v_endocrino"))){
        L0=TEXT("Señal tiroidea relativa");V0=Valor(F.Tiroidea*100,TEXT("%"),0);L1=TEXT("Consumo global");V1=Valor(F.VO2,TEXT("ml O₂/min"));
    }else if(Alias.StartsWith(TEXT("v_linfa"))){
        L1=TEXT("Drenaje ilustrativo");V1=Valor(F.Linfa*100,TEXT("%"),0);
    }else if(Alias.StartsWith(TEXT("v_reproductor"))){
        L1=TEXT("Respuesta relativa");V1=Valor(F.Gonadal*100,TEXT("%"),0);
    }
    Txt(60,100,TEXT("CONTRATO DE DATOS   /   ")+A.Cap().Grupo.ToUpper(),12,Menta,true);
    Txt(59,144,TEXT("Qué recibe y qué produce"),23,Blanco,true);
    double An=(W-156.)*.5;
    for(int j=0;j<2;j++){
        double X=60.+j*(An+36.);Caja(X,212,An,218,Tarjeta);
        Caja(X,212,An,3,j?Menta:Azul);
        Txt(X+21,234,j?TEXT("SALIDAS"):TEXT("ENTRADAS"),11,j?Menta:Azul,true);
        Parrafo(X+21,271,An-44,Campo(j?TEXT("salidas"):TEXT("entradas")),16,Blanco,3);
        Txt(X+21,375,j?L1:L0,12,Gris,true,An*.48);
        Txt(X+An*.48,369,j?V1:V0,17,j?Menta:Azul,true,An*.48,2);
    }
    Txt(60,466,TEXT("MECANISMO"),11,Menta,true);
    Parrafo(60,501,W-134,Campo(TEXT("ley")),16,Blanco);
    Txt(60,610,TEXT("ALCANCE DE LA SIMULACIÓN"),11,Oro,true);
    Parrafo(60,647,W-135,Campo(TEXT("limite")),14,Gris);
    const TCHAR* P[]={TEXT("antes"),TEXT("despues"),TEXT("alteracion"),TEXT("prueba")};
    const TCHAR* T[]={TEXT("ENTRADA"),TEXT("SALIDA"),TEXT("PATOLOGÍA"),TEXT("MÉTODO RELACIONADO")};
    for(int j=0;j<4;j++){
        FString K=Campo(P[j]);
        if(j==2&&A.Vinculo(TEXT("alteracion")).Len())K=A.Vinculo(TEXT("alteracion"));
        if(j==3&&A.Vinculo(TEXT("estudio")).Len())K=A.Vinculo(TEXT("estudio"));
        const int32* I=A.Indice.Find(K);if(!I)continue;
        const double D=(W-115.)/4.,X=60+j*D;
        Caja(X,H-156,D-17,96,Clara);
        Txt(X+16,H-141,T[j],10,j==2?Rojo:Menta,true);
        const bool guia=j==3&&(K==A.Cap().Id||A.Capitulos[*I].Seccion==TEXT("normal")||A.Cap().Seccion==TEXT("farmacologia")||A.Cap().Seccion==TEXT("patologias"));
        Txt(X+16,H-110,guia?FString(TEXT("Cómo se estudia")):A.Capitulos[*I].Titulo,14,Blanco,true,D-54);
        Hit(X,H-156,D-17,96,guia?FString(TEXT("aula.analisis")):TEXT("ir.")+K);
    }
}
