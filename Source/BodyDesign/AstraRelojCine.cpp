#include "AstraRelojCine.h"
#include "AstraMarcasCine.h"

namespace AstraRelojCine {
using namespace AstraRelojDatos;
static int32 Numero(const FString& s){
    if(s.IsEmpty()||s.Len()>3)return INDEX_NONE;
    int32 a=0;
    for(TCHAR c:s){
        if(c<TEXT('0')||c>TEXT('9'))return INDEX_NONE;
        a=a*10+(c-TEXT('0'));
    }
    return a;
}
static FString Marca(int32 serie,int32 segundo){
    if(serie==0)return FString::Printf(TEXT("D %02d:%02d:%02d"),segundo/3600,segundo/60%60,segundo%60);
    return FString::Printf(TEXT("%s%02d %02d:%02d"),serie<=23?TEXT("R"):TEXT("L"),serie<=23?serie:serie-23,segundo/60,segundo%60);
}
static int32 Referencia(int32 cuadro,double instante){
    // Primer segundo entero de esa intervención. Evita volver a la frase anterior por redondeo.
    return FMath::CeilToInt32(cuadro/24.+instante);
}
FString Pistas(const FString& id,double instante){
    if(id.IsEmpty())return FString();
    FString resultado;
    for(const FTramo& tramo:Tramos)if(*tramo.Id&&id==tramo.Id){
        if(!resultado.IsEmpty())resultado+=TEXT("    ·    ");
        resultado+=Marca(tramo.Pelicula,Referencia(tramo.Inicio,instante));
    }
    return resultado;
}
bool Resolver(const FAstraRedLocal& red,const FString& consulta,FString& destino,int32& paso,FString& nota){
    const FString q=consulta.TrimStartAndEnd().ToUpper();
    if(!q.Contains(TEXT(":")))return false;
    TArray<FString> trozos;
    q.ParseIntoArrayWS(trozos);
    if(!trozos.Num()||trozos.Num()>2)return false;
    int32 serie=0;
    if(trozos.Num()==2){
        const FString& pref=trozos[0];
        if(pref!=TEXT("D")){
            if(pref.Len()<2||pref.Len()>3||(!pref.StartsWith(TEXT("L"))&&!pref.StartsWith(TEXT("R"))))return false;
            int32 n=Numero(pref.Mid(1));if(n<0)return false;
            const bool labo=pref.StartsWith(TEXT("L"));
            if(!n||n>(labo?6:23)){destino.Reset();paso=0;nota=TEXT("Usá D, R01 a R23 o L01 a L06. Por ejemplo, R20 02:12.");return true;}
            serie=labo?n+23:n;
        }
    }else if(q[0]<TEXT('0')||q[0]>TEXT('9'))return false;
    destino.Reset();paso=0;nota.Reset();
    TArray<FString> reloj;
    trozos.Last().ParseIntoArray(reloj,TEXT(":"),false);
    const int32 h=reloj.Num()==3?Numero(reloj[0]):0;
    const int32 m=reloj.Num()>=2?Numero(reloj[reloj.Num()-2]):INDEX_NONE;
    const int32 s=reloj.Num()>=2?Numero(reloj.Last()):INDEX_NONE;
    if((reloj.Num()!=2&&reloj.Num()!=3)||h<0||m<0||m>=60||s<0||s>=60){
        nota=TEXT("Usá horas, minutos y segundos para D, o minutos y segundos para R y L. Ejemplo, L05 05:54.");
        return true;
    }
    const int32 segundo=3600*h+60*m+s,cuadro=24*segundo;
    int32 fin=0;
    auto Fijar=[&](const FTramo& tramo,int32 transicion){
        const auto* f=red.Nodo(tramo.Id);
        if(!f||!f->Pasos.Num()){nota=TEXT("Esta edición no tiene una ficha local para el tramo seleccionado.");return;}
        destino=f->Id;paso=f->Pasos[0].N;
        if(transicion>0){nota=TEXT("Estás en una transición. Se muestra la primera frase que sigue.");return;}
        if(transicion<0){paso=f->Pasos.Last().N;nota=TEXT("Estás en los créditos finales. Se muestra la última frase de la clase.");return;}
        for(const auto& p:f->Pasos){
            if(tramo.Inicio/24.+p.Inicio>segundo)break;
            paso=p.N;
        }
    };
    for(int32 i=0;i<UE_ARRAY_COUNT(Tramos);++i){
        const auto& t=Tramos[i];if(t.Pelicula!=serie)continue;
        fin=t.Fin;if(cuadro<t.Inicio||cuadro>=fin)continue;
        if(*t.Id){Fijar(t,0);return true;}
        for(int32 j=i+1;j<UE_ARRAY_COUNT(Tramos)&&Tramos[j].Pelicula==serie;++j){
            if(*Tramos[j].Id){Fijar(Tramos[j],1);return true;}
        }
        for(int32 j=i-1;j>=0&&Tramos[j].Pelicula==serie;--j){
            if(*Tramos[j].Id){Fijar(Tramos[j],-1);return true;}
        }
    }
    nota=TEXT("Tiempo fuera de la película. Último segundo disponible    ")+Marca(serie,FMath::Max(0,fin-1)/24);
    return true;
}
int32 Comprobar(const FAstraRedLocal& red,int32& previstas){
    int32 vueltas=0;previstas=Comprobaciones;
    for(const FTramo& tramo:Tramos){
        if(!*tramo.Id)continue;
        const auto* n=red.Nodo(tramo.Id);
        if(!n)continue;
        for(const auto& p:n->Pasos){
            FString id,aviso;int32 indice=0;
            const FString clave=Marca(tramo.Pelicula,Referencia(tramo.Inicio,p.Inicio));
            if(Resolver(red,clave,id,indice,aviso)&&id==n->Id&&indice==p.N&&aviso.IsEmpty())vueltas++;
        }
    }
    return vueltas;
}
}
